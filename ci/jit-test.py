#!/usr/bin/env python3
#
# Tests the 68k code generator of the JIT (m68k/jitemit.c) on the build host:
# the generator is built as a host shared library, its output runs in the
# machine68k emulator (from amitools) as 68000, as 68020 and as 68040 with its
# FPU, and the result is compared with a small reference interpreter written in
# Python.
#
# usage: ci/jit-test.py [--seed N] [--random N] [-v]
#
# Needs: gcc, pip install amitools machine68k (capstone optional, -v disassembles)

import argparse
import ctypes
import math
import os
import random
import struct
import subprocess
import sys
import tempfile
from fractions import Fraction

from amitools.vamos.machine import Machine

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "m68k", "jitemit.c")

CODE = 0x10000
LOCALS = 0x20000
STACK = 0x30000
FRAME = 0x40000
SP = 0x80000
RESULT = 0x2F00
POLLFLAG = 0x2E00                # --poll: JitTarget.pollFlag
NULLARRAY = 0x2D00               # JitTarget.nullArray: pointer to an array of length 0
ENV, THREAD = 0xAAA0, 0xCCC0     # A5 and A6
poll = False
NLOCALS = 8
FRAMELOCALS = 11    # those of the frame: 8-10 count loops (rnd_loops)
NINTS = 5           # locals 0-4 hold ints, 5 an object, 6 an int[], 7 a byte[] (or null)
STACKSIZE = 64

M32 = 0xFFFFFFFF


def s32(v):
    v &= M32
    return v - (1 << 32) if v & 0x80000000 else v


class JitField(ctypes.Structure):
    _fields_ = [("type", ctypes.c_int), ("addr", ctypes.c_ulong)]


class JitCall(ctypes.Structure):
    _fields_ = [("ref", ctypes.c_ulong), ("args", ctypes.c_int), ("result", ctypes.c_int),
                ("type", ctypes.c_int), ("intrinsic", ctypes.c_int)]


class JitInline(ctypes.Structure):
    _fields_ = [("code", ctypes.c_void_p), ("codeLength", ctypes.c_int), ("maxLocals", ctypes.c_int),
                ("args", ctypes.c_int), ("result", ctypes.c_int), ("guard", ctypes.c_ulong), ("ctx", ctypes.c_void_p),
                ("never", ctypes.c_void_p)]


RESOLVE_INLINE = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.POINTER(JitInline))
RESOLVE_FIELD = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.POINTER(JitField))
RESOLVE_CONST = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_ulong))


RESOLVE_CALL = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(JitCall))


class JitTarget(ctypes.Structure):
    _fields_ = [("cpu020", ctypes.c_int), ("mul64", ctypes.c_int), ("fpu", ctypes.c_int),
                ("idivHelper", ctypes.c_ulong), ("iremHelper", ctypes.c_ulong),
                ("arrayLengthOffset", ctypes.c_int), ("arrayDataOffset", ctypes.c_int),
                ("resolveField", RESOLVE_FIELD), ("resolveConst", RESOLVE_CONST),
                ("resolveCall", RESOLVE_CALL), ("ctx", ctypes.c_void_p),
                ("exitStub", ctypes.c_ulong), ("opStub", ctypes.c_ulong),
                ("callStub", ctypes.c_ulong * 4),
                ("method", ctypes.c_ulong), ("noRoomStub", ctypes.c_ulong),
                ("argSlots", ctypes.c_int), ("maxLocals", ctypes.c_int),
                ("maxStack", ctypes.c_int), ("isInstance", ctypes.c_int),
                ("castStub", ctypes.c_ulong * 2), ("resolveClass", ctypes.c_void_p),
                ("syncStub", ctypes.c_ulong), ("syncClass", ctypes.c_ulong),
                ("monitorStub", ctypes.c_ulong * 2),
                ("newStub", ctypes.c_ulong * 3), ("mathStub", ctypes.c_ulong * 55), ("sqrtStub", ctypes.c_ulong),
                ("fpCompareStub", ctypes.c_ulong),
                ("resolveInline", RESOLVE_INLINE), ("storeStub", ctypes.c_ulong),
                ("storeAnyOffset", ctypes.c_int), ("storePassOffset", ctypes.c_int),
                ("pollFlag", ctypes.c_ulong), ("nullArray", ctypes.c_ulong),
                ("noRegions", ctypes.c_int)]


# ---------------------------------------------------------------- fake heap
# A reference is a handle: pointer to a heap entry whose first long is the
# object address. Layout offsets as passed to the generator:
HEAP = 0x50000
HEAPSIZE = 0x1000
IVAR_OFF, ALEN_OFF, ASTART_OFF = 12, 28, 32
OBJ = HEAP + 0x100              # object with 11 instance slots at OBJ + 24
ARRAYS = {}                     # handle -> (address, element size, length)
HANDLES = {}                    # ldc cp index -> handle (test only)
STATICS = HEAP + 0x800
FTYPES = "IZBCSFJLD"
IFIELDS = {}                    # cp -> (type, pos)
SFIELDS = {}                    # cp -> (type, address)
pos = 0
for k, ty in enumerate(FTYPES):
    IFIELDS[1 + k] = (ty, pos)
    pos += 8 if ty in "JD" else 4
    SFIELDS[20 + k] = (ty, STATICS + 8 * k)
CONSTS = {40: 0x12345678, 41: 0xFFFF8000, 42: 0x3F800000}
CONSTS2 = {43: 0x123456789ABCDEF0, 44: 5, 45: 0xFFFFFFFF, 46: 0xFFFFFFFF00000000}
DOUBLES = {80: 0.1, 81: 2.5, 82: -1e10, 83: float("inf"), 84: 123456789.0, 85: 1 / 3}
CONSTS2.update((k, struct.unpack(">Q", struct.pack(">d", v))[0]) for k, v in DOUBLES.items())
UNRESOLVED = (30, 31, 49)
CLASS = 0x00C1A550              # first long of the object
CALLS = {60: (0, 0), 61: (1, 1), 62: (2, 1), 63: (3, 2), 64: (1, 0), 65: (2, 2)}   # cp -> (argument slots, result slots)
# Methods that can be inlined (rnd_callee): cp -> Callee. 70-74 are called
# with an object, 75-79 are static
CALLEES = {}


class Callee:
    def __init__(self, code, args, maxlocals, result, guard, state):
        self.code, self.args, self.maxlocals, self.result = code, args, maxlocals, result
        self.guard, self.state = guard, state
        self.buf = ctypes.create_string_buffer(bytes(code), len(code))


def heap_init(r):
    """Returns the initial heap bytes (random contents, valid headers)."""
    h = bytearray(r.getrandbits(8) for _ in range(HEAPSIZE))

    def w32(a, v):
        h[a - HEAP:a - HEAP + 4] = struct.pack(">I", v & M32)
    ARRAYS.clear()
    HANDLES.clear()
    w32(HEAP + 0x00, OBJ)
    w32(OBJ, CLASS)
    w32(OBJ + IVAR_OFF, 24)
    HANDLES[50] = HEAP + 0x00
    for i, (esize, n) in enumerate(((4, 6), (1, 10), (2, 5), (2, 5), (8, 4))):
        hdl = HEAP + 0x10 + 0x10 * i
        addr = HEAP + 0x200 + 0x100 * i
        w32(hdl, addr)
        w32(addr + ALEN_OFF, n)
        w32(addr + ASTART_OFF, 40)
        ARRAYS[hdl] = (addr + 40, esize, n)
        HANDLES[51 + i] = hdl
    HANDLES[58] = 0          # null
    return h


def resolve_field(ctx, cp, static, f):
    tab = SFIELDS if static else IFIELDS
    if cp not in tab:
        return 0
    f[0].type = ord(tab[cp][0])
    f[0].addr = tab[cp][1] + (0 if static else 24)
    return 1


def resolve_const(ctx, cp, v):
    if cp in CONSTS:
        v[0] = CONSTS[cp]
        return 1
    if cp in CONSTS2:
        v[0] = CONSTS2[cp] >> 32
        v[1] = CONSTS2[cp] & M32
        return 2
    if cp in HANDLES:
        v[0] = HANDLES[cp]
        return 1
    return 0


RF = RESOLVE_FIELD(resolve_field)
RC = RESOLVE_CONST(resolve_const)


def resolve_call(ctx, cp, c):
    if cp not in CALLS:
        return 0
    c[0].ref = 0xCA110000 + cp
    c[0].intrinsic = 0
    c[0].args, c[0].result = CALLS[cp]
    return 1


RL = RESOLVE_CALL(resolve_call)


NEVER = ctypes.c_ubyte()


def resolve_inline(ctx, op, cp, i):
    c = CALLEES.get(cp)
    if not c or c.state <= 0:
        return c.state if c else 0
    i[0].code = ctypes.addressof(c.buf)
    i[0].codeLength = len(c.code)
    i[0].maxLocals = c.maxlocals
    i[0].args = c.args + (0 if op == 0xB8 else 1)
    i[0].result = c.result
    i[0].never = ctypes.addressof(NEVER)
    i[0].guard = c.guard if op in (0xB6, 0xB9) else 0
    return 1


RI = RESOLVE_INLINE(resolve_inline)


class JitLoop(ctypes.Structure):
    _fields_ = [("pos", ctypes.c_ushort), ("other", ctypes.c_ushort)]


class JitStats(ctypes.Structure):
    _fields_ = [("nativeOps", ctypes.c_int), ("exitOps", ctypes.c_int),
                ("directEntry", ctypes.c_int), ("returnPc", ctypes.c_int),
                ("loopCount", ctypes.c_int), ("loops", ctypes.POINTER(JitLoop)), ("regions", ctypes.c_int)]


def build_lib():
    d = tempfile.mkdtemp()
    so = os.path.join(d, "libjitemit.so")
    subprocess.check_call(["gcc", "-O2", "-Wall", "-Wextra", "-Werror", "-shared", "-fPIC", "-I", os.path.join(HERE, "..", "src"), "-o", so, SRC])
    lib = ctypes.CDLL(so)
    lib.JitEmit.restype = ctypes.c_int
    lib.JitEmit.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.POINTER(JitTarget), ctypes.c_char_p,
                            ctypes.c_int, ctypes.POINTER(ctypes.c_ushort), ctypes.c_char_p, ctypes.POINTER(JitStats)]
    lib.JitCodeEstimate.restype = ctypes.c_int
    return lib


# ---------------------------------------------------------------- reference

NAN = float("nan")
# The high halves and the low half of a NaN: that of the stubs, those of the FPU
# (any NaN is right, but programs may take it apart)
NANS = [(0x7FF80000, 0, 0x7FC00000), (0x7FFFFFFF, M32, 0x7FFFFFFF), (M32, M32, M32)]
nan = [NANS[0]]


def from_double(hi, lo):
    return struct.unpack(">d", struct.pack(">II", hi & M32, lo & M32))[0]


def to_double(v):
    return list(nan[0][:2]) if v != v else list(struct.unpack(">II", struct.pack(">d", v)))


def from_float(v):
    return struct.unpack(">f", struct.pack(">I", v & M32))[0]


def to_float(v):
    if v != v:
        return nan[0][2]
    try:
        return struct.unpack(">I", struct.pack(">f", v))[0]
    except OverflowError:
        return 0xFF800000 if v < 0 else 0x7F800000


# Set when a result had to be rounded. The FPU of machine68k ignores the
# precision in FPCR and rounds extended numbers again when they are stored, so
# these programs are not compared there (ci/FloatTest.java does it elsewhere).
rounded = [False]


def arith(kind, a, b):
    """kind: 0 add, 1 sub, 2 mul, 3 div"""
    v = arith2(kind, a, b)
    if math.isfinite(a) and math.isfinite(b) and not (kind == 3 and b == 0):
        x, y = Fraction(a), Fraction(b)
        exact = x + y if kind == 0 else x - y if kind == 1 else x * y if kind == 2 else x / y
        if not math.isfinite(v) or Fraction(v) != exact:
            rounded[0] = True
    return v


def arith2(kind, a, b):
    if kind == 3:
        if b == 0:
            sign = math.copysign(1, a) * math.copysign(1, b)
            return NAN if a == 0 or a != a else sign * float("inf")
        return a / b
    return a + b if kind == 0 else a - b if kind == 1 else a * b


def to_int(v):
    return 0 if v != v else max(-(1 << 31), min((1 << 31) - 1, int(v) if abs(v) < 1e300 else (1 << 40) * (1 if v > 0 else -1)))


FLOATOPS = {0x62, 0x63, 0x66, 0x67, 0x6A, 0x6B, 0x6E, 0x6F, 0x77, 0x86, 0x87, 0x8B, 0x8D, 0x8E, 0x90, 0x95, 0x96, 0x97, 0x98}


def float_op(op, S):
    if op in (0x62, 0x66, 0x6A, 0x6E):
        b = from_float(S.pop())
        a = from_float(S.pop())
        S.append(to_float(arith((op - 0x62) >> 2, a, b)))
    elif op in (0x63, 0x67, 0x6B, 0x6F):
        b = from_double(*S[-2:])
        a = from_double(*S[-4:-2])
        S[-4:] = to_double(arith((op - 0x63) >> 2, a, b))
    elif op == 0x77:
        S[-2] ^= 0x80000000
    elif op == 0x86:
        S[-1] = to_float(float(s32(S[-1])))
    elif op == 0x87:
        S[-1:] = to_double(float(s32(S[-1])))
    elif op == 0x8B:
        S[-1] = to_int(from_float(S[-1]))
    elif op == 0x8D:
        S[-1:] = to_double(from_float(S[-1]))
    elif op == 0x8E:
        S[-2:] = [to_int(from_double(*S[-2:]))]
    elif op == 0x90:
        S[-2:] = [to_float(from_double(*S[-2:]))]
    else:
        if op < 0x97:
            b = from_float(S.pop())
            a = from_float(S.pop())
        else:
            b = from_double(*S[-2:])
            a = from_double(*S[-4:-2])
            del S[-4:]
        S.append(1 if a > b else -1 if a < b else 0 if a == b else 1 if op in (0x96, 0x98) else -1)


def jdiv(a, b):
    q = abs(a) // abs(b)
    if (a < 0) != (b < 0):
        q = -q
    return s32(q)


def jrem(a, b):
    return s32(a - jdiv(a, b) * b) if not (a == -(1 << 31) and b == -1) else 0


def op_len(code, pc):
    op = code[pc]
    if op in (0xAA, 0xAB):
        b = pc + 1 + (3 - (pc & 3))
        n = s32(int.from_bytes(bytes(code[b + 4:b + 8]), "big"))
        if op == 0xAA:
            hi = s32(int.from_bytes(bytes(code[b + 8:b + 12]), "big"))
            return b + 12 + 4 * (hi - n + 1) - pc
        return b + 8 + 8 * n - pc
    if op == 0xC4:
        return 6 if code[pc + 1] == 0x84 else 4
    if op in (0x10, 0x15, 0x16, 0x17, 0x18, 0x19, 0x36, 0x37, 0x38, 0x39, 0x3A, 0xA9, 0xBC, 0x12):
        return 2
    if op == 0xB9:
        return 5
    if op in (0x11, 0x84, 0x13, 0x14) or 0x99 <= op <= 0xA8 or op in (0xC6, 0xC7) or 0xB2 <= op <= 0xB8:
        return 3
    return 1


SUPPORTED = set(range(0x00, 0x12)) | {0x14, 0x69, 0x76, 0x79, 0x7B, 0x7D, 0xB6, 0xB7, 0xB8, 0xB9} | set(range(0x15, 0x2E)) | set(range(0x36, 0x4F)) | \
    set(range(0x57, 0x60)) | {0x12, 0x13, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x4F, 0x50, 0x51, 0x52,
                              0x54, 0x55, 0x56, 0xB2, 0xB3, 0xB4, 0xB5, 0xBE} | {0x60, 0x64, 0x68, 0x6C, 0x70, 0x74, 0x78, 0x7A, 0x7C, 0x7E, 0x80, 0x82, 0x84,
                              0x85, 0x88, 0x91, 0x92, 0x93} | set(range(0x99, 0xA8)) | {0xC6, 0xC7, 0xAA, 0xAB} | \
    {0x53, 0x61, 0x65, 0x75, 0x7F, 0x81, 0x83, 0x94} | FLOATOPS


def call_result(idx, args):
    """What the methods behind the constant pool entries CALLS return (any function of the arguments)"""
    v = 0x1234567 * idx
    for a in args:
        v = (v * 31 + a) & ((1 << 64) - 1)
    return {0: [], 1: [v & M32], 2: [v >> 32, v & M32]}[CALLS[idx][1]]


def reference(code, locals_, stack, heap, pc=0, single=False, max_steps=100000):
    """Runs code until a return, an exception or an op the JIT does not
    translate (or for a single byte code). Returns (pc, locals, stack, heap)."""
    L = list(locals_)
    S = list(stack)
    H = bytearray(heap)

    def rd(a, n):
        return int.from_bytes(H[a - HEAP:a - HEAP + n], "big")

    def wr(a, n, v):
        H[a - HEAP:a - HEAP + n] = (v & ((1 << (8 * n)) - 1)).to_bytes(n, "big")

    def sx(v, bits):
        return v - (1 << bits) if v & (1 << (bits - 1)) else v

    steps = 0
    while steps < max_steps:
        if single and steps == 1:
            return pc, L, S, H
        steps += 1
        op = code[pc]
        wide = False
        p = pc
        if op == 0xC4:
            wide = True
            op = code[pc + 1]
            p = pc + 1
        if op not in SUPPORTED or (wide and op not in (0x15, 0x16, 0x17, 0x18, 0x19, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x84)):
            return pc, L, S, H
        n = (code[p + 1] << 8 | code[p + 2]) if wide else (code[p + 1] if p + 1 < len(code) else 0)
        nxt = pc + op_len(code, pc)
        b16 = struct.unpack(">h", bytes(code[pc + 1:pc + 3]))[0] if pc + 2 < len(code) else 0
        if op == 0x00:
            pass
        elif op == 0x01:
            S.append(0)
        elif 0x02 <= op <= 0x08:
            S.append(s32(op - 3))
        elif op in (0x09, 0x0A):
            S += [0, op - 0x09]
        elif op == 0x0B:
            S.append(0)
        elif op == 0x0C:
            S.append(0x3F800000)
        elif op == 0x0D:
            S.append(0x40000000)
        elif op in (0x0E, 0x0F):
            S += [0x3FF00000 if op == 0x0F else 0, 0]
        elif op == 0x10:
            S.append(struct.unpack("b", bytes([code[pc + 1]]))[0])
        elif op == 0x11:
            S.append(b16)
        elif op in (0x15, 0x17, 0x19):
            S.append(L[n])
        elif op in (0x16, 0x18):
            S += [L[n], L[n + 1]]
        elif 0x1A <= op <= 0x2D:
            k = (op - 0x1A) % 4
            if op in range(0x1E, 0x22) or op in range(0x26, 0x2A):
                S += [L[k], L[k + 1]]
            else:
                S.append(L[k])
        elif op in (0x36, 0x38, 0x3A):
            L[n] = S.pop()
        elif op in (0x37, 0x39):
            L[n + 1] = S.pop()
            L[n] = S.pop()
        elif 0x3B <= op <= 0x4E:
            k = (op - 0x3B) % 4
            if op in range(0x3F, 0x43) or op in range(0x47, 0x4B):
                L[k + 1] = S.pop()
                L[k] = S.pop()
            else:
                L[k] = S.pop()
        elif op == 0x57:
            S.pop()
        elif op == 0x58:
            S.pop(); S.pop()
        elif op == 0x59:
            S.append(S[-1])
        elif op == 0x5A:
            b = S.pop(); a = S.pop(); S += [b, a, b]
        elif op == 0x5B:
            c = S.pop(); b = S.pop(); a = S.pop(); S += [c, a, b, c]
        elif op == 0x5C:
            S += S[-2:]
        elif op == 0x5D:
            c = S.pop(); b = S.pop(); a = S.pop(); S += [b, c, a, b, c]
        elif op == 0x5E:
            d = S.pop(); c = S.pop(); b = S.pop(); a = S.pop(); S += [c, d, a, b, c, d]
        elif op == 0x5F:
            b = S.pop(); a = S.pop(); S += [b, a]
        elif op in (0x60, 0x64, 0x68, 0x6C, 0x70, 0x78, 0x7A, 0x7C, 0x7E, 0x80, 0x82):
            b = s32(S[-1]); a = s32(S[-2])
            if op in (0x6C, 0x70) and b == 0:
                return pc, L, S, H
            S.pop(); S.pop()
            r = {0x60: lambda: a + b, 0x64: lambda: a - b, 0x68: lambda: a * b,
                 0x6C: lambda: jdiv(a, b), 0x70: lambda: jrem(a, b),
                 0x78: lambda: a << (b & 31), 0x7A: lambda: a >> (b & 31),
                 0x7C: lambda: (a & M32) >> (b & 31),
                 0x7E: lambda: a & b, 0x80: lambda: a | b, 0x82: lambda: a ^ b}[op]()
            S.append(s32(r))
        elif op == 0x74:
            S.append(s32(-s32(S.pop())))
        elif op == 0x76:
            S.append(S.pop() ^ 0x80000000)
        elif op in FLOATOPS:
            float_op(op, S)
        elif op in (0x79, 0x7B, 0x7D):
            n = S.pop() & 63
            lo = S.pop(); hi = S.pop()
            v = (hi << 32) | lo
            if op == 0x7B and hi >> 31:
                v -= 1 << 64
            v = (v << n if op == 0x79 else v >> n) & ((1 << 64) - 1)
            S += [v >> 32, v & M32]
        elif op in (0xB6, 0xB7, 0xB8, 0xB9):
            idx = code[pc + 1] << 8 | code[pc + 2]
            n = CALLS[idx][0] + (0 if op == 0xB8 else 1)
            args = S[len(S) - n:]
            if op != 0xB8 and args[0] == 0:
                return pc, L, S, H
            if idx in CALLEES:
                c = CALLEES[idx]
                p2, _, S2, H2 = reference(c.code, args + [0] * (c.maxlocals - len(args)), [], H)
                if c.code[p2] not in range(0xAC, 0xB2):
                    return pc, L, S, H      # exception
                H = H2
                del S[len(S) - n:]
                S += S2[len(S2) - c.result:] if c.result else []
            else:
                del S[len(S) - n:]
                S += call_result(idx, args)
        elif op in (0x61, 0x65, 0x69, 0x7F, 0x81, 0x83, 0x94):
            bl = S.pop(); bh = S.pop(); al = S.pop(); ah = S.pop()
            a = (ah << 32) | al
            b = (bh << 32) | bl
            if op == 0x94:
                sa = a - (1 << 64) if a >> 63 else a
                sb = b - (1 << 64) if b >> 63 else b
                S.append(1 if sa > sb else (M32 if sa < sb else 0))
            else:
                r = {0x61: a + b, 0x65: a - b, 0x69: a * b, 0x7F: a & b, 0x81: a | b, 0x83: a ^ b}[op] & ((1 << 64) - 1)
                S += [r >> 32, r & M32]
        elif op == 0x75:
            l = S.pop(); h = S.pop()
            r = (-((h << 32) | l)) & ((1 << 64) - 1)
            S += [r >> 32, r & M32]
        elif op == 0x84:
            d = struct.unpack(">h", bytes(code[p + 3:p + 5]))[0] if wide else struct.unpack("b", bytes([code[p + 2]]))[0]
            L[n] = s32(s32(L[n]) + d)
        elif op == 0x85:
            a = s32(S.pop()); S += [-1 if a < 0 else 0, a]
        elif op == 0x88:
            lo = S.pop(); S.pop(); S.append(lo)
        elif op == 0x91:
            v = S.pop() & 0xFF; S.append(v - 256 if v & 0x80 else v)
        elif op == 0x92:
            S.append(S.pop() & 0xFFFF)
        elif op == 0x93:
            v = S.pop() & 0xFFFF; S.append(v - 65536 if v & 0x8000 else v)
        elif 0x99 <= op <= 0x9E or op in (0xC6, 0xC7):
            a = s32(S.pop())
            t = {0x99: a == 0, 0x9A: a != 0, 0x9B: a < 0, 0x9C: a >= 0, 0x9D: a > 0, 0x9E: a <= 0,
                 0xC6: a == 0, 0xC7: a != 0}[op]
            if t:
                nxt = pc + b16
        elif 0x9F <= op <= 0xA6:
            b = s32(S.pop()); a = s32(S.pop())
            t = {0x9F: a == b, 0xA0: a != b, 0xA1: a < b, 0xA2: a >= b, 0xA3: a > b, 0xA4: a <= b,
                 0xA5: a == b, 0xA6: a != b}[op]
            if t:
                nxt = pc + b16
        elif op == 0xA7:
            nxt = pc + b16
        elif op in (0xAA, 0xAB):
            b = pc + 1 + (3 - (pc & 3))
            w = lambda i: s32(int.from_bytes(bytes(code[b + 4 * i:b + 4 * i + 4]), "big"))
            k = s32(S.pop())
            nxt = pc + w(0)
            if op == 0xAA:
                if w(1) <= k <= w(2):
                    nxt = pc + w(3 + k - w(1))
            else:
                for i in range(w(1)):
                    if w(2 + 2 * i) == k:
                        nxt = pc + w(3 + 2 * i)
                        break
        elif op == 0x14:
            v = CONSTS2[code[pc + 1] << 8 | code[pc + 2]]
            S += [v >> 32, v & M32]
        elif op in (0x12, 0x13):
            idx = code[pc + 1] if op == 0x12 else (code[pc + 1] << 8 | code[pc + 2])
            if idx in CONSTS:
                S.append(CONSTS[idx])
            elif idx in HANDLES:
                S.append(HANDLES[idx])
            else:
                return pc, L, S, H
        elif 0x2E <= op <= 0x35 or 0x4F <= op <= 0x56:
            store = op >= 0x4F
            two = op in (0x2F, 0x31, 0x50, 0x52)
            k = (2 if two else 1) if store else 0
            arr = S[-2 - k]
            idx = s32(S[-1 - k])
            if arr == 0 or idx < 0 or idx >= ARRAYS[arr][2]:
                return pc, L, S, H
            base, esize, _ = ARRAYS[arr]
            a = base + idx * esize
            if store:
                if two:
                    wr(a, 4, S[-2]); wr(a + 4, 4, S[-1])
                else:
                    wr(a, esize, S[-1])
                del S[-2 - k:]
            else:
                del S[-2:]
                if two:
                    S += [rd(a, 4), rd(a + 4, 4)]
                elif op == 0x33:
                    S.append(sx(rd(a, 1), 8))
                elif op == 0x34:
                    S.append(rd(a, 2))
                elif op == 0x35:
                    S.append(sx(rd(a, 2), 16))
                else:
                    S.append(rd(a, 4))
        elif op == 0xBE:
            arr = S[-1]
            if arr == 0:
                return pc, L, S, H
            S[-1] = ARRAYS[arr][2]
        elif op in (0xB4, 0xB5):
            idx = code[pc + 1] << 8 | code[pc + 2]
            if idx not in IFIELDS:
                return pc, L, S, H
            ty, fpos = IFIELDS[idx]
            two = ty in "JD"
            obj = S[-1] if op == 0xB4 else S[-(3 if two else 2)]
            if obj == 0:
                return pc, L, S, H
            a = rd(obj, 4)
            a = a + rd(a + IVAR_OFF, 4) + fpos
            if op == 0xB4:
                S.pop()
                v = rd(a, 4)
                if ty == "Z":
                    S.append(1 if v == 1 else 0)
                elif ty == "B":
                    S.append(sx(v & 0xFF, 8))
                elif ty == "C":
                    S.append(v & 0xFFFF)
                elif ty == "S":
                    S.append(sx(v & 0xFFFF, 16))
                elif two:
                    S += [v, rd(a + 4, 4)]
                else:
                    S.append(v)
            else:
                if two:
                    wr(a, 4, S[-2]); wr(a + 4, 4, S[-1]); del S[-3:]
                else:
                    wr(a, 4, S[-1]); del S[-2:]
        elif op in (0xB2, 0xB3):
            idx = code[pc + 1] << 8 | code[pc + 2]
            if idx not in SFIELDS:
                return pc, L, S, H
            ty, a = SFIELDS[idx]
            if op == 0xB2:
                if ty == "Z":
                    S.append(rd(a, 1))
                elif ty == "B":
                    S.append(sx(rd(a, 1), 8))
                elif ty == "C":
                    S.append(rd(a, 2))
                elif ty == "S":
                    S.append(sx(rd(a, 2), 16))
                elif ty in "JD":
                    S += [rd(a, 4), rd(a + 4, 4)]
                else:
                    S.append(rd(a, 4))
            else:
                if ty == "Z":
                    wr(a, 1, 1 if S.pop() else 0)
                elif ty == "B":
                    wr(a, 1, S.pop())
                elif ty in "CS":
                    wr(a, 2, S.pop())
                elif ty in "JD":
                    lo = S.pop(); hi = S.pop(); wr(a, 4, hi); wr(a + 4, 4, lo)
                else:
                    wr(a, 4, S.pop())
        else:
            raise Exception("reference: op %02x" % op)
        S = [v & M32 for v in S]
        L = [v & M32 for v in L]
        pc = nxt
    raise Exception("reference: too many steps")


# ---------------------------------------------------------------- emulator

class Runner:
    """Runs generated code. The stubs of the VM (jit68k.c) are replaced by
    small ones that call back into Python; they destroy every register the
    real ones may change."""

    def __init__(self, lib, cpu, stub):
        self.lib = lib
        self.cpu = cpu
        self.fpstub = stub      # use fpCompareStub
        self.m = Machine.from_name(cpu, 1024)
        self.mem = self.m.get_mem()
        self.traps = self.m.get_traps()
        self.addr = 0x3000
        self.gaveup = 0
        self.code = None
        self.locals = None
        self.idiv = self._stub(self._idiv(jdiv), [0x4E75])
        self.irem = self._stub(self._idiv(jrem), [0x4E75])
        # moveq #-1,d0; rts
        self.exit = self._stub(self._exit, [0x70FF, 0x4E75])
        # tst.l d0; bne.s +2; rts; addq.l #4,sp; moveq #-1,d0; rts
        tail = [0x4A80, 0x6602, 0x4E75, 0x588F, 0x70FF, 0x4E75]
        self.op = self._stub(self._op, tail)
        self.math = self._stub(self._math, [0x4E75])
        self.compare = self._stub(self._compare, [0x4E74, 16])      # (rtd)
        self.calls = [self._stub(self._call(op), tail) for op in (0xB6, 0xB7, 0xB8, 0xB9)]
        # jitEnter: movem.l d2-d7/a2-a6,-(sp); arguments; jsr (a0);
        # movem.l d1-d2/a3,RESULT; movem.l (sp)+,...; rts
        self.enter = self._stub(None, [0x48E7, 0x3F3E] + ([0xF23C, 0x9000, 0, 0x80] if cpu == "68040" else []) +
                               [0x206F, 0x0030, 0x246F, 0x0034, 0x266F, 0x0038,
                                       0x286F, 0x003C, 0x4E90, 0x48F9, 0x2806, 0x0000, RESULT, 0x4CDF, 0x7CFC, 0x4E75])

    def _stub(self, fn, words):
        if fn:
            words = [0xA000 | self.traps.alloc(fn)] + words
        addr = self.addr
        for w in words:
            self.mem.w16(self.addr, w)
            self.addr += 2
        return addr

    def _clobber(self, regs):
        for r in regs:
            self.m.get_cpu().w_reg(r, 0xBAD00000 + r)

    def _idiv(self, fn):
        def handler(opcode, pc):
            sp = self.m.get_cpu().r_sp()
            a = s32(self.mem.r32(sp + 4))
            b = s32(self.mem.r32(sp + 8))
            self._clobber([1, 8, 9])
            self.m.get_cpu().w_reg(0, fn(a, b) & M32)
        return handler

    def _env(self):
        assert self.m.get_cpu().r_reg(13) == ENV, "a5 is not env"

    def _exit(self, opcode, pc):
        self._env()
        cpu = self.m.get_cpu()
        self.mem.w32(FRAME + 16, cpu.r_reg(0) & 0xFFFF)
        self.mem.w32(FRAME + 28, (cpu.r_reg(11) - STACK) // 4)

    def _step(self, bpc, regs=range(8)):
        """Runs the byte code at bpc on the values in memory; returns 1 for an exception"""
        self._env()
        cpu = self.m.get_cpu()
        n = (cpu.r_reg(11) - STACK) // 4
        S = [self.mem.r32(STACK + 4 * i) for i in range(n)]
        L = [self.mem.r32(LOCALS + 4 * i) for i in range(FRAMELOCALS)]
        H = bytearray(self.mem.r_block(HEAP, HEAPSIZE))
        npc, L, S, H = reference(self.code, L, S, H, pc=bpc, single=True)
        self._clobber(list(regs) + [8, 9])
        if npc == bpc:
            self.mem.w32(FRAME + 16, bpc)
            self.mem.w32(FRAME + 28, n)
            cpu.w_reg(0, 1)
            return None
        cpu.w_reg(0, 0)
        self.mem.w_block(HEAP, bytes(H))         # (a method may change fields)
        return S

    def _op(self, opcode, pc):
        cpu = self.m.get_cpu()
        S = self._step(cpu.r_reg(0) & 0xFFFF, range(3))      # (C functions keep D3-D7)
        if S is not None:
            for i, v in enumerate(S):
                self.mem.w32(STACK + 4 * i, v)
            cpu.w_reg(11, STACK + 4 * len(S))

    def _math(self, opcode, pc):
        """The stubs of jitmath.S; which one it is says the byte code behind the last"""
        cpu = self.m.get_cpu()
        ret = self.mem.r32(cpu.r_sp())
        op = self.mathops[ret - CODE - 6]
        n = (cpu.r_reg(11) - STACK) // 4
        S = [self.mem.r32(STACK + 4 * i) for i in range(n)]
        two = op in (0x63, 0x67, 0x6B, 0x6F, 0x87, 0x8D)
        float_op(op, S)
        self._clobber(list(range(8)) + [8, 9])
        cpu.w_reg(11, STACK + 4 * (len(S) - (2 if two else 1)))
        for i, v in enumerate(S[-2:] if two else S[-1:]):
            cpu.w_reg(1 + i, v & M32)

    def _compare(self, opcode, pc):
        sp = self.m.get_cpu().r_sp()
        a = from_double(self.mem.r32(sp + 12), self.mem.r32(sp + 16))
        b = from_double(self.mem.r32(sp + 4), self.mem.r32(sp + 8))
        assert a != a or b != b, "fpCompareStub without NaN"

    def _call(self, op):
        def handler(opcode, pc):
            cpu = self.m.get_cpu()
            bpc = cpu.r_reg(0) & 0xFFFF
            idx = self.code[bpc + 1] << 8 | self.code[bpc + 2]
            nargs, nres = CALLS[idx]
            if idx in CALLEES:
                self.gaveup += 1
            assert self.code[bpc] == op and cpu.r_reg(9) == 0xCA110000 + idx
            if op != 0xB8:
                assert cpu.r_reg(1) == self.mem.r32(cpu.r_reg(11) - 4 * (nargs + 1)), "object in d1"
            S = self._step(bpc)
            if S is not None:
                cpu.w_reg(11, STACK + 4 * (len(S) - nres))
                for i in range(nres):
                    cpu.w_reg(1 + i, S[len(S) - nres + i])
        return handler

    def run(self, code, locals_, stack, heap, verbose=False, instance=False, stop=False, inline=True,
            start=0, regions=True):
        lib = self.lib
        t = JitTarget()
        t.cpu020 = t.mul64 = 1 if self.cpu != "68000" else 0
        t.fpu = 1 if self.cpu == "68040" else 0
        if self.fpstub:
            t.fpCompareStub = self.compare
        # one address each, replaced by that of the stub below
        for o in FLOATOPS if not t.fpu else (0x8B, 0x8E):
            t.mathStub[o - 0x62] = 0x3A7B0000 + o
        t.idivHelper, t.iremHelper = self.idiv, self.irem
        t.arrayLengthOffset, t.arrayDataOffset = ALEN_OFF, 40
        t.resolveField, t.resolveConst, t.resolveCall = RF, RC, RL
        t.exitStub, t.opStub = self.exit, self.op
        for i in range(4):
            t.callStub[i] = self.calls[i]
        t.isInstance = 1 if instance else 0
        if inline:
            t.resolveInline = RI
        if poll:
            t.pollFlag = POLLFLAG
        t.noRegions = 0 if regions else 1
        t.nullArray = NULLARRAY
        self.mem.w32(NULLARRAY, NULLARRAY + 16)
        self.mem.w32(NULLARRAY + 16 + ALEN_OFF, 0)
        self.mem.w32(THREAD + 4, ENV)
        size = lib.JitCodeEstimate(len(code))
        out = ctypes.create_string_buffer(size)
        entry = (ctypes.c_ushort * len(code))()
        st = JitStats()
        scratch = ctypes.create_string_buffer(lib.JitScratchSize(len(code)))
        n = lib.JitEmit(bytes(code), len(code), ctypes.byref(t), out, size, entry, scratch, ctypes.byref(st))
        if n < 0:
            raise Exception("JitEmit failed")
        self.size = n
        self.code = code
        blob = out.raw[:n]
        self.mathops = {}
        for i in range(0, n - 4, 2):
            if blob[i:i + 5] == bytes([0x4E, 0xB9, 0x3A, 0x7B, 0]):
                self.mathops[i] = blob[i + 5]
                blob = blob[:i + 2] + self.math.to_bytes(4, "big") + blob[i + 6:]
        self.loops = st.loopCount
        if poll:                # tst.l POLLFLAG: the exits of the loops
            assert not st.loopCount
            self.loops = blob.count(b"\x4a\xb9" + POLLFLAG.to_bytes(4, "big"))
            self.mem.w32(POLLFLAG, 1 if stop else 0)
        if stop:                # what JitOpenLoops() in the VM does
            blob = bytearray(blob)
            for i in range(st.loopCount):
                p = st.loops[i].pos
                blob[p:p + 2] = bytes(b16(st.loops[i].other))
            blob = bytes(blob)
        if verbose:
            disasm(blob, entry, code, self.cpu)
        mem = self.mem
        mem.w_block(CODE, blob)
        for i in range(FRAMELOCALS):
            mem.w32(LOCALS + 4 * i, locals_[i] & M32)
        for i in range(STACKSIZE):
            mem.w32(STACK + 4 * i, (stack[i] & M32) if i < len(stack) else 0xDEADBEEF)
        mem.w32(FRAME + 16, 0x12345)
        mem.w32(FRAME + 28, 0x5555)
        mem.w32(FRAME + 36, STACK)
        mem.w_block(HEAP, bytes(heap))
        e = entry[start]
        assert e != 0xFFFF
        sp = SP - 16
        mem.w32(sp, CODE + (e & 0x7FFF))
        mem.w32(sp + 4, LOCALS)
        mem.w32(sp + 8, STACK + 4 * len(stack))
        mem.w32(sp + 12, FRAME)
        cpu = self.m.get_cpu()
        for r in range(2, 7):
            cpu.w_reg(r, 0x1110 * r)
        for r in range(2, 7):
            cpu.w_reg(8 + r, 0x2220 * r)
        self.m.prepare(self.enter, sp)
        er = self.m.execute(2000000)
        self.cycles = er.cycles
        if not self.m.was_exit(er):
            raise Exception("did not return: %r pc=%x" % (er, cpu.r_pc()))
        for r in range(2, 7):
            assert cpu.r_reg(r) == 0x1110 * r, "d%d clobbered" % r
            assert cpu.r_reg(8 + r) == 0x2220 * r, "a%d clobbered" % r
        assert cpu.r_sp() == SP - 16, "sp %x" % cpu.r_sp()
        ret = s32(cpu.r_reg(0))
        assert mem.r32(RESULT + 12) == ENV, "a5 is not env"
        L = [mem.r32(LOCALS + 4 * i) for i in range(FRAMELOCALS)]
        H = bytearray(mem.r_block(HEAP, HEAPSIZE))
        if ret >= 0:            # returned: only the result counts
            assert code[st.returnPc] in range(0xAC, 0xB2)
            return "return", None, [mem.r32(RESULT + 4 * i) for i in range(ret)], H, st, entry
        assert ret == -1
        sptr = mem.r32(FRAME + 28)
        S = [mem.r32(STACK + 4 * i) for i in range(sptr)]
        return mem.r32(FRAME + 16), L, S, H, st, entry


def disasm(blob, entry, code, cpu):
    try:
        import capstone
    except ImportError:
        print("(capstone missing)")
        return
    md = capstone.Cs(capstone.CS_ARCH_M68K, capstone.CS_MODE_M68K_020 if cpu == "68020" else capstone.CS_MODE_M68K_000)
    rev = {}
    for pc, e in enumerate(entry):
        if e != 0xFFFF:
            rev.setdefault(e & 0x7FFF, []).append((pc, e))
    for ins in md.disasm(blob, 0):
        for pc, e in rev.get(ins.address, []):
            print("  ; pc %d op %02x%s" % (pc, code[pc], " (noenter)" if e & 0x8000 else ""))
        print("    %04x: %-8s %s" % (ins.address, ins.mnemonic, ins.op_str))


# ---------------------------------------------------------------- programs

def b16(v):
    return [(v >> 8) & 0xFF, v & 0xFF]


class Asm:
    def __init__(self):
        self.code = []
        self.labels = {}
        self.fix = []

    def op(self, *b):
        self.code += list(b)
        return self

    def br(self, op, label):
        self.fix.append((len(self.code), label))
        self.code += [op, 0, 0]
        return self

    def label(self, name):
        self.labels[name] = len(self.code)
        return self

    def done(self):
        for pos, l in self.fix:
            d = self.labels[l] - pos
            self.code[pos + 1:pos + 3] = b16(d & 0xFFFF)
        return self.code


EDGE = [0, 1, -1, 2, 7, -7, 31, 32, 33, 127, -128, 255, 32767, -32768, 65535, 65536, 0x7FFFFFFF, -0x80000000,
        0x12345678, -0x12345678, 1000003]


def rnd_val(r):
    return r.choice(EDGE) if r.random() < 0.6 else r.randint(-(1 << 31), (1 << 31) - 1)


BIN = [0x60, 0x64, 0x68, 0x6C, 0x70, 0x78, 0x7A, 0x7C, 0x7E, 0x80, 0x82]


# Locals with references, first local with an int (0 is "this" in a method
# that is called with an object)
SAFE = False             # few exceptions, for loops
FLOATS = 0.04            # how often rnd_program() calls rnd_float()
REFS = {-1: 5, 0: 6, 1: 7}
LOW = 0


def heap_op(r, a):
    """Emits a field/array/ldc op with its inputs; returns the stack depth change."""
    def handle(kind):
        loc = REFS.get(kind)
        if loc and r.random() < 0.7:
            if r.random() < 0.1 and loc >= NINTS:
                a.op(0x12, 58 if r.random() < (0.02 if SAFE else 0.2) else (50 if kind < 0 else 51 + kind), 0x3A, loc)   # astore
            a.op(0x19, loc)
        else:
            a.op(0x12, 58 if r.random() < (0.01 if SAFE else 0.05) else (50 if kind < 0 else 51 + kind))

    def index(n):
        if SAFE and r.random() < 0.96:
            if r.random() < 0.5:
                a.op(0x10, r.randrange(n))
            else:                                               # local & 3
                a.op(0x15, r.randrange(NLOCALS), 0x06, 0x7E)
            return
        a.op(0x10, r.choice([0, 1, n - 1, n, 0xFF, r.randrange(n), r.randrange(n)]))

    def value(two):
        for _ in range(2 if two else 1):
            if r.random() < 0.5:
                a.op(0x15, r.randrange(NLOCALS))
            else:
                a.op(0x11, *b16(r.randrange(65536)))
    lens = [6, 10, 5, 5, 4]
    k = r.random()
    kind = r.randrange(5)
    if k < 0.25:
        handle(kind)
        index(lens[kind])
        a.op([r.choice([0x2E, 0x30, 0x32]), 0x33, 0x34, 0x35, r.choice([0x2F, 0x31])][kind])
        return 2 if kind == 4 else 1
    if k < 0.45:
        handle(kind)
        index(lens[kind])
        value(kind == 4)
        a.op([r.choice([0x4F, 0x51, 0x53]), 0x54, 0x55, 0x56, r.choice([0x50, 0x52])][kind])
        return 0
    if k < 0.5:
        handle(kind)
        a.op(0xBE)
        return 1
    if k < 0.65:
        cp = r.choice(list(IFIELDS) + ([] if SAFE else [30]))
        handle(-1)
        a.op(0xB4, 0, cp)
        return 2 if cp in IFIELDS and IFIELDS[cp][0] in "JD" else 1
    if k < 0.75:
        cp = r.choice(list(IFIELDS) + ([] if SAFE else [30]))
        handle(-1)
        two = cp in IFIELDS and IFIELDS[cp][0] in "JD"
        value(two)
        a.op(0xB5, 0, cp)
        return 0
    if k < 0.85:
        cp = r.choice(list(SFIELDS) + ([] if SAFE else [31]))
        a.op(0xB2, 0, cp)
        return 2 if cp in SFIELDS and SFIELDS[cp][0] in "JD" else 1
    if k < 0.93:
        cp = r.choice(list(SFIELDS) + ([] if SAFE else [31]))
        value(cp in SFIELDS and SFIELDS[cp][0] in "JD")
        a.op(0xB3, 0, cp)
        return 0
    cp = r.choice(list(CONSTS) + ([] if SAFE else [49]))
    if r.random() < 0.5:
        a.op(0x12, cp)
    else:
        a.op(0x13, 0, cp)
    return 1


def rnd_float(r, a, label, depth):
    """Float and double operations. Returns the change of the stack depth, and
    a label for that depth if there is a branch"""
    def double():
        k = r.random()
        if k < 0.35:
            a.op(0x15, r.randrange(NLOCALS), 0x87)              # iload, i2d
        elif k < 0.6:
            a.op(0x14, 0, r.choice(list(DOUBLES)))
        elif k < 0.7:
            a.op(r.choice([0x0E, 0x0F]))
        elif k < 0.8:
            single()
            a.op(0x8D)
        elif k < 0.9 and saved:
            a.op(0x18, r.choice(saved))
        else:
            a.op(0x15, r.randrange(NLOCALS), 0x87, 0x5C)        # i2d, dup2
            a.op(r.choice([0x63, 0x6B, 0x67]))

    def single():
        k = r.random()
        if k < 0.5:
            a.op(0x15, r.randrange(NLOCALS), 0x86)
        elif k < 0.8:
            a.op(r.choice([0x0B, 0x0C, 0x0D]))
        else:
            a.op(0x14, 0, r.choice(list(DOUBLES)), 0x90)

    saved = []
    if r.random() < 0.25:                                       # float
        single()
        for _ in range(r.randrange(4)):
            single()
            a.op(r.choice([0x62, 0x66, 0x6A, 0x6E]))
            if r.random() < 0.2:
                a.op(0x76)
        k = r.random()
        if k < 0.3:
            single()
            a.op(r.choice([0x95, 0x96]))
            if r.random() < 0.7:
                a.br(r.randrange(0x99, 0x9F), label)
                return 0, 0
        elif k < 0.6:
            a.op(0x8B)
        return 1, None
    n = 1
    double()
    for _ in range(r.randrange(8)):
        k = r.random()
        if k < 0.4 and n < 6:
            double()
            n += 1
        elif k < 0.75 and n > 1:
            a.op(r.choice([0x63, 0x67, 0x6B, 0x6F]))
            n -= 1
        elif k < 0.8:
            a.op(0x77)
        elif k < 0.85:
            a.op(0x5C, 0x63)
        elif k < 0.95 and LOW < NINTS - 1:
            v = r.randrange(LOW, NINTS - 1)
            saved = [x for x in saved if abs(x - v) > 1] + [v]
            a.op(*(r.choice([[], [0x5C]]) + [0x39, v]))
            if a.code[-3] != 0x5C or len(a.code) < 3:
                a.op(0x18, v)
        elif -1 in REFS:
            a.op(0x12, 54 + 1, 0x10, r.randrange(4), 0x31)      # daload
            n += 1
    while n > 1:
        a.op(r.choice([0x63, 0x67, 0x6B, 0x6F]))
        n -= 1
    k = r.random()
    if k < 0.3:
        double()
        a.op(r.choice([0x97, 0x98]))
        if r.random() < 0.7:
            a.br(r.randrange(0x99, 0x9F), label)
            return 0, 0
        return 1, None
    if k < 0.4:
        a.op(0x8E)
        return 1, None
    if k < 0.5:
        a.op(0x90)
        return 1, None
    if k < 0.6:
        a.op(0xB3, 0, 28)
        return 0, None
    return 2, None


def rnd_callee(r, idx):
    """A short method for the invoke entry idx; may call those with smaller numbers"""
    global NLOCALS, NINTS, REFS, LOW
    nargs, nres = CALLS[idx]
    this = 0 if idx >= 75 else 1
    maxl = max(4, nargs + this) + r.randrange(3)
    saved = NLOCALS, NINTS, REFS, LOW
    NLOCALS = NINTS = maxl
    REFS, LOW = ({-1: 0}, 1) if this else ({}, 0)
    init = []
    for k in range(nargs + this, maxl):
        init += [0x03, 0x36, k]
    while True:
        code, depth = rnd_program(r, r.randrange(1, 14), callee=(nres, init, idx))
        if 0xC4 not in code or r.random() < 0.05:   # (wide is not inlined)
            break
    NLOCALS, NINTS, REFS, LOW = saved
    guard = 0 if r.random() < 0.5 else CLASS if r.random() < 0.9 else CLASS + 4
    return Callee(code, nargs, maxl, nres, guard, 1 if r.random() < 0.95 else r.choice([0, -1]))


def make_callees(r):
    for idx in list(CALLEES):
        del CALLEES[idx], CALLS[idx]
    for idx in range(70, 80):
        CALLS[idx] = r.choice([(0, 0), (0, 1), (1, 1), (2, 1), (3, 1), (1, 0), (2, 0), (2, 2), (4, 1), (1, 2)])
        CALLEES[idx] = rnd_callee(r, idx)


def rnd_call(r, a, limit):
    """An invoke with its arguments; returns the slots of the result"""
    idx = r.choice([i for i in CALLS if i < limit])
    op = 0xB8 if idx >= 75 else r.choice([0xB6, 0xB7, 0xB9]) if idx >= 70 else r.choice([0xB6, 0xB7, 0xB8, 0xB9])
    if op != 0xB8:
        if -1 in REFS and r.random() < 0.8:
            a.op(0x19, REFS[-1])
        else:
            a.op(0x12, 50)
    for _ in range(CALLS[idx][0]):
        k = r.random()
        if k < 0.6:
            a.op(0x15, r.randrange(NLOCALS))
        elif k < 0.8:
            a.op(0x10, r.randrange(256))
        else:
            a.op(0x15, r.randrange(NLOCALS), r.choice([0x74, 0x91, 0x92, 0x93]))
    a.op(op, 0, idx)
    if op == 0xB9:
        a.op(1, 0)
    return CALLS[idx][1]


def rnd_program(r, length, callee=None, calls=0.03, body=False):
    """Random stack-consistent int code with forward branches; ends with an unsupported op (ireturn)."""
    a = Asm()
    limit = 1000
    if callee:
        a.op(*callee[1])
        limit = callee[2]
        calls = 0.15 if limit > 70 and r.random() < 0.5 else 0
    depth = 0
    lab = 0
    pending = []  # (label, depth at target)
    for _ in range(length):
        # close pending branches whose depth matches
        for p in list(pending):
            if p[1] == depth and r.random() < 0.5:
                a.label(p[0])
                pending.remove(p)
        if callee and r.random() < 0.12:
            # an exception or another return: if(local <cond> 0) ...
            l = "L%d" % lab
            lab += 1
            a.op(0x15, r.randrange(NLOCALS))
            a.br(r.choice(list(range(0x99, 0x9F))), l)
            if depth or r.random() < 0.5:
                a.op(0xBB, 0, 1)                 # new
            else:
                for _ in range(callee[0]):
                    a.op(0x15, r.randrange(NLOCALS))
                a.op([0xB1, 0xAC, 0xAD][callee[0]])
            a.label(l)
        if calls and r.random() < calls and (not callee or limit > 70):
            depth += rnd_call(r, a, limit)
        c = r.random()
        if depth < 2 or c < 0.25:
            k = r.random()
            if k < 0.4:
                a.op(0x15, r.randrange(NLOCALS)) if r.random() < 0.5 else a.op(0x1A + r.randrange(4))
            elif k < 0.6:
                a.op(0x10, r.randrange(256))
            elif k < 0.7:
                a.op(0x11, *b16(r.randrange(65536)))
            elif k < 0.8:
                a.op(0x02 + r.randrange(7))
            else:
                a.op(0xC4, 0x15, *b16(r.randrange(NLOCALS)))
            depth += 1
        elif c < 0.35:
            # an operator with a constant: shifts, adds instead of mul and div
            a.op(0x10, r.choice([0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 16, 24, 64, 100, 127, 0xFF, 0xFE, 0x80, 31, 15, 20]))
            a.op(r.choice(BIN))
        elif c < 0.55:
            a.op(r.choice(BIN))
            depth -= 1
        elif c < 0.62:
            a.op(r.choice([0x74, 0x91, 0x92, 0x93]))
        elif c < 0.68:
            a.op(0x36, r.randrange(LOW, NINTS)) if r.random() < 0.5 else a.op(0x3B + r.randrange(LOW, 4))
            depth -= 1
        elif c < 0.72:
            if r.random() < 0.5:
                a.op(0x84, r.randrange(LOW, NINTS), r.choice([1, 0xFF, 8, 0xF8, r.randrange(256)]))
            else:
                a.op(0xC4, 0x84, *b16(r.randrange(LOW, NINTS)), *b16(r.randrange(65536)))
        elif c < 0.80:
            k = r.choice([0x57, 0x58, 0x59, 0x5A, 0x5C, 0x5F] + ([0x5B, 0x5D] if depth >= 3 else []) + ([0x5E] if depth >= 4 else []))
            a.op(k)
            depth += {0x57: -1, 0x58: -2, 0x59: 1, 0x5A: 1, 0x5B: 1, 0x5C: 2, 0x5D: 2, 0x5E: 2, 0x5F: 0}[k]
        elif c < 0.84:
            # long round trip: i2l, l2i, lstore/lload, long arithmetic
            k = r.random()
            if k < 0.4:
                lop = r.choice([0x61, 0x65, 0x69, 0x7F, 0x81, 0x83, 0x94])
                hi = r.random() < 0.5
                if r.random() < 0.5:
                    a.op(0x57, 0x16, r.randrange(NLOCALS - 1))   # pop, lload
                else:
                    a.op(0x85)
                if hi:   # dup2, ladd: doubles the value, with a carry into the high word
                    a.op(0x5C, r.choice([0x61, 0x69, 0x65, 0x7F]))
                c2 = r.random()
                if c2 < 0.3:
                    a.op(0x14, 0, r.choice(list(CONSTS2)), lop)  # ldc2_w
                elif c2 < 0.6:
                    a.op(0x16, r.randrange(NLOCALS - 1), lop)   # lload: any 64 bit value
                elif c2 < 0.8:                                  # shift
                    if r.random() < 0.7:
                        a.op(0x10, r.choice([0, 1, 2, 8, 9, 15, 16, 20, 31, 32, 33, 40, 48, 63, r.randrange(256)]))
                    else:
                        a.op(0x15, r.randrange(NLOCALS))
                    lop = r.choice([0x79, 0x7B, 0x7D])
                    a.op(lop)
                else:
                    a.op(0x15, r.randrange(NLOCALS), 0x85, lop)
                if lop == 0x94 and r.random() < 0.6:            # lcmp and a branch
                    l = "L%d" % lab
                    lab += 1
                    a.br(r.randrange(0x99, 0x9F), l)
                    pending.append((l, depth - 1))
                    depth -= 1
                elif lop != 0x94:
                    if r.random() < 0.3:
                        n = r.randrange(LOW, NINTS - 1)
                        a.op(0x37, n, 0x16, n)
                    a.op(0x88)
            elif k < 0.5:
                a.op(0x85, 0x75, 0x88)
            elif r.random() < 0.5:
                a.op(0x85, 0x88)
            else:
                n = r.randrange(LOW, NINTS - 1)
                a.op(0x85, 0x37, n, 0x16, r.choice([n, n, max(n - 1, 0)]), 0x88)
        elif c < 0.84 + FLOATS:
            l = "L%d" % lab
            lab += 1
            d, br = rnd_float(r, a, l, depth)
            depth += d
            if br is not None:
                pending.append((l, depth))
        elif c < 0.93:
            depth += heap_op(r, a)
        elif c < 0.97:
            l = "L%d" % lab
            lab += 1
            if r.random() < 0.5:
                a.br(r.choice(list(range(0x99, 0x9F)) + [0xC6, 0xC7]), l)
                depth -= 1
            else:
                a.br(r.choice(range(0x9F, 0xA7)), l)
                depth -= 2
            pending.append((l, depth))
        else:
            k = r.random()
            if k < (0.01 if body else 0.1):
                # leave with an unsupported op in the middle sometimes: jsr
                a.op(0xA8, 0, 3)
                break
            elif k < 0.2:
                a.op(0x76)                       # fneg: done by the VM (opStub)
            elif k < 0.3:
                a.op(r.choice([0x0E, 0x0F]), 0x57, 0x57)
            else:
                depth += rnd_call(r, a, limit if not callee or limit <= 60 else 66)
    if callee:
        while depth > callee[0]:
            for p in [p for p in pending if p[1] == depth]:
                a.label(p[0])
                pending.remove(p)
            a.op(0x57)
            depth -= 1
        while depth < callee[0]:
            for p in [p for p in pending if p[1] == depth]:
                a.label(p[0])
                pending.remove(p)
            a.op(0x15, r.randrange(NLOCALS))
            depth += 1
        for p in [p for p in pending if p[1] == depth]:
            a.label(p[0])
            pending.remove(p)
        a.op([0xB1, 0xAC, 0xAD][callee[0]])
        # the others have more operands
        for d in sorted(set(p[1] for p in pending), reverse=True):
            for p in [p for p in pending if p[1] == d]:
                a.label(p[0])
            for _ in range(d - callee[0] if d > callee[0] else 0):
                a.op(0x57)
            for _ in range(callee[0] - d):
                a.op(0x15, r.randrange(NLOCALS))
            a.op([0xB1, 0xAC, 0xAD][callee[0]])
        return a.done(), depth
    if body:
        # all branches end here, with no operands left
        top = max([depth] + [p[1] for p in pending])
        for d in range(depth, top):
            for p in [p for p in pending if p[1] == d]:
                a.label(p[0])
                pending.remove(p)
            a.op(0x15, r.randrange(NLOCALS))
        for d in range(top, -1, -1):
            for p in pending:
                if p[1] == d:
                    a.label(p[0])
            if d:
                a.op(*([0x36, r.randrange(LOW, NINTS)] if r.random() < 0.7 else [0x57]))
        return a.done(), 0
    here = [p for p in pending if p[1] == depth]
    for p in here:
        a.label(p[0])
    if depth >= 2 and r.random() < 0.3:
        a.op(0xAD)  # lreturn
    elif depth >= 1:
        a.op(0xAC)  # ireturn
    else:
        a.op(0xB1)
    for p in pending:
        if p not in here:
            a.label(p[0])
    a.op(0xB1)  # return: the stack may have any depth here
    return a.done(), depth


def rnd_loops(r, this=False):
    """Random programs in loops: one in the other, behind each other, with the
    condition at the start or the end, and ways out of the middle"""
    global SAFE, REFS, LOW
    saved = REFS, LOW
    if this:
        REFS, LOW = {-1: 0, 0: 6, 1: 7}, 1
    SAFE = True
    a = Asm()
    names = []

    def body(length):
        a.code += rnd_program(r, length, calls=r.choice([0, 0, 0.1]), body=True)[0]

    def loop(level, outer):
        name = str(len(names))
        names.append(name)
        v = NLOCALS + level                 # this local counts, no other code changes it
        rounds = r.randrange(1, 6)
        a.op(0x03, 0x36, v)
        kind = r.randrange(4)
        if kind == 1:                       # goto condition; { ... } condition
            a.br(0xA7, "c" + name)
        a.label("t" + name)
        if kind == 0:                       # while(v < rounds) { ... goto }
            a.op(0x15, v, 0x10, rounds)
            a.br(0xA2, "e" + name)
        for _ in range(r.randrange(1, 4)):
            if level < 2 and r.random() < 0.35 and len(names) < 7:
                loop(level + 1, name)
            else:
                body(r.randrange(1, 14))
            if r.random() < 0.2:            # break, continue, continue with the outer loop
                a.op(0x15, r.randrange(NLOCALS))
                a.br(r.choice([0x99, 0x9B, 0x9D]), r.choice(["e" + name, "n" + name, "n" + (outer or name)]))
        a.label("n" + name)
        a.op(0x84, v, 1)
        if kind == 0:
            a.br(0xA7, "t" + name)
        else:
            a.label("c" + name)
            a.op(0x15, v, 0x10, rounds)
            a.br(0xA1, "t" + name)
        a.label("e" + name)

    if r.random() < 0.5:
        body(r.randrange(1, 8))
    for _ in range(r.randrange(1, 3)):
        loop(0, None)
    a.op(0x15, r.randrange(NLOCALS), 0xAC)
    SAFE = False
    REFS, LOW = saved
    return a.done()


def loop_programs():
    progs = []
    # sum = 0; for(i = 0; i < 1000; i++) sum += i * 3 / 2 % 7;
    a = Asm()
    a.op(0x03, 0x3C, 0x03, 0x3D)          # iconst_0 istore_1 iconst_0 istore_2
    a.br(0xA7, "cond")
    a.label("body")
    a.op(0x1B, 0x1C, 0x06, 0x68, 0x05, 0x6C, 0x10, 7, 0x70, 0x60, 0x3C)
    a.op(0x84, 2, 1)
    a.label("cond")
    a.op(0x1C, 0x11, *b16(1000))
    a.br(0xA1, "body")
    a.op(0x1B, 0xAC)
    progs.append(("sumloop", a.done()))
    # nested loops with shifts and xor
    a = Asm()
    a.op(0x03, 0x3C, 0x03, 0x3D)
    a.label("outer")
    a.op(0x03, 0x3E)
    a.label("inner")
    a.op(0x1B, 0x1C, 0x1D, 0x60, 0x05, 0x78, 0x82, 0x3C)
    a.op(0x84, 3, 1, 0x1D, 0x10, 20)
    a.br(0xA1, "inner")
    a.op(0x84, 2, 1, 0x1C, 0x10, 30)
    a.br(0xA1, "outer")
    a.op(0x1B, 0xAC)
    progs.append(("nested", a.done()))
    # count down with ifne, exit through an unsupported op in the loop every 10th round
    a = Asm()
    a.op(0x10, 50, 0x3C)
    a.label("top")
    a.op(0x84, 1, 0xFF, 0x1B, 0x10, 10, 0x70)
    a.br(0x9A, "skip")
    a.op(0xA8, 0, 3)            # jsr -> exit
    a.label("skip")
    a.op(0x1B)
    a.br(0x9A, "top")
    a.op(0xB1)
    progs.append(("exit-in-loop", a.done()))
    # tableswitch / lookupswitch: sum over i = -5..44 of a value chosen by a switch
    for kind in (0xAA, 0xAB):
        a = Asm()
        a.op(0x03, 0x3C, 0x10, 0xFB, 0x3D)   # sum = 0; i = -5
        a.label("top")
        a.op(0x1C, 0x10, 9, 0x70)             # i % 9
        sw = len(a.code)
        a.op(kind)
        while len(a.code) % 4:
            a.op(0)
        cases = [(-3, "c0"), (0, "c1"), (1, "c2"), (2, "c3"), (5, "c1"), (7, "c4")]
        tab = []
        if kind == 0xAA:
            tab.append(("def", None))
            a.op(*[0] * 4)
            lo, hi = -3, 7
            a.op(*list(s32(lo).to_bytes(4, "big", signed=True)), *list(s32(hi).to_bytes(4, "big", signed=True)))
            m = dict(cases)
            for k in range(lo, hi + 1):
                tab.append((len(a.code), m.get(k, "def")))
                a.op(0, 0, 0, 0)
            tab[0] = (sw + 1 + (3 - (sw & 3)), "def")
        else:
            tab.append((len(a.code), "def"))
            a.op(0, 0, 0, 0)
            a.op(*list(len(cases).to_bytes(4, "big")))
            for k, l in cases:
                a.op(*list(k.to_bytes(4, "big", signed=True)))
                tab.append((len(a.code), l))
                a.op(0, 0, 0, 0)
        for i, l in enumerate(["c0", "c1", "c2", "c3", "c4", "def"]):
            a.label(l)
            a.op(0x1B, 0x11, *b16(3 ** i), 0x60, 0x3C)   # sum += 3^i
            a.br(0xA7, "next")
        a.label("next")
        a.op(0x84, 2, 1, 0x1C, 0x10, 45)
        a.br(0xA1, "top")
        a.op(0x1B, 0xAC)
        code = a.done()
        for pos, l in tab:
            code[pos:pos + 4] = list((a.labels[l] - sw).to_bytes(4, "big", signed=True))
        progs.append(("tableswitch" if kind == 0xAA else "lookupswitch", code))
    # loops made by a switch: while(true) switch(i++) { case 0..2: continue; case 3: return i; default: continue; }
    for kind in (0xAA, 0xAB):
        a = Asm()
        a.op(0x02, 0x3C)                      # i = -1
        a.label("top")
        a.op(0x84, 1, 1, 0x1B)
        sw = len(a.code)
        a.op(kind)
        while len(a.code) % 4:
            a.op(0)
        dest = {"top": 2, "end": 0}
        if kind == 0xAA:
            head, tab = [0, 3], ["top", "top", "top", "end"]
            size = 12 + 16
        else:
            head, tab = [1], ["end"]
            size = 8 + 8
        dest["end"] = len(a.code) + size
        a.op(*list((2 - sw).to_bytes(4, "big", signed=True)))
        for v in head:
            a.op(*list(v.to_bytes(4, "big")))
        for l in tab:
            if kind == 0xAB:
                a.op(0, 0, 0, 3)
            a.op(*list((dest[l] - sw).to_bytes(4, "big", signed=True)))
        a.op(0x1B, 0xAC)
        progs.append(("switchloop%x" % kind, a.done()))
    # division by zero exits before the idiv
    progs.append(("div0", [0x10, 5, 0x03, 0x6C, 0xAC]))
    progs.append(("rem0", [0x10, 5, 0x03, 0x70, 0xAC]))
    progs.append(("minover", [0x12 - 0x12 + 0x11, 0x80, 0x00, 0x10, 16, 0x78, 0x02, 0x6C,
                              0x11, 0x80, 0x00, 0x10, 16, 0x78, 0x02, 0x70, 0xAC]))
    return progs


def nan_matters(code, L0, S0, H0):
    """The program stores a NaN or takes one apart, so its bits show"""
    seen = []
    for nan[0] in NANS[1:] + NANS[:1]:
        seen.append(reference(code, L0, S0, H0))
    return seen[0] != seen[2] or seen[1] != seen[2]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--random", type=int, default=300)
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--poll", action="store_true", help="loops look at a flag, as on MorphOS and AmigaOS 4")
    args = ap.parse_args()
    global poll
    poll = args.poll
    lib = build_lib()
    r = random.Random(args.seed)
    fails = 0
    total = stopped = inlined = left = nans = entered = 0
    regions = {}
    for cpu, stub in (("68000", 0), ("68020", 0), ("68040", 0), ("68040", 1)):
        run = Runner(lib, cpu, stub)
        cases = [(name, c, None) for name, c in loop_programs()]
        for i in range(args.random):
            if i % 2:
                c, _ = rnd_program(r, r.randrange(3, 60))
            else:
                make_callees(r)
                c, _ = rnd_program(r, r.randrange(3, 30), calls=0.3)
            cases.append(("random%d" % i, c, (dict(CALLS), dict(CALLEES))))
            if i % 2:
                make_callees(r)
            this = r.random() < 0.3
            cases.append(("loops%d%s" % (i, "this" if this else ""), rnd_loops(r, this), (dict(CALLS), dict(CALLEES))))
        for name, code, calls in cases:
            if calls:
                CALLS.clear()
                CALLS.update(calls[0])
                CALLEES.clear()
                CALLEES.update(calls[1])
            L0 = [rnd_val(r) & M32 for _ in range(FRAMELOCALS)]
            H0 = heap_init(r)
            if name.startswith(("random", "loops")):
                for k in range(3):
                    L0[NINTS + k] = 0 if r.random() < 0.07 else HANDLES[50 + k]
            this = name.endswith("this")
            if this:
                L0[0] = HANDLES[50]
            S0 = [rnd_val(r) & M32 for _ in range(r.randrange(0, 3))]
            rounded[0] = False
            before = run.gaveup
            try:
                want = reference(code, L0, S0, H0)
                if rounded[0] and cpu == "68040":
                    left += 1
                    continue
                total += 1
                pc, L, S, H, st, entry = run.run(code, L0, S0, H0, verbose=args.v and name in ("sumloop",), instance=this)
                k = min(st.regions, 1)
                regions[k] = regions.get(k, 0) + 1
                if pc == "return":
                    n = {0xAD: 2, 0xAF: 2, 0xB1: 0}.get(code[want[0]], 1)
                    if code[want[0]] in range(0xAC, 0xB2):
                        want = (pc, None, want[2][len(want[2]) - n:], want[3])
                got = (pc, L, S, H)
                if got == want and calls and any(code[k] in range(0xB6, 0xBA) for k in range(len(code))):
                    bails = run.gaveup
                    run.run(code, L0, S0, H0, inline=False, instance=this)
                    inlined += run.gaveup - bails != bails - before
                    run.gaveup = bails
                if run.loops and got == want:
                    # loops opened (Ctrl-C): no branch backwards stays in native
                    # code, and the interpreter can go on where it stops
                    pc, L, S, H, st, entry = run.run(code, L0, S0, H0, stop=True, instance=this)
                    stopped += 1
                    if pc == "return" or run.cycles > 200 * len(code) + 10000:
                        assert name.startswith(("random", "loops")), "loop not left"
                        got = (pc, L, S, H)
                    else:
                        got = reference(code, L, S, H, pc=pc)
                        if code[got[0]] in range(0xAC, 0xB2) and want[0] == "return":
                            got = ("return", None, got[2][len(got[2]) - len(want[2]):] if want[2] else [], got[3])
                if got == want and name.startswith("loops"):
                    # the interpreter comes in somewhere in the middle
                    st1, ways = (0, L0, S0, H0), []
                    for _ in range(300):
                        st1 = reference(code, *st1[1:], pc=st1[0], single=True)
                        if ways and st1[0] == ways[-1][0]:
                            break
                        if entry[st1[0]] != 0xFFFF and st1[0]:
                            ways.append(st1)
                    if ways:
                        w = r.choice(ways)
                        pc, L, S, H, st, entry = run.run(code, w[1], w[2], w[3], start=w[0], instance=this)
                        entered += 1
                        got = (pc, L, S, H)
                        if got != want:
                            print("entered at", w[0])
                if got != want and cpu == "68040" and nan_matters(code, L0, S0, H0):
                    nans += 1
                    continue
                if got != want:
                    fails += 1
                    print("FAIL %s %s: code %s" % (cpu, name, " ".join("%02x" % b for b in code)))
                    print("   want pc=%s L=%s S=%s" % (want[0], [hex(x) for x in want[1] or []], [hex(x) for x in want[2]]))
                    print("   got  pc=%s L=%s S=%s" % (pc, [hex(x) for x in L or []], [hex(x) for x in S]))
                    if fails < 3:
                        run.run(code, L0, S0, H0, verbose=True, instance=this)
                    if want[3] != H:
                        diff = [hex(HEAP + i) for i in range(HEAPSIZE) if want[3][i] != H[i]]
                        print("   heap differs at", diff[:8])
            except Exception as ex:
                fails += 1
                print("ERROR %s %s: %s; code %s" % (cpu, name, ex, " ".join("%02x" % b for b in code)))
    print("jit-test: %d cases, %d failed, %d with loops, %d with inlined calls, "
          "%d left out (rounding), %d with other bits in a NaN" % (total, fails, stopped, inlined, left, nans))
    print("          %d with local variables in registers, %d where that did not work, %d entered in the middle" %
          (regions.get(1, 0), regions.get(-1, 0), entered))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())

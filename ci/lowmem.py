#!/usr/bin/env python3
"""vamos that watches address 0: python3 ci/lowmem.py <arguments of vamos>

A program must not touch the memory at address 0, except for the pointer to
ExecBase at address 4. Classic systems and MorphOS let it pass, but AmigaOS
4.1 stops the program (Grim Reaper, DSI). This runs vamos with a trace of
all memory accesses. The first access from each place is reported with the
offset in the program and its callers (see out/java.syms of ci/build.sh),
and the exit code is 99. Free memory is filled with a pattern, so that
memory that was not initialized shows up, too.

LOWMEM_LOG: a file for the reports as well
"""
import os
import sys

from amitools.vamos.loader.segload import SegmentLoader
from amitools.vamos.machine.machine import Machine
from amitools.tools.vamos import main

LOW = 0x400  # vamos has its own things from here on
found = set()
segments = []  # (name, start, end)
machine_init = Machine.__init__
load_seglist = SegmentLoader.load_seglist


def load(self, fobj, name=None, *args, **kwargs):
    seglist = load_seglist(self, fobj, name, *args, **kwargs)
    if seglist:
        for number, segment in enumerate(self.infos[seglist].seglist):
            start = segment.get_addr() + 4  # (behind the link to the next one)
            segments.append(("%s:%d" % (name, number), start, start - 4 + segment.get_size()))
    return seglist


def place(addr):
    """Hunk and offset, as in the symbol list"""
    for name, start, end in reversed(segments):
        if start <= addr < end:
            return "%s+%x" % (name, addr - start)
    return "%x" % addr


def report(text):
    sys.stderr.write(text)
    if os.environ.get("LOWMEM_LOG"):
        with open(os.environ["LOWMEM_LOG"], "a") as log:
            log.write(" ".join(sys.argv[1:]) + "\n" + text)


def init(self, *args, **kwargs):
    machine_init(self, *args, **kwargs)
    cpu, mem = self.cpu, self.mem
    size = self.ram_total - self.ram_begin
    mem.w_block(self.ram_begin, b"\x7b" * size)

    def callers():
        """Return addresses on the stack: those behind a jsr or bsr"""
        sp, result = cpu.r_sp(), []
        for i in range(0, 400, 2):
            addr = mem.r32(sp + i)
            if addr & 1 or not self.ram_begin < addr < self.ram_total:
                continue
            if mem.r16(addr - 6) == 0x4EB9 or mem.r16(addr - 4) in (0x4EBA, 0x4EAE, 0x6100) or mem.r16(addr - 2) & 0xFFF8 == 0x4E90:
                result.append(addr)
        return result[:12]

    def access(mode, width, addr, value):
        if addr < LOW and addr != 4:
            pc = cpu.r_pc()
            if pc >= self.ram_begin and (pc, addr) not in found:
                found.add((pc, addr))
                code = " ".join("%04x" % mem.r16(pc - 16 + 2 * i) for i in range(12))
                report("LOWMEM: %s of address 0x%x at %s, code %s, called from %s\n"
                       % ("write" if mode == "W" else "read", addr, place(pc), code, " ".join(place(a) for a in callers())))
        return 0

    self.set_cpu_mem_trace_hook(access)


Machine.__init__ = init
SegmentLoader.load_seglist = load
sys.argv[0] = "vamos"
result = main()
if found:
    report("LOWMEM: %d places touch address 0\n" % len(found))
    result = 99
sys.exit(result)

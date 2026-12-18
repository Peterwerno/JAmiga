#!/usr/bin/env python3
# Sampling profiler for 68k programs under vamos (amitools).
#
# vamos lets the CPU run in short slices (about 1000 cycles). After every
# slice this script notes where the program counter stands and adds the
# cycles of that slice to it. At the end the samples are mapped to the
# loaded binaries and, with a symbol list from nm, to C functions.
#
# Usage:
#   ci/vamos-prof.py <nm -n output of the unstripped VM> <report file> -- <vamos args>
# Example:
#   ci/vamos-prof.py out/java.syms prof.txt -- -m 8192 -s 64 -- src/java Bench 20
#
# Note: vamos implements exec, dos etc. in Python, so time spent inside
# Amiga OS libraries is not visible here (only the 68k code of the program
# and of disk libraries loaded from 68k binaries).
import sys
import bisect
import collections

from amitools.vamos.machine import machine as vmachine
from amitools.vamos.loader import segload

samples = collections.Counter()
seglists = []  # (name, [(addr, size), ...])

orig_execute = vmachine.Machine.execute


def execute(self, max_cycles=1000):
    er = orig_execute(self, max_cycles)
    samples[self.cpu.r_pc()] += er.cycles
    return er


vmachine.Machine.execute = execute

orig_load = segload.SegmentLoader.int_load_seglist


def int_load_seglist(self, fobj, name=None, ami_file=None):
    info = orig_load(self, fobj, name=name, ami_file=ami_file)
    if info:
        segs = [(s.get_addr(), s.get_size()) for s in info.seglist.get_all_segments()]
        seglists.append((str(ami_file or name), segs))
    return info


segload.SegmentLoader.int_load_seglist = int_load_seglist


def read_syms(path):
    """nm -n output -> sorted list of (offset, name) for code symbols"""
    syms = []
    try:
        with open(path) as f:
            for line in f:
                parts = line.split()
                if len(parts) == 3 and parts[1] in "Tt":
                    syms.append((int(parts[0], 16), parts[2]))
    except OSError:
        pass
    syms.sort()
    return syms


def read_dis(path):
    """objdump -d output -> {offset: instruction text}"""
    res = {}
    try:
        with open(path) as f:
            for line in f:
                parts = line.split(":", 1)
                if len(parts) == 2:
                    try:
                        off = int(parts[0].strip(), 16)
                    except ValueError:
                        continue
                    res[off] = " ".join(parts[1].split("\t")[1:]).strip()[:60] if "\t" in parts[1] else parts[1].strip()[:60]
    except OSError:
        pass
    return res


def report(syms_path, out_path):
    syms = read_syms(syms_path)
    sym_addrs = [a for a, _ in syms]
    total = sum(samples.values()) or 1
    by_func = collections.Counter()
    by_pc = collections.Counter()  # (function, offset) -> cycles, VM only
    by_bin = collections.Counter()
    for pc, cyc in samples.items():
        where = None
        for name, segs in seglists:
            for i, (addr, size) in enumerate(segs):
                if addr <= pc < addr + size:
                    off = pc - addr
                    bname = name.split(":")[-1].split("/")[-1]
                    by_bin[bname] += cyc
                    # symbols only for the VM itself (first code hunk)
                    if i == 0 and syms and bname == "java":
                        k = bisect.bisect_right(sym_addrs, off) - 1
                        where = "java:" + (syms[k][1] if k >= 0 else "?")
                        by_pc[(where, off)] += cyc
                    else:
                        where = "%s:hunk%d" % (bname, i)
                    break
            if where:
                break
        if not where:
            where = "(other: OS traps / stubs)"
            by_bin["(other)"] += cyc
        by_func[where] += cyc
    with open(out_path, "w") as f:
        f.write("total cycles sampled: %d\n\n" % total)
        f.write("by binary:\n")
        for name, cyc in by_bin.most_common():
            f.write("%6.2f%%  %12d  %s\n" % (100.0 * cyc / total, cyc, name))
        f.write("\nby function (top 60):\n")
        for name, cyc in by_func.most_common(60):
            f.write("%6.2f%%  %12d  %s\n" % (100.0 * cyc / total, cyc, name))
        # Hottest instructions of the top VM functions, with the disassembly
        # (objdump -d next to the symbol file, e.g. out/java.dis)
        dis = read_dis(syms_path.rsplit(".", 1)[0] + ".dis")
        top = [n for n, _ in by_func.most_common(60) if n.startswith("java:")][:3]
        for fn in top:
            f.write("\nhot spots in %s (sample = instruction after the slice end):\n" % fn)
            pcs = [(off, cyc) for (w, off), cyc in by_pc.items() if w == fn]
            pcs.sort(key=lambda x: -x[1])
            for off, cyc in pcs[:30]:
                f.write("%6.2f%%  %06x  %s\n" % (100.0 * cyc / total, off, dis.get(off, "")))


def main():
    if len(sys.argv) < 4 or sys.argv[3] != "--":
        print(__doc__ or "usage: vamos-prof.py <syms> <report> -- <vamos args>")
        return 2
    syms_path, out_path = sys.argv[1], sys.argv[2]
    vamos_args = sys.argv[4:]
    from amitools.tools import vamos

    sys.argv = ["vamos"] + vamos_args
    try:
        rc = vamos.main()
    finally:
        report(syms_path, out_path)
    return rc


if __name__ == "__main__":
    sys.exit(main())

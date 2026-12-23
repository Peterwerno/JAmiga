#!/usr/bin/env python3
"""Adds up the output of a run with JAMIGAPROF=samples or JAMIGAPROF=tree.

Usage: ci/samples.py <program output> <out/java.syms> [lines per table]
Prints the shares of the tasks, of the VM's C functions (other code: the
library or ROM module), and of the Java methods.
"""
import bisect
import collections
import sys

lines = open(sys.argv[1], encoding="latin-1").read().split("\n")
top = int(sys.argv[3]) if len(sys.argv) > 3 else 25
syms = []
for line in open(sys.argv[2]):
    f = line.split()
    if len(f) == 3 and f[1] in "tT":
        syms.append((int(f[0], 16), f[2].lstrip("_")))
syms.sort()
end = max(a for a, _ in syms) + 4096
tasks, methods, rom, samples, chains = {}, {}, [], [], []
base = 0
for line in lines:
    f = line.split(" ", 2)
    if f[0] == "base":
        base = int(f[1], 16) - dict((n, a) for a, n in syms)[f[2]]
    elif f[0] == "task":
        tasks[f[1]] = f[2]
    elif f[0] == "rom":
        rom.append((int(f[1], 16), f[2]))
    elif f[0] == "s" and len(line.split()) == 6:
        samples.append((f[1], *f[2].split()))
    elif f[0] == "c":
        chains.append(line.split()[1:])
    elif f[0] == "method":
        methods[f[1]] = f[2]
rom.sort()


def where(pc):
    a = pc - base
    if syms[0][0] <= a < end:
        return syms[bisect.bisect(syms, (a, "~")) - 1][1]
    i = bisect.bisect(rom, (pc, "~")) - 1
    if i >= 0 and pc - rom[i][0] < 0x40000:
        return "[" + rom[i][1] + "]"
    return "[JIT code or library]"


def table(title, counter):
    print("\n" + title)
    for name, n in counter.most_common(top):
        print("%6.1f %%  %s" % (100.0 * n / len(samples), name))


def java(m, caller):
    name = methods.get(m, "-")
    return name + "  <-  " + methods.get(caller, "-").split("(")[0].split("/")[-1]


def place(pc, origin):
    w = where(int(pc, 16))
    return w if origin == "0" else w + "  <-  " + where(int(origin, 16))


print(len(samples), "samples")
table("Tasks", collections.Counter(tasks.get(s[0], s[0]) for s in samples))
threads = [s for s in samples if s[0] in tasks]
table("C functions; ROM modules and libraries with the function that called them (Java threads)",
      collections.Counter(place(s[1], s[2]) for s in threads))
table("Java methods (the method running, or calling C code) and their callers",
      collections.Counter(java(s[3], s[4]) for s in threads))

if chains:
    # Whole call chains: how much time was spent in and below each method,
    # and a tree of the ones that took at least 1.5 %
    below, tree = collections.Counter(), collections.Counter()
    for s, c in zip(samples, chains):
        if s[0] not in tasks or s[3] == "0":
            continue
        path = [methods.get(m, "-").replace("java/awt/", "").replace("javax/swing/", "")
                for m in [s[3], s[4]] + c if m != "0"][::-1]
        below.update(set(path))
        for i in range(len(path)):
            tree[tuple(path[:i + 1])] += 1
    table("Java methods with everything they call", below)
    print("\nTree")

    def show(path, indent):
        kids = [p for p in tree if len(p) == len(path) + 1 and p[:-1] == path]
        for p in sorted(kids, key=lambda p: -tree[p]):
            if tree[p] * 1000 >= 15 * len(samples):
                print("%s%5.1f %s" % (" " * indent, 100.0 * tree[p] / len(samples), p[-1]))
                show(p, indent + 1)

    show((), 0)

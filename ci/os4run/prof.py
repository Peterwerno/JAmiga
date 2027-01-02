#!/usr/bin/env python3
"""Where the time goes in the C functions of a program in os4run.
OS4RUN_PROF=x.prof ... os4run java ...; powerpc nm: ppc-amigaos-nm java > syms
Usage: prof.py x.prof SYMS [FROM TO]   (only these seconds of a run with 100 samples each)
Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL)."""
import bisect, collections, struct, sys

data = open(sys.argv[1], 'rb').read()
syms = sorted((int(f[0], 16), f[2]) for f in (l.split() for l in open(sys.argv[2])) if len(f) == 3 and f[1] in 'tT')
keys = [a for a, _ in syms]
last = keys[-1] + 4096


def name(a):
    if a >= 0x40000000 and a < 0x41000000: return '(os4run)'
    if a < keys[0] or a > last: return '(Java, JIT)'
    return syms[bisect.bisect_right(keys, a) - 1][1]


rows = [struct.unpack('>16I', data[i:i + 64]) for i in range(0, len(data) // 64 * 64, 64)]
if len(sys.argv) > 4: rows = rows[int(float(sys.argv[3]) * 100):int(float(sys.argv[4]) * 100)]
own, whole = collections.Counter(), collections.Counter()
for r in rows:
    chain = [name(r[0])] + [name(a) for a in r[1:] if a]
    top = chain[0]
    if top == '(os4run)': top = 'os4run for ' + next((c for c in chain if c != '(os4run)'), '?')
    own[top] += 1
    for c in set(chain): whole[c] += 1
print(len(rows), 'samples')
for title, table, count in ('own', own, 45), ('with what it calls', whole, 60):
    print('--', title)
    for n, c in table.most_common(count): print('%5.1f%%  %s' % (100 * c / max(1, len(rows)), n))

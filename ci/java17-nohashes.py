#!/usr/bin/env python3
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Takes the attribute ModuleHashes out of a module-info.class. That of
# java.base has it, and jlink would refuse a java.desktop with other classes.
#   ci/java17-nohashes.py module-info.class
import struct, sys

data = open(sys.argv[1], 'rb').read()
SIZES = {3: 4, 4: 4, 5: 8, 6: 8, 7: 2, 8: 2, 9: 4, 10: 4, 11: 4, 12: 4, 15: 3, 16: 2, 17: 4, 18: 4, 19: 2, 20: 2}
count, = struct.unpack_from('>H', data, 8)
at, index, names = 10, 1, {}
while index < count:
    tag = data[at]
    if tag == 1:
        length, = struct.unpack_from('>H', data, at + 1)
        names[index] = data[at + 3:at + 3 + length]
        at += 3 + length
    else:
        at += 1 + SIZES[tag]
    index += 2 if tag in (5, 6) else 1
# flags, this, super, then no interfaces, fields and methods
at += 6
assert data[at:at + 6] == bytes(6)
at += 6
attributes, = struct.unpack_from('>H', data, at)
start, kept = at, []
at += 2
for i in range(attributes):
    name, length = struct.unpack_from('>HI', data, at)
    if names[name] != b'ModuleHashes':
        kept.append(data[at:at + 6 + length])
    at += 6 + length
assert at == len(data)
open(sys.argv[1], 'wb').write(data[:start] + struct.pack('>H', len(kept)) + b''.join(kept))

#!/usr/bin/env python3
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Changes which classes a module-info.class names as the providers of a service
# (ServiceLoader). A word with - takes a class out, + puts one at the end, and
# ^ at the start.
#   ci/java17-provides.py module-info.class javax.sound.sampled.spi.MixerProvider -a.b.C +d.e.F ...
import struct, sys

data = open(sys.argv[1], 'rb').read()
SIZES = {3: 4, 4: 4, 5: 8, 6: 8, 7: 2, 8: 2, 9: 4, 10: 4, 11: 4, 12: 4, 15: 3, 16: 2, 17: 4, 18: 4, 19: 2, 20: 2}
count, = struct.unpack_from('>H', data, 8)
at, index, names = 10, 1, {}
classes, packages = {}, {}  # number of the entry -> number of its name
while index < count:
    tag = data[at]
    if tag == 1:
        length, = struct.unpack_from('>H', data, at + 1)
        names[index] = data[at + 3:at + 3 + length].decode()
        at += 3 + length
    else:
        if tag in (7, 20):
            (classes if tag == 7 else packages)[index], = struct.unpack_from('>H', data, at + 1)
        at += 1 + SIZES[tag]
    index += 2 if tag in (5, 6) else 1
pool_end = at
added = b''

def number(name, entries=classes):
    """Of the class (or package) with this name, which gets an entry if it has none"""
    global added, count
    name = name.replace('.', '/')
    for i, n in entries.items():
        if names[n] == name:
            return i
    names[count] = name
    entries[count + 1] = count
    added += struct.pack('>BH', 1, len(name)) + name.encode() + struct.pack('>BH', 7 if entries is classes else 20, count)
    count += 2
    return count - 1

changes, service, used = {}, None, []
for word in sys.argv[2:]:
    if word[0] in '-+^':
        changes[service].append((word[0], number(word[1:])))
        if word[0] != '-':
            used.append(number(word[1:].rpartition('.')[0], packages))
    else:
        service = number(word)
        changes[service] = []

def provides(at):
    """The new table behind at, and where the old one ends"""
    n, = struct.unpack_from('>H', data, at)
    at += 2
    out = struct.pack('>H', n)
    for i in range(n):
        service, k = struct.unpack_from('>HH', data, at)
        with_ = list(struct.unpack_from('>%dH' % k, data, at + 4))
        at += 4 + 2 * k
        for what, c in changes.pop(service, []):
            if what == '-':
                with_.remove(c)
            else:
                with_.insert(0 if what == '^' else len(with_), c)
        out += struct.pack('>HH%dH' % len(with_), service, len(with_), *with_)
    assert not changes, 'not a service of this module'
    return out, at

# flags, this, super, then no interfaces, fields and methods
start = at
at += 12
attributes, = struct.unpack_from('>H', data, at)
at += 2
out = data[start:at]
for i in range(attributes):
    name, length = struct.unpack_from('>HI', data, at)
    body = data[at + 6:at + 6 + length]
    if names[name] == 'Module':
        p = at + 6 + 6
        n, = struct.unpack_from('>H', data, p)  # requires
        p += 2 + 6 * n
        for kind in range(2):  # exports, opens
            n, = struct.unpack_from('>H', data, p)
            p += 2
            for j in range(n):
                p += 6 + 2 * struct.unpack_from('>H', data, p + 4)[0]
        n, = struct.unpack_from('>H', data, p)  # uses
        p += 2 + 2 * n
        table, end = provides(p)
        assert end == at + 6 + length
        body = data[at + 6:p] + table
    elif names[name] == 'ModulePackages':
        known = list(struct.unpack_from('>%dH' % (length // 2), data, at + 6))[1:]
        known += [n for n in dict.fromkeys(used) if n not in known]
        body = struct.pack('>H%dH' % len(known), len(known), *known)
    out += struct.pack('>HI', name, len(body)) + body
    at += 6 + length
assert at == len(data)
open(sys.argv[1], 'wb').write(data[:8] + struct.pack('>H', count) + data[10:pool_end] + added + out)

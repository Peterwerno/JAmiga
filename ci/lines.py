"""Writes lines.dat, the line numbers of JAmiga's own class library.

The classes in classes.zip, swing.zip and extra.zip have no line numbers: with
them the files would be 1.2 MB larger, and programs would start slower.
ci/classpath.sh compiles the library a second time with line numbers; this
script takes them from there. The VM reads the file only when it needs a
stack trace. The format is described in src/lines.c.

Usage: ci/lines.py <lines.dat> <classes with lines>:<classes of the VM> ...
"""
import os
import struct
import sys


def read_class(data):
    """Name, source file and methods [(name, type, code length, [(pc, line)])]"""
    pos = 8

    def get(fmt):
        nonlocal pos
        values = struct.unpack_from(">" + fmt, data, pos)
        pos += struct.calcsize(">" + fmt)
        return values if len(values) > 1 else values[0]

    # (pos += get() would use the old pos)
    def skip(length):
        nonlocal pos
        pos += length

    count = get("H")
    pool = [None] * count
    i = 1
    while i < count:
        tag = get("B")
        if tag == 1:
            length = get("H")
            pool[i] = data[pos:pos + length]
            pos += length
        elif tag in (5, 6):
            pos += 8
            i += 1
        elif tag in (7, 8):
            pool[i] = get("H")
        else:
            pos += 4
        i += 1
    this = get("HHH")[1]
    skip(2 * get("H"))
    methods = []
    for kind in ("field", "method"):
        for _ in range(get("H")):
            _, name, desc, attributes = get("HHHH")
            length, lines = 0, []
            for _ in range(attributes):
                attr, size = get("HI")
                end = pos + size
                if pool[attr] == b"Code":
                    skip(4)
                    length = get("I")
                    skip(length)
                    skip(8 * get("H"))
                    for _ in range(get("H")):
                        attr, size = get("HI")
                        if pool[attr] == b"LineNumberTable":
                            table = pos + 2
                            lines += [struct.unpack_from(">HH", data, table + 4 * k) for k in range((size - 2) // 4)]
                        pos += size
                pos = end
            if kind == "method":
                methods.append((pool[name], pool[desc], length, lines))
    source = None
    for _ in range(get("H")):
        attr, size = get("HI")
        if pool[attr] == b"SourceFile":
            source = pool[struct.unpack_from(">H", data, pos)[0]]
        pos += size
    methods.sort()
    return pool[pool[this]], source, methods


def encode(lines):
    """The short form, the same as EncodeLines() in src/lines.c"""
    if not lines:
        return b"\0\0"
    pc, line = 0, lines[0][1]
    assert lines[0][0] == 0 and line > 0
    out = bytearray(struct.pack(">H", line))
    for new_pc, new_line in lines[1:]:
        code = (new_pc - pc) << 3 | (new_line - line + 1) & 7
        if 0 <= new_pc - pc < 32 and -1 <= new_line - line <= 6 and code not in (0, 0xff):
            out.append(code)
        else:
            out += struct.pack(">BHH", 0xff, new_pc, new_line)
        pc, line = new_pc, new_line
    out.append(0)
    return bytes(out)


def name_hash(name):
    h = 0
    for c in name:
        h = (h * 31 + c) & 0xffffffff
    return h


def main(dest, *pairs):
    groups = [[] for _ in range(256)]
    hashes = {}
    for pair in pairs:
        with_lines, plain = pair.split(":")
        for folder, _, files in os.walk(plain):
            for f in files:
                if not f.endswith(".class"):
                    continue
                path = os.path.join(folder, f)
                name, _, vm_methods = read_class(open(path, "rb").read())
                other, source, methods = read_class(open(os.path.join(with_lines, os.path.relpath(path, plain)), "rb").read())
                # Both must be the same code
                assert name == other and [m[:3] for m in vm_methods] == [m[:3] for m in methods], name
                h = name_hash(name)
                assert h not in hashes, (name, hashes[h])
                hashes[h] = name
                if source == name.split(b"/")[-1].split(b"$")[0] + b".java":
                    source = b""
                body = bytes([len(source)]) + source + struct.pack(">H", sum(m[2] for m in methods) & 0xffff)
                body += b"".join(encode(m[3]) for m in methods)
                groups[h & 255].append(struct.pack(">IH", h, len(body)) + body)
    data = [b"".join(sorted(g)) for g in groups]
    offsets = [8 + 4 * 257]
    for d in data:
        assert len(d) <= 65536
        offsets.append(offsets[-1] + len(d))
    with open(dest, "wb") as f:
        f.write(b"JLIN" + struct.pack(">I", 1) + struct.pack(">257I", *offsets) + b"".join(data))
    print("lines.dat: %d classes, %d KB" % (len(hashes), offsets[-1] // 1024))


if __name__ == "__main__":
    main(*sys.argv[1:])

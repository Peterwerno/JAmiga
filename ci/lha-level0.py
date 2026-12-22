#!/usr/bin/env python3
"""Rewrites an LHA archive with level 2 headers (as jlha writes them) to
level 0, the oldest header format, which every LhA for the Amiga reads.
Directory entries are left out: LhA creates drawers from the file names.
Usage: lha-level0.py <in.lha> <out.lha> [<name of a script> ...]
The files named get the script protection bit (0x40)."""
import struct
import sys
import time


def dos_time(t):
    d = time.gmtime(t)
    return ((d.tm_year - 1980) << 25 | d.tm_mon << 21 | d.tm_mday << 16 |
            d.tm_hour << 11 | d.tm_min << 5 | d.tm_sec // 2)


def main(src, dest, scripts):
    data = open(src, "rb").read()
    out = bytearray()
    pos = 0
    while pos < len(data) and any(data[pos:pos + 2]):
        size, method, packed, orig, stamp, _, level, crc = struct.unpack(
            "<H5sIIIBBH", data[pos:pos + 23])
        if level != 2:
            sys.exit("%s: header level %d, expected 2" % (src, level))
        name = directory = b""
        ext = pos + 24                       # 23 = OS id
        while True:
            n = struct.unpack("<H", data[ext:ext + 2])[0]
            if n == 0:
                break
            kind, body = data[ext + 2], data[ext + 3:ext + n]
            if kind == 1:
                name = body
            elif kind == 2:
                directory = body
            ext += n
        body = data[pos + size:pos + size + packed]
        pos += size + packed
        if method == b"-lhd-":
            continue
        path = directory.replace(b"\xff", b"\\") + name
        attr = 0x40 if path.replace(b"\\", b"/").decode("latin-1") in scripts else 0
        head = (method + struct.pack("<IIIBBB", packed, orig, dos_time(stamp),
                                     attr, 0, len(path)) +
                path + struct.pack("<H", crc))
        out += bytes([len(head), sum(head) & 0xFF]) + head + body
    out.append(0)
    with open(dest, "wb") as f:
        f.write(out)


main(sys.argv[1], sys.argv[2], sys.argv[3:])

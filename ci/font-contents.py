#!/usr/bin/env python3
"""Writes the .font files for drawers with bitmap fonts, as FixFonts does.

diskfont.library only finds a font through its .font file, which lists the
sizes in the drawer. The AROS boot ISO has the drawers without these files.

Usage: ci/font-contents.py <Fonts directory>
"""
import struct
import sys
from pathlib import Path

HUNK_HEADER, HUNK_CODE, HUNK_DATA = 0x3F3, 0x3E9, 0x3EA
FCH_ID = 0x0F00                 # FontContents without tags
DFH_ID = 0x0F80
FSF_TAGGED = 0x80
FPF_ROMFONT, FPF_DISKFONT = 0x01, 0x02


def text_attributes(data):
    """Returns height, style and flags from a font file, None if it is no font."""
    if len(data) < 32 or struct.unpack_from('>I', data)[0] != HUNK_HEADER:
        return None
    names, count = struct.unpack_from('>II', data, 4)
    if names:
        return None
    # table size, first and last hunk, the size of each hunk, then the first hunk
    hunk = 20 + 4 * count
    if struct.unpack_from('>I', data, hunk)[0] & 0x3FFFFFFF not in (HUNK_CODE, HUNK_DATA):
        return None
    # moveq #0,d0 / rts, then a struct DiskFontHeader
    header = hunk + 8 + 4
    if struct.unpack_from('>H', data, header + 14)[0] != DFH_ID:
        return None
    # node (14), id, revision, segment, name (32), then the TextFont: message (20)
    font = header + 14 + 2 + 2 + 4 + 32 + 20
    return struct.unpack_from('>HBB', data, font)


def main():
    for drawer in sorted(Path(sys.argv[1]).iterdir()):
        if not drawer.is_dir():
            continue
        entries = []
        for f in drawer.iterdir():
            attributes = text_attributes(f.read_bytes())
            if attributes:
                height, style, flags = attributes
                name = f'{drawer.name}/{f.name}'.encode('latin-1')
                flags = flags & ~FPF_ROMFONT | FPF_DISKFONT
                entries.append((height, struct.pack('>256sHBB', name, height, style & ~FSF_TAGGED, flags)))
        if entries:
            entries.sort()
            (drawer.parent / (drawer.name + '.font')).write_bytes(
                struct.pack('>HH', FCH_ID, len(entries)) + b''.join(e for _, e in entries))
            print(drawer.name, *(h for h, _ in entries))


main()

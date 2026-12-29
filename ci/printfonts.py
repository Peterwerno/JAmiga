#!/usr/bin/env python3
"""Makes the outlines of the letters for printing, classpath/de/jamiga/print/fonts.

The fonts of the Amiga have only as many pixels as a screen needs, too few for
a printer. These come from the Liberation fonts 2.1 (SIL Open Font License,
see OFL.txt there), whose letters are exactly as wide as those of Helvetica,
Times and Courier: so the same text fits in PostScript and PDF files, where
the fonts of the printer are used. The results are in the repository; this
script is only needed to make them again.

Usage: ci/printfonts.py <directory with Liberation*.ttf>       (needs fontTools)

A file: "JPF1", then 16 bit numbers: units of the letter height, ascent,
descent, leading, position and thickness of the line under a text, number of
characters, number of glyphs. The characters in ascending order (glyph 0 is
for all others, glyph i + 1 for character i), the width of each glyph, where
the data of each begins (from the end of this table). A glyph: the number of
outlines, for each the number of points, then for each point
the way from the last one, x * 2 (+ 1: on the curve) and y, as numbers of 7
bits per byte, the sign in the lowest bit. 255: put together from others,
their number, then for each its glyph, x and y (16 bits).
"""
import os
import struct
import sys

from fontTools.ttLib import TTFont

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST = os.path.join(HERE, 'classpath/de/jamiga/print/fonts')
# What Java shows with the character set of Windows, the one of PDF
CHARS = sorted({ord(bytes([b]).decode('cp1252')) for b in range(32, 256)
                if b not in (0x81, 0x8d, 0x8f, 0x90, 0x9d, 127)})


def number(n):
    n = n << 1 if n >= 0 else (-n << 1) | 1
    b = bytearray()
    while n > 127:
        b.append(n & 127 | 128)
        n >>= 7
    b.append(n)
    return bytes(b)


def convert(source, dest):
    font = TTFont(source)
    cmap, glyf, hmtx = font.getBestCmap(), font['glyf'], font['hmtx']
    names = ['.notdef'] + [cmap[c] for c in CHARS]
    first = {}
    data, widths = [], []

    def index(name):
        if name in first:
            return first[name]
        names.append(name)
        first[name] = len(names) - 1
        return first[name]

    for i, n in enumerate(names):
        first.setdefault(n, i)
    i = 0
    while i < len(names):
        g = glyf[names[i]]
        widths.append(hmtx[names[i]][0])
        if g.isComposite():
            b = bytes([255, len(g.components)])
            for c in g.components:
                assert not hasattr(c, 'transform') and not hasattr(c, 'firstPt'), names[i]
                b += struct.pack('>Hhh', index(c.glyphName), c.x, c.y)
        elif g.numberOfContours <= 0:
            b = bytes([0])
        else:
            points, ends, flags = g.getCoordinates(glyf)
            start, sizes, b = 0, [], b''
            x = y = 0
            for e in ends:
                sizes.append(e + 1 - start)
                for k in range(start, e + 1):
                    px, py = points[k]
                    dx, dy = px - x, py - y
                    on = flags[k] & 1
                    # the sign stays the lowest bit of all
                    v = abs(dx) * 2 + on
                    n = v << 1 | (dx < 0)
                    while n > 127:
                        b += bytes([n & 127 | 128])
                        n >>= 7
                    b += bytes([n]) + number(dy)
                    x, y = px, py
                start = e + 1
            assert len(sizes) < 255 and max(sizes) < 256
            b = bytes([len(sizes)] + sizes) + b
        data.append(b)
        i += 1
    hhea, post = font['hhea'], font['post']
    out = b'JPF1' + struct.pack('>8h', font['head'].unitsPerEm, hhea.ascent, -hhea.descent, hhea.lineGap,
                                -post.underlinePosition, post.underlineThickness, len(CHARS), len(names))
    out += struct.pack('>%dH' % len(CHARS), *CHARS)
    out += struct.pack('>%dH' % len(widths), *widths)
    offsets = [0]
    for d in data:
        offsets.append(offsets[-1] + len(d))
    assert offsets[-1] < 65536
    out += struct.pack('>%dH' % len(offsets), *offsets)
    out += b''.join(data)
    with open(dest, 'wb') as f:
        f.write(out)
    return len(out)


total = 0
for family in ('Sans', 'Serif', 'Mono'):
    for k, style in enumerate(('Regular', 'Bold', 'Italic', 'BoldItalic')):
        total += convert(os.path.join(sys.argv[1], 'Liberation%s-%s.ttf' % (family, style)),
                         os.path.join(DEST, '%s%d' % (family.lower(), k)))
print(total, 'bytes')

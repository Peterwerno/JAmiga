#!/usr/bin/env python3
"""Makes the Workbench icons of release/icons from the drawings in draw.py.
Usage: tools/icons/make.py [<overview.png>]     (needs: pip3 install cairosvg pillow)
Run it after a change of a drawing and commit the .info files; the builds
(ci/make-release.sh, ci/make-apps.sh) only copy them. Disk and Start are
for the root of a test CD, Text is for LIESMICH and README.

Each .info has the picture twice: planar with the four colours of the
Workbench (AmigaOS 2.0 to 3.1), and behind it in the format of AmigaOS 3.5
(FORM ICON, up to 256 colours), which AmigaOS 3.5 to 4.1, MorphOS and AROS
show. When selected, an icon glows. The programs are start scripts, so
their default tool is C:IconX; a console window opens only if one prints
something, and stays open so that it can be read."""
import io, os, struct, sys
import cairosvg
from PIL import Image, ImageChops, ImageFilter
import draw

SIZE = 54
COLOURS = 64
WORKBENCH = [(0xaa, 0xaa, 0xaa), (0, 0, 0), (255, 255, 255), (0x66, 0x88, 0xbb)]
GLOW = [(0xff, 0xf8, 0xb0), (0xff, 0xd8, 0x3c), (0xff, 0x9c, 0x1c)]
WBDISK, WBDRAWER, WBPROJECT = 1, 2, 4
# Where the window of a drawer opens: left, top, width, height.
# On a smaller screen the Workbench makes it fit
DRAWERS = {'Disk': (40, 25, 360, 170), 'JAmiga': (70, 45, 420, 180), 'Programs': (15, 20, 620, 340), 'Apps': (15, 20, 620, 340)}


def picture(body):
    """The drawing as RGB and a mask without half transparent points."""
    big = Image.open(io.BytesIO(cairosvg.svg2png(draw.svg(body).encode(), output_width=SIZE * 8, output_height=SIZE * 8)))
    small = big.convert('RGBa').resize((SIZE, SIZE), Image.BOX).convert('RGBA')
    mask = small.getchannel('A').point(lambda a: 255 if a >= 110 else 0)
    return small.convert('RGB'), mask


def glowing(rgb, mask):
    out = Image.new('RGB', rgb.size)
    ring, rings = mask, []
    for i in range(3):
        # wider by one point, round corners: every second time without them
        wide = ring.filter(ImageFilter.MaxFilter(3))
        if i % 2:
            wide = mask
            for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
                wide = ImageChops.lighter(wide, shifted(ring, dx, dy))
        rings.append(wide)
        ring = wide
    for wide, colour in reversed(list(zip(rings, GLOW))):
        out.paste(colour, mask=wide)
    out.paste(rgb.point(lambda v: min(255, int(v * 1.08 + 14))), mask=mask)
    return out, rings[-1]


def points_of(im):
    data, n = im.tobytes(), len(im.getbands())
    return list(data) if n == 1 else [tuple(data[i:i + n]) for i in range(0, len(data), n)]


def shifted(im, dx, dy):
    out = Image.new('L', im.size)
    out.paste(im, (dx, dy))
    return out


def four(rgb, mask):
    """Points with the numbers of the Workbench colours."""
    out = []
    for (r, g, b), m in zip(points_of(rgb), points_of(mask)):
        light = (r * 3 + g * 5 + b * 2) // 10
        colourful = max(r, g, b) - min(r, g, b)
        if not m:
            pen = 0
        elif light < 75:
            pen = 1
        elif colourful > 85 and light < 205:
            pen = 3
        else:
            pen = 2 if light > 188 else 0
        out.append(pen)
    return out


def planar(points):
    data = b''
    for plane in (0, 1):
        for y in range(SIZE):
            row = points[y * SIZE:(y + 1) * SIZE]
            bits = ''.join(str(p >> plane & 1) for p in row).ljust((SIZE + 15) // 16 * 16, '0')
            data += int(bits, 2).to_bytes(len(bits) // 8, 'big')
    return struct.pack('>5hIBBI', 0, 0, SIZE, SIZE, 2, 1, 3, 0, 0) + data


def packed(values, depth):
    """ByteRun1 of values with depth bits, the counts with 8."""
    bits, i, n = [], 0, len(values)
    run = lambda k: next((j for j in range(k + 1, min(n, k + 128)) if values[j] != values[k]), min(n, k + 128)) - k
    put = lambda v, w: bits.append(format(v, '0%db' % w))
    while i < n:
        r = run(i)
        if r > 2:
            put(257 - r, 8)
            put(values[i], depth)
            i += r
        else:
            j = i
            while j < n and j - i < 128 and run(j) <= 2:
                j += 1
            put(j - i - 1, 8)
            for v in values[i:j]:
                put(v, depth)
            i = j
    s = ''.join(bits)
    s = s.ljust((len(s) + 7) // 8 * 8, '0')
    return int(s, 2).to_bytes(len(s) // 8, 'big')


def coloured(rgb, mask):
    """An IMAG chunk; colour 0 is the transparent one."""
    seen = [c for c, m in zip(points_of(rgb), points_of(mask)) if m]
    row = Image.new('RGB', (len(seen), 1))
    row.putdata(seen)
    small = row.quantize(COLOURS - 1, Image.MAXCOVERAGE, kmeans=4, dither=Image.Dither.NONE)
    palette = small.getpalette()[:(max(points_of(small)) + 1) * 3]
    numbers = iter(points_of(small))
    points = [next(numbers) + 1 if m else 0 for m in points_of(mask)]
    palette = [0xaa, 0xaa, 0xaa] + palette
    count = len(palette) // 3
    depth = max(points).bit_length()
    image, colours = packed(points, depth), packed(palette, 8)
    head = struct.pack('>6B2H', 0, count - 1, 3, 1, 1, depth, len(image) - 1, len(colours) - 1)
    return chunk(b'IMAG', head + image + colours), points, palette


def chunk(name, data):
    return name + struct.pack('>I', len(data)) + data + b'\0' * (len(data) & 1)


def string(s):
    s = s.encode('latin-1') + b'\0'
    return struct.pack('>I', len(s)) + s


def info(name, body):
    kind = WBDISK if name == 'Disk' else WBDRAWER if name in DRAWERS else WBPROJECT
    script = kind == WBPROJECT
    rgb, mask = picture(body)
    rgb2, mask2 = glowing(rgb, mask)
    # With four colours only the edge changes
    plain = four(rgb, mask)
    plain2 = [p if m else 2 if m2 else 0 for p, m, m2 in zip(plain, points_of(mask), points_of(mask2))]
    tooltypes = []
    if script and name != 'Text':
        tooltypes = ['WINDOW=CON:20/30/600/160/%s/AUTO/CLOSE/WAIT' % name]
    gadget = struct.pack('>I4h3HIIIiIHI', 0, 0, 0, SIZE, SIZE, 6, 3, 1, 1, 1, 0, 0, 0, 0, 1)
    nowhere = 0x80000000
    data = struct.pack('>HH', 0xE310, 1) + gadget + struct.pack(
        '>BBIIIIIII', kind, 0, 1 if kind != WBDRAWER else 0, 1 if tooltypes else 0, nowhere, nowhere, 0 if script else 1, 0, 32768 if script else 0)
    if not script:
        # NewWindow and the scroll position
        data += struct.pack('>4hBBII5I4hH', *DRAWERS[name], 255, 255, 0, 0x0240027F, 0, 0, 0, 0, 0, 90, 40, -1, -1, 1) + struct.pack('>ii', 0, 0)
    data += planar(plain) + planar(plain2)
    if script:
        data += string('SYS:Utilities/MultiView' if name == 'Text' else 'C:IconX')
    elif kind == WBDISK:
        data += string('SYS:System/DiskCopy')
    if tooltypes:
        data += struct.pack('>I', 4 * (len(tooltypes) + 1)) + b''.join(map(string, tooltypes))
    if not script:
        # Show icons only, as icons
        data += struct.pack('>IH', 1, 1)
    one, two = coloured(rgb, mask), coloured(rgb2, mask2)
    face = chunk(b'FACE', struct.pack('>4BH', SIZE - 1, SIZE - 1, 0, 0x11, max(len(one[2]), len(two[2])) - 1))
    return data + chunk(b'FORM', b'ICON' + face + one[0] + two[0]), (one, two, plain, plain2)


def overview(views, path):
    step, wide = 64, 8
    out = Image.new('RGB', (step * 4 * wide // 2, step * ((len(views) + wide // 2 - 1) // (wide // 2)) * 1), WORKBENCH[0])
    for i, (one, two, plain, plain2) in enumerate(views):
        x, y = i % (wide // 2) * step * 4, i // (wide // 2) * step
        for k, (points, colours) in enumerate(((one[1], one[2]), (two[1], two[2]), (plain, sum(WORKBENCH, ())), (plain2, sum(WORKBENCH, ())))):
            im = Image.new('P', (SIZE, SIZE))
            im.putpalette(list(colours))
            im.putdata(points)
            out.paste(im.convert('RGB'), (x + k * step + 5, y + 5))
    out.resize((out.width * 2, out.height * 2), Image.NEAREST).save(path)


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'release', 'icons')
    os.makedirs(root, exist_ok=True)
    views = []
    for name, body in draw.icons().items():
        data, view = info(name, body)
        with open(os.path.join(root, name + '.info'), 'wb') as f:
            f.write(data)
        views.append(view)
    if len(sys.argv) > 1:
        overview(views, sys.argv[1])
    print('%d icons in %s' % (len(views), os.path.normpath(root)))


if __name__ == '__main__':
    main()

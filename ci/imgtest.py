#!/usr/bin/env python3
"""Tests the picture decoders of jamint.library (see ci/imgtest.c) against
Pillow: makes pictures of all kinds, compares the pixels, then decodes
damaged copies with the address sanitizer.
Usage: ci/imgtest.py [work-dir]   (needs gcc and pip3 install pillow)"""
import os, random, struct, subprocess, sys, tempfile, warnings, zlib
warnings.simplefilter('ignore', DeprecationWarning)     # Image.getdata()
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK = sys.argv[1] if len(sys.argv) > 1 else tempfile.mkdtemp()
os.makedirs(WORK, exist_ok=True)
EXE = os.path.join(WORK, 'imgtest')
subprocess.check_call(['gcc', '-g', '-O1', '-Wall', '-DIMGTEST', '-fsanitize=address,undefined',
                       '-fno-sanitize-recover=all', '-fno-sanitize=shift-base', '-fwrapv', '-I' + ROOT + '/jamiga/jamint', '-o', EXE,
                       ROOT + '/ci/imgtest.c', ROOT + '/jamiga/jamint/imgdecode.c'])

def photo(w, h):
    im = Image.new('RGB', (w, h))
    im.putdata([((x * 255) // w, (y * 255) // h, (x * y // 7) & 127) for y in range(h) for x in range(w)])
    d = ImageDraw.Draw(im)
    d.ellipse([w // 4, h // 4, 3 * w // 4, 3 * h // 4], fill=(240, 60, 40))
    d.line([0, 0, w, h], fill=(0, 0, 0))
    return im

def adam7(im, path, depth_type):
    """Pillow cannot write interlaced PNGs"""
    w, h = im.size
    bpp = len(im.getbands())
    data = im.tobytes()
    raw = b''
    for x0, y0, dx, dy in ((0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)):
        for y in range(y0, h, dy):
            row = b''.join(data[(y * w + x) * bpp:(y * w + x + 1) * bpp] for x in range(x0, w, dx))
            if row:
                raw += b'\1' + bytes((row[i] - (row[i - bpp] if i >= bpp else 0)) & 255 for i in range(len(row)))
    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    z = zlib.compress(raw, 9)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, depth_type, 0, 0, 1)) +
                chunk(b'IDAT', z[:100]) + chunk(b'IDAT', z[100:]) + chunk(b'IEND', b''))

def packbits(row):
    out, i = b'', 0
    while i < len(row):
        n = 1
        while i + n < len(row) and n < 128 and row[i + n] == row[i]:
            n += 1
        if n > 2:
            out += bytes([257 - n, row[i]])
        else:
            n = min(5, len(row) - i)
            out += bytes([n - 1]) + row[i:i + n]
        i += n
    return out

def ilbm(path, w, h, values, depth, palette, camg=0, packed=1, masking=0, transparent=0):
    body = b''
    for y in range(h):
        for p in range(depth):
            row = bytearray((w + 15) // 16 * 2)
            for x in range(w):
                if values[y * w + x] >> p & 1:
                    row[x >> 3] |= 128 >> (x & 7)
            body += packbits(bytes(row)) if packed else bytes(row)
    def chunk(t, d):
        return t + struct.pack('>I', len(d)) + d + b'\0' * (len(d) & 1)
    parts = chunk(b'BMHD', struct.pack('>HHhhBBBBHBBhh', w, h, 0, 0, depth, masking, packed, 0, transparent, 10, 11, w, h))
    if palette:
        parts += chunk(b'CMAP', bytes(palette))
    parts += chunk(b'CAMG', struct.pack('>I', camg)) + chunk(b'BODY', body)
    with open(path, 'wb') as f:
        f.write(b'FORM' + struct.pack('>I', len(parts) + 4) + b'ILBM' + parts)

files = []          # name, expected RGBA image, largest and mean difference allowed
def add(name, want, most=0, mean=0.0):
    files.append((os.path.join(WORK, name), want.convert('RGBA'), most, mean))
    return files[-1][0]
def saved(name, im, most=0, mean=0.0, **options):
    p = os.path.join(WORK, name)
    im.save(p, **options)
    add(name, Image.open(p), most, mean)

for w, h in ((1, 1), (7, 5), (101, 67), (320, 200)):
    s = '%dx%d' % (w, h)
    rgb = photo(w, h)
    alpha = rgb.convert('RGBA')
    alpha.putalpha(Image.frombytes('L', (w, h), bytes((x * 5 + y) & 255 for y in range(h) for x in range(w))))
    pal = rgb.quantize(200)
    saved('rgb-%s.png' % s, rgb)
    saved('rgba-%s.png' % s, alpha)
    saved('grey-%s.png' % s, rgb.convert('L'))
    saved('la-%s.png' % s, alpha.convert('LA'))
    saved('bw-%s.png' % s, rgb.convert('1'))
    saved('pal-%s.png' % s, pal)
    saved('stored-%s.png' % s, rgb, compress_level=0)
    for n in (2, 4, 16):
        saved('pal%d-%s.png' % (n, s), rgb.quantize(n), bits={2: 1, 4: 2, 16: 4}[n])
    saved('trans-%s.png' % s, pal, transparency=3)
    adam7(rgb, add('adam7-%s.png' % s, rgb), 2)
    adam7(alpha, add('adam7a-%s.png' % s, alpha), 6)
    saved('plain-%s.gif' % s, pal, interlace=0)
    saved('inter-%s.gif' % s, pal, interlace=1)
    saved('trans-%s.gif' % s, rgb.quantize(7), transparency=2)
    for q in (30, 90):
        for sub in (0, 1, 2):
            for prog in (False, True):
                # Pillow smooths the colours of 4:2:0, this decoder repeats them
                most, mean = (4, 1.0) if sub == 0 else (255, 6.0 if w > 9 else 9.0)
                saved('q%d-%d-%d-%s.jpg' % (q, sub, prog, s), rgb, most, mean, quality=q, subsampling=sub, progressive=prog)
    saved('grey-%s.jpg' % s, rgb.convert('L'), 4, 1.0)
    saved('restart-%s.jpg' % s, rgb, 4, 1.0, quality=80, subsampling=0, restart_marker_blocks=3)
    saved('optimized-%s.jpg' % s, rgb, 4, 1.0, quality=95, subsampling=0, optimize=True)
    for depth in (1, 2, 5, 8):
        im = rgb.quantize(1 << depth)
        palette = (im.getpalette() + [0] * 768)[:3 << depth]
        ilbm(add('d%d-%s.ilbm' % (depth, s), im), w, h, list(im.getdata()), depth, palette, packed=depth & 1)
    im = rgb.quantize(8)
    want = im.convert('RGBA')
    want.putdata([(0, 0, 0, 0) if v == 1 else c for v, c in zip(im.getdata(), want.getdata())])
    ilbm(add('trans-%s.ilbm' % s, want), w, h, list(im.getdata()), 3, (im.getpalette() + [0] * 24)[:24], masking=2, transparent=1)
    ilbm(add('deep-%s.ilbm' % s, rgb), w, h, [r | g << 8 | b << 16 for r, g, b in rgb.getdata()], 24, None)
    # HAM6: the three basic colours one after the other
    r = random.Random(4)
    base = [r.randrange(256) for i in range(48)]
    values, want = [], []
    for y in range(h):
        c = base[0:3]
        for x in range(w):
            v = r.randrange(64)
            values.append(v)
            low = v & 15
            c = list(c)
            if v >> 4 == 0: c = base[3 * low:3 * low + 3]
            else: c[{1: 2, 2: 0, 3: 1}[v >> 4]] = low * 17
            want.append(tuple(c))
    im = Image.new('RGB', (w, h))
    im.putdata(want)
    ilbm(add('ham-%s.ilbm' % s, im), w, h, values, 6, base, camg=0x800)

bad = 0
for path, want, most, mean in files:
    r = subprocess.run([EXE, path], stdout=subprocess.PIPE)
    out = r.stdout
    name = os.path.basename(path)
    if r.returncode or len(out) != 8 + 4 * want.width * want.height or struct.unpack('>II', out[:8]) != want.size:
        print('FAIL', name, r.returncode, len(out))
        bad += 1
        continue
    a, b = out[8:], want.tobytes()
    total = top = 0
    for i in range(0, len(a), 4):
        p, q = (a[i + 1], a[i + 2], a[i + 3], a[i]), b[i:i + 4]
        if p == tuple(q) or (p[3] == 0 and q[3] == 0):
            continue
        for k in range(4):
            d = abs(p[k] - q[k])
            total += d
            top = max(top, d)
    if top > most or total > mean * len(a):
        print('FAIL', name, 'largest difference', top, 'mean', total / len(a))
        bad += 1
print('%d pictures, %d wrong' % (len(files), bad))
small = [f[0] for f in files if '101x67' in f[0]]
size = (len(small) + 3) // 4
jobs = [subprocess.Popen([EXE, '-fuzz', '400'] + small[i:i + size]) for i in range(0, len(small), size)]
for j in jobs:
    if j.wait():
        bad += 1
print('FAILED' if bad else 'ALL OK')
sys.exit(1 if bad else 0)

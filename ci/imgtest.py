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

# ----- animated GIFs -----

def animated(path, w, h, frames, loops, delays, r):
    """frames: x, y, picture (P), transparent index or None, disposal"""
    def lzw(values, bits):
        # Only codes for single pixels, with a clear code before they get longer
        clear, codes, out, acc, have = 1 << bits, [], bytearray(), 0, 0
        for i, v in enumerate(values):
            if i % ((1 << bits) - 2) == 0:
                codes.append(clear)
            codes.append(v)
        for c in codes + [clear + 1]:
            acc |= c << have
            have += bits + 1
            while have >= 8:
                out.append(acc & 255)
                acc >>= 8
                have -= 8
        out.append(acc & 255)
        return bytes([bits]) + b''.join(bytes([len(out[i:i + 255])]) + out[i:i + 255] for i in range(0, len(out), 255)) + b'\0'
    data = b'GIF89a' + struct.pack('<HHBBB', w, h, 0xF7, 0, 0) + bytes(r.randrange(256) for i in range(768))
    if loops is not None:
        data += b'\x21\xFF\x0BNETSCAPE2.0\x03\x01' + struct.pack('<H', loops) + b'\0'
    data += b'\x21\xFE\x05hello\0'
    for (x, y, im, transparent, dispose), delay in zip(frames, delays):
        own = r.random() < 0.5
        inter = r.random() < 0.4
        data += b'\x21\xF9\x04' + struct.pack('<BHB', dispose << 2 | (transparent is not None), delay, transparent or 0) + b'\0'
        data += b'\x2C' + struct.pack('<HHHHB', x, y, im.width, im.height, (0x87 if own else 0) | (0x40 if inter else 0))
        if own:
            data += bytes(im.getpalette()[:768])
        px, rows = im.tobytes(), range(im.height)
        if inter:
            rows = [*rows[0::8], *rows[4::8], *rows[2::4], *rows[1::2]]
        data += lzw(b''.join(px[k * im.width:(k + 1) * im.width] for k in rows), 8)
    with open(path, 'wb') as f:
        f.write(data + b';')

def expected(path):
    """The frames put over each other by the book"""
    im = Image.open(path)
    w, h = im.size
    canvas, result, before = Image.new('RGBA', (w, h)), [], None
    for i in range(im.n_frames):
        x, y, part, dispose, delay = parts[path][i]
        old = canvas.copy()
        canvas.paste(part, (x, y), part)
        result.append((delay, canvas.copy()))
        if dispose == 2:
            canvas.paste((0, 0, 0, 0), (x, y, x + part.width, y + part.height))
        elif dispose == 3:
            canvas = old
    return result

parts = {}
moving = []
r = random.Random(7)
for k in range(24):
    w, h = r.randrange(1, 60), r.randrange(1, 60)
    frames, delays = [], []
    for i in range(r.randrange(2, 9)):
        fw, fh = r.randrange(1, w + 1), r.randrange(1, h + 1)
        x, y = r.randrange(w - fw + 1), r.randrange(h - fh + 1)
        if i == 0 and k % 2:
            x, y, fw, fh = 0, 0, w, h
        part = Image.new('P', (fw, fh))
        part.putpalette([r.randrange(256) for j in range(768)])
        part.putdata([r.randrange(6) for j in range(fw * fh)])
        frames.append((x, y, part, r.choice((None, 0, 3)), r.randrange(4) if k > 3 else k))
        delays.append(r.randrange(200))
    path = os.path.join(WORK, 'anim-%d.gif' % k)
    loops = r.choice((None, 0, 1, 5))
    animated(path, w, h, frames, loops, delays, r)
    # The same pictures once more, with the palette that is really used
    data = open(path, 'rb').read()
    at, colours = 13 + 768 + (19 if loops is not None else 0) + 9, data[13:13 + 768]
    parts[path] = []
    for (x, y, part, transparent, dispose), delay in zip(frames, delays):
        flags = data[at + 8 + 9]
        table = data[at + 18:at + 18 + 768] if flags & 0x80 else colours
        at += 18 + (768 if flags & 0x80 else 0) + 1
        while data[at]:
            at += 1 + data[at]
        at += 1
        rgba = Image.new('RGBA', part.size)
        rgba.putdata([(0, 0, 0, 0) if v == transparent else (*table[3 * v:3 * v + 3], 255) for v in part.getdata()])
        parts[path].append((x, y, rgba, dispose, delay))
    moving.append((path, 1 if loops is None else loops + 1 if loops else 0, expected(path)))
# And those that Pillow writes
base = photo(80, 50)
turning = [base.rotate(20 * i).quantize(64) for i in range(8)]
path = os.path.join(WORK, 'anim-pillow-101x67.gif')
turning[0].save(path, save_all=True, append_images=turning[1:], duration=70, loop=0)
im = Image.open(path)
want = []
for i in range(im.n_frames):
    im.seek(i)
    want.append((7, im.convert('RGBA')))
moving.append((path, 0, want))
for path, loops, want in moving:
    # Twice, see Frames() in imgtest.c
    data = subprocess.run([EXE, '-frames', path], stdout=subprocess.PIPE).stdout
    w, h = want[0][1].size
    ok = data[:16] == struct.pack('>IIII', len(want), loops, w, h)
    data, n = data[16:], 4 + 4 * w * h
    ok = ok and len(data) == 2 * len(want) * n
    for i, (delay, im) in enumerate(want + want):
        if not ok:
            break
        a, b = data[i * n:(i + 1) * n], im.tobytes()
        ok = a[:4] == struct.pack('>I', delay) and all(
            (a[j + 4] == 0 and b[j + 3] == 0) or (a[j + 5:j + 8] == b[j:j + 3] and a[j + 4] == b[j + 3]) for j in range(0, len(b), 4))
    if not ok:
        print('FAIL', os.path.basename(path))
        bad += 1
print('%d animated GIFs' % len(moving))

small = [m[0] for m in moving[4:10]] + [f[0] for f in files if '101x67' in f[0]]
size = (len(small) + 3) // 4
jobs = [subprocess.Popen([EXE, '-fuzz', '400'] + small[i:i + size]) for i in range(0, len(small), size)]
for j in jobs:
    if j.wait():
        bad += 1
print('FAILED' if bad else 'ALL OK')
sys.exit(1 if bad else 0)

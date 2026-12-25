#!/usr/bin/env python3
"""Tests how the VM reads ZIP/JAR files (src/zipfile.c, src/inflate.c)
against Python's zipfile: files of all kinds and compression levels, then
damaged copies with the address sanitizer.
Usage: ci/ziptest.py [file.jar ...]   (needs gcc; the JARs are tested, too)"""
import io, os, random, struct, subprocess, sys, tempfile, zipfile, zlib
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORK = tempfile.mkdtemp()
EXE = os.path.join(WORK, 'ziptest')
subprocess.check_call(['gcc', '-g', '-O1', '-Wall', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                       '-DJA_TARGETOS=6', '-DJAMIGA_CONFIG_H', '-DJA_LINUX=6', '-DJA_MACOSX=5',
                       '-I' + ROOT, '-I' + ROOT + '/src', '-o', EXE, ROOT + '/ci/ziptest.c',
                       ROOT + '/src/zipfile.c', ROOT + '/src/inflate.c'])
rnd = random.Random(int(os.environ.get("SEED", 1)))

def names_file(path, names):
    with open(path, 'w') as f:
        f.write(''.join(n + '\n' for n in names))

def check(path):
    with zipfile.ZipFile(path) as z:
        names = [i.filename for i in z.infolist()]
        want = b''.join(struct.pack('>I', len(d)) + d for d in (z.read(n) for n in names))
    listed = os.path.join(WORK, os.path.basename(path) + '.names')
    names_file(listed, names + ['not/there.class'])
    got = subprocess.run([EXE, path, listed], stdout=subprocess.PIPE, check=True).stdout
    assert got == want + b'\xff\xff\xff\xff', path
    print('ok  %s: %d entries, %d bytes' % (os.path.basename(path), len(names), len(want)))
    return names

def contents():
    words = [bytes(rnd.choices(range(97, 123), k=rnd.randint(2, 9))) for _ in range(300)]
    yield 'empty', b''
    yield 'one', b'x'
    yield 'zeros', bytes(200000)
    yield 'random', rnd.randbytes(100000)
    yield 'text', b' '.join(rnd.choices(words, k=60000))
    # far matches, longest codes
    block = rnd.randbytes(32768)
    yield 'far', block + block[:20000] + block
    yield 'skewed', bytes(min(int(rnd.expovariate(0.08)), 255) for _ in range(150000))
    for i in range(60):
        n = int(2 ** rnd.uniform(0, 15))
        yield 'small%d' % i, b' '.join(rnd.choices(words, k=n))[:n]

made = []
data = list(contents())
for level, strategy in ((0, 0), (1, 0), (6, 0), (9, 0), (6, zlib.Z_HUFFMAN_ONLY), (6, zlib.Z_FIXED), (6, zlib.Z_RLE)):
    # deflated by hand, for the strategies and pieces that zipfile does not make
    path = os.path.join(WORK, 'level%d-%d.zip' % (level, strategy))
    out, central = io.BytesIO(), b''
    for name, d in data:
        c = zlib.compressobj(level, zlib.DEFLATED, -15, 9, strategy)
        packed = b''
        for at in range(0, len(d), 70000):
            packed += c.compress(d[at:at + 70000]) + c.flush(rnd.choice((zlib.Z_NO_FLUSH, zlib.Z_FULL_FLUSH, zlib.Z_SYNC_FLUSH)))
        packed += c.flush()
        n, pos = name.encode(), out.tell()
        # like the jar tool: sizes behind the data, extra field only here
        tail = struct.pack('<III', zlib.crc32(d), len(packed), len(d))
        extra = b'\xfe\xca\0\0' * rnd.choice((0, 1, 50))
        out.write(struct.pack('<IHHHHHIIIHH', 0x04034b50, 20, 8, 8, 0, 0, 0, 0, 0, len(n), len(extra)) + n + extra)
        out.write(packed + b'PK\7\x08' + tail)
        central += struct.pack('<IHHHHHH', 0x02014b50, 20, 20, 8, 8, 0, 0) + tail + struct.pack('<HHHHHII', len(n), 0, 0, 0, 0, 0, pos) + n
    pos = out.tell()
    comment = b'c' * (3000 if level == 9 else 0)
    out.write(central + struct.pack('<IHHHHIIH', 0x06054b50, 0, 0, len(data), len(data), len(central), pos, len(comment)) + comment)
    with open(path, 'wb') as f:
        f.write(out.getvalue())
    check(path)
    made.append(path)
for path in sys.argv[1:]:
    check(path)

# Encrypted entries and other compressions are refused (-2), not read
path = os.path.join(WORK, 'bzip2.zip')
with zipfile.ZipFile(path, 'w', zipfile.ZIP_BZIP2) as z:
    z.writestr('a', b'hello' * 100)
names_file(path + '.names', ['a'])
assert subprocess.run([EXE, path, path + '.names'], stdout=subprocess.PIPE).stdout == b'\xff\xff\xff\xfe'

# Damaged copies of a small file: must neither crash nor hang
small = os.path.join(WORK, 'small.zip')
with zipfile.ZipFile(small, 'w', zipfile.ZIP_DEFLATED) as z:
    for name, d in data[-60:]:
        z.writestr(name, d[:3000])
good = open(small, 'rb').read()
names_file(small + '.names', [n for n, _ in data[-60:]])
jobs = []
for i in range(600):
    bad = bytearray(good)
    for _ in range(rnd.choice((1, 5, 100))):
        bad[rnd.randrange(len(bad))] = rnd.randrange(256)
    if i % 5 == 0:
        del bad[rnd.randrange(len(bad)):][:rnd.randrange(3000)]
    p = os.path.join(WORK, 'bad%d.zip' % i)
    with open(p, 'wb') as f:
        f.write(bad)
    jobs.append(p)
with ThreadPoolExecutor(os.cpu_count()) as pool:
    for p, r in zip(jobs, pool.map(lambda p: subprocess.run([EXE, '-fuzz', p, small + '.names'], timeout=60, capture_output=True), jobs)):
        assert r.returncode == 0, p + '\n' + r.stderr.decode()
print('ok  %d damaged files' % len(jobs))
print('ALL OK')

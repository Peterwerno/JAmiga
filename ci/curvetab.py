#!/usr/bin/env python3
"""Writes java-ssl/curvetab.h: the numbers of the curves P-256 and P-384 and
the odd multiples 1, 3, ... 63 of their generators.

Usage: ci/curvetab.py > java-ssl/curvetab.h
"""
CURVES = [
    (256, 2**256 - 2**224 + 2**192 + 2**96 - 1,
     0xffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551,
     0x5ac635d8aa3a93e7b3ebbd55769886bc651d06b0cc53b0f63bce3c3e27d2604b,
     0x6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296,
     0x4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5),
    (384, 2**384 - 2**128 - 2**96 + 2**32 - 1,
     0xffffffffffffffffffffffffffffffffffffffffffffffffc7634d81f4372ddf581a0db248b0a77aecec196accc52973,
     0xb3312fa7e23ee7e4988e056be3f82d19181d9c6efe8141120314088f5013875ac656398d8a2ed19d2a85c8edd3ec2aef,
     0xaa87ca22be8b05378eb1c71ef320ad746e1d3b628ba79b9859f741e082542a385502f25dbf55296c3a545e3872760ab7,
     0x3617de4a96262c6f5d9e98bf9292dc29f8f41dbd289a147ce9da3113b5f0b8c00a60b1ce1d7e819d7a431d7c90ea0e5f),
]


def add(p, a, b):
    if a == b:
        s = (3 * a[0] * a[0] - 3) * pow(2 * a[1], -1, p)
    else:
        s = (b[1] - a[1]) * pow(b[0] - a[0], -1, p)
    x = (s * s - a[0] - b[0]) % p
    return x, (s * (a[0] - x) - a[1]) % p


def words(v, bits):
    return ', '.join('0x%08X' % (v >> i & 0xffffffff) for i in range(bits - 32, -1, -32))


print('/* Written by ci/curvetab.py */\n')
for bits, p, order, b, x, y in CURVES:
    assert (y * y - x * x * x + 3 * x - b) % p == 0
    n = 'P%d' % bits
    for name, v in (('p', p), ('order', order), ('b', b)):
        print('static const u32 %s%s[] = { %s };' % (n, name, words(v, bits)))
    print('static const u32 %stable[] = {' % n)
    g = x, y
    twice = add(p, g, g)
    for i in range(32):
        print('\t%s,\n\t%s,' % (words(g[0], bits), words(g[1], bits)))
        g = add(p, g, twice) if i else add(p, twice, g)
    print('};')
    raw = b'\4' + x.to_bytes(bits // 8, 'big') + y.to_bytes(bits // 8, 'big')
    print('static const unsigned char %sgenerator[] = { %s };' % (n, ', '.join(map(str, raw))))
    print('static const struct Curve %s = { %d, BR_EC_secp%dr1, %sp, %sorder, %sb, %stable, Reduce%d, %sgenerator };\n' % (
        n, bits // 32, bits, n, n, n, n, bits, n))

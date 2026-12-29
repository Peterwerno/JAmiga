#!/usr/bin/env python3
"""Writes java-crypto/tables.h: the tables of DES, Blowfish, RC2 and MD5.

DES comes from the tables of the standard (FIPS 46-3): S boxes and the
permutation P become one table for each S box, with everything rotated left
by one bit (see DesRounds() in java-crypto/block.c). Blowfish takes the
fractional part of pi, MD5 the sines of 1 to 64.
Usage: ci/cryptotab.py > java-crypto/tables.h
"""
import math
import os

S = '''
e4d12fb83a6c5907 0f74e2d1a6cb9538 41e8d62bfc973a50 fc8249175b3ea06d
f18e6b34972dc05a 3d47f28ec01a69b5 0e7ba4d158c6932f d8a13f42b67c05e9
a09e63f51dc7b428 d709346a285ecbf1 d6498f30b12c5ae7 1ad069874fe3b52c
7de3069a1285bc4f d8b56f03472c1ae9 a690cb7df13e5284 3f06a1d8945bc72e
2c417ab6853fd0e9 eb2c47d150fa3986 421bad78f9c5630e b8c71e2d6f09a453
c1af92680d34e75b af427c9561de0b38 9ef528c3704a1db6 432c95fabe17608d
4b2ef08d3c975a61 d0b7491ae35c2f86 14bdc37eaf680592 6bd814a7950fe23c
d2846fb1a93e50c7 1fd8a374c56b0e92 7b419ce206adf358 21e74a8dfc90356b
'''.split()
S = [[[int(c, 16) for c in S[4 * box + row]] for row in range(4)] for box in range(8)]
assert all(sorted(r) == list(range(16)) for b in S for r in b)
P = [16, 7, 20, 21, 29, 12, 28, 17, 1, 15, 23, 26, 5, 18, 31, 10,
     2, 8, 24, 14, 32, 27, 3, 9, 19, 13, 30, 6, 22, 11, 4, 25]
PC1 = [57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18, 10, 2, 59, 51, 43, 35, 27, 19, 11, 3, 60, 52, 44, 36,
       63, 55, 47, 39, 31, 23, 15, 7, 62, 54, 46, 38, 30, 22, 14, 6, 61, 53, 45, 37, 29, 21, 13, 5, 28, 20, 12, 4]
PC2 = [14, 17, 11, 24, 1, 5, 3, 28, 15, 6, 21, 10, 23, 19, 12, 4, 26, 8, 16, 7, 27, 20, 13, 2,
       41, 52, 31, 37, 47, 55, 30, 40, 51, 45, 33, 48, 44, 49, 39, 56, 34, 53, 46, 42, 50, 36, 29, 32]


def rol(x, n):
    return (x << n | x >> 32 - n) & 0xffffffff


def sp(box, x):
    v = S[box][x >> 4 & 2 | x & 1][x >> 1 & 15] << 28 - 4 * box
    r = 0
    for i, p in enumerate(P):
        r |= (v >> 32 - p & 1) << 31 - i
    return rol(r, 1)


def pi_words(n):
    """The first 32 * n bits of pi behind the point"""
    bits = 32 * n + 64
    one = 1 << bits

    def arctan(x):
        total = 0
        power = one // x
        k = 1
        while power:
            total += power // k if k % 4 == 1 else -(power // k)
            power //= x * x
            k += 2
        return total
    pi = 4 * (4 * arctan(5) - arctan(239)) - 3 * one >> 64
    return [pi >> 32 * (n - 1 - i) & 0xffffffff for i in range(n)]


RC2 = '''d978f9c419ddb5ed28e9fd794aa0d89dc67e37832b76538e624c6488448bfba2
179a59f587b34f1361456d8d09817d32bd8f40eb86b77b0bf09521225c6b4e82
54d66593ce60b21c7356c014a78cf1dc1275ca1f3bbee4d1423dd430a33cb626
6fbf0eda4669075727f21d9bbc944303f811c7f690ef3ee706c3d52fc8661ed7
08e8eade8052eef784aa72ac354d6a2a961ad2715a1549744b9fd05e0418a4ec
c2e0416e0f51cbcc2491af50a1f47039997c3a8523b8b47afc02365b25559731
2d5dfa98e38a92ae05df2910676cbac9d300e6cfe19ea82c6316013f58e289a9
0d38341bab33ffb0bb480c5fb9b1cd2ec5f3db47e5a59c770aa62068fe7fc1ad'''.replace('\n', '')


def table(kind, name, values, digits, per):
    print('static const %s %s = {' % (kind, name))
    for i in range(0, len(values), per):
        print('\t' + ', '.join('0x%0*X' % (digits, v) for v in values[i:i + per]) + ',')
    print('};\n')


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    text = open(os.path.join(root, 'java-ssl/cipher.h')).read()
    print(text[:text.index('*/')].replace('java-ssl/cipher.h', 'java-crypto/tables.h') + '*/\n')
    print('/* Made by ci/cryptotab.py, do not change it here */\n')
    table('uint32_t', 'desSP[8 * 64]', [sp(b, x) for b in range(8) for x in range(64)], 8, 8)
    table('unsigned char', 'desPC1[56]', [x - 1 for x in PC1], 2, 14)
    table('unsigned char', 'desPC2[48]', [x - 1 for x in PC2], 2, 12)
    table('uint32_t', 'piWords[18 + 4 * 256]', pi_words(18 + 1024), 8, 8)
    table('unsigned char', 'rc2Table[256]', list(bytes.fromhex(RC2)), 2, 16)
    table('uint32_t', 'md5Sines[64]', [int(abs(math.sin(i)) * 2 ** 32) for i in range(1, 65)], 8, 8)


main()

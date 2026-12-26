#!/usr/bin/env python3
"""Makes the root certificates for https from the list of Mozilla.

Only the name and the key of each authority are kept, in 16 files after the
first four bits of the SHA-256 of the name, so that a program reads only the
one or two that it needs (de.jamiga.ssl.Roots). Format of an entry, all
numbers with the high byte first (java-ssl/tls.c, ReadRoot()):

  2 bytes   length of the entry
  4 bytes   the first four bytes of the SHA-256 of the name
  1 byte    1: an authority (0: the certificate of a server itself)
  2 bytes   length of the name, then the name (DER)
  1 byte    0: RSA, then 2 bytes length of the modulus, modulus, exponent;
            otherwise the number of the curve in TLS, then the point

Usage: ci/cacerts.py <certifi wheel or PEM file> <output directory>
"""
import base64
import hashlib
import os
import re
import sys
import zipfile

CURVES = {bytes.fromhex('2a8648ce3d030107'): 23, bytes.fromhex('2b81040022'): 24}
RSA = bytes.fromhex('2a864886f70d010101')
EC = bytes.fromhex('2a8648ce3d0201')


def der(data):
    """The elements in data: (tag, content, all of it)"""
    i = 0
    while i < len(data):
        start = i
        tag, n = data[i], data[i + 1]
        i += 2
        if n & 0x80:
            k = n & 0x7f
            n = int.from_bytes(data[i:i + k], 'big')
            i += k
        assert i + n <= len(data)
        yield tag, data[i:i + n], data[start:i + n]
        i += n


def entry(cert):
    tbs = next(der(next(der(cert))[1]))[1]
    parts = list(der(tbs))
    if parts[0][0] == 0xa0:
        parts = parts[1:]
    name = parts[4][2]
    algorithm, bits = list(der(parts[5][1]))[:2]
    oids = list(der(algorithm[1]))
    key = bits[1][1:]
    if oids[0][1] == RSA:
        n, e = [x[1].lstrip(b'\0') for x in der(next(der(key))[1])]
        data = b'\0' + len(n).to_bytes(2, 'big') + n + e
    elif oids[0][1] == EC and oids[1][1] in CURVES:
        data = bytes([CURVES[oids[1][1]]]) + key
    else:
        return None, None
    h = hashlib.sha256(name).digest()[:4]
    body = h + b'\1' + len(name).to_bytes(2, 'big') + name + data
    return h, (len(body) + 2).to_bytes(2, 'big') + body


def main():
    source, out = sys.argv[1:3]
    if source.endswith('.whl'):
        pem = zipfile.ZipFile(source).read('certifi/cacert.pem').decode('utf-8')
    else:
        pem = open(source, encoding='utf-8').read()
    buckets = [[] for _ in range(16)]
    used = 0
    certs = re.findall(r'-----BEGIN CERTIFICATE-----(.*?)-----END CERTIFICATE-----', pem, re.S)
    for c in certs:
        h, e = entry(base64.b64decode(c))
        if e:
            buckets[h[0] >> 4].append(e)
            used += 1
    assert used > 100
    os.makedirs(out, exist_ok=True)
    for i, b in enumerate(buckets):
        with open(os.path.join(out, 'roots%x' % i), 'wb') as f:
            f.write(b''.join(sorted(b)))
    print('%d of %d root certificates, %d bytes' % (used, len(certs), sum(len(e) for b in buckets for e in b)))


main()

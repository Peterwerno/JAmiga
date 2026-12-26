/*
 * Prints results of the arithmetic of java-ssl/ (curves, RSA, checksums)
 * for made-up numbers. On the Amiga most of it is assembler, once for the
 * 68000 and once for the 68020, so the output there must be the same as on
 * the machine that builds (ci/tls-test.sh math).
 *
 * Usage: tlsmath [fast]    fast: the routines for the 68020
 */
#include <stdio.h>
#include <string.h>

#include "inner.h"
#include "bignum.h"
#include "cipher.h"
#include "curves.h"

static unsigned long number = 1;

static void Fill(unsigned char *p, int n) {
	while(n--) {
		number = (number * 1103515245UL + 12345) & 0xFFFFFFFFUL;
		*p++ = number >> 16;
	}
}

static void Show(const char *name, int kind, const unsigned char *p, int n) {
	unsigned long sum = 1;

	while(n--) sum = (sum * 31 + *p++) & 0xFFFFFFFFUL;
	printf("%s %d %08lx\n", name, kind, sum);
}

int main(int argc, char **argv) {
	static const int curves[] = { 23, 24, 29 };	/* P-256, P-384, 25519 */
	static unsigned char point[133], k[48], l[48], modulus[512], x[700];
	static unsigned char exponent[] = { 1, 0, 1 };
	unsigned char iv[12], extra[13], tag[16];
	int i, j, n, length;

	BigInit(argc > 1);
	CipherInit(argc > 1);
	for(i = 0; i < 6; i++) {
		int curve = curves[i / 2];

		n = curve == 24 ? 48 : 32;
		Fill(k, n);
		k[0] &= 0x7F;
		Fill(l, n);
		l[0] &= 0x7F;
		length = CurvesEC.mulgen(point, k, n, curve);
		Show("mulgen", curve, point, length);
		CurvesEC.mul(point, length, l, n, curve);
		Show("mul", curve, point, length);
		if(curve == 29) continue;
		CurvesEC.muladd(point, NULL, length, l, n, k, n, curve);
		Show("muladd", curve, point, length);
	}
	for(n = 256; n <= 512; n += 256) {
		br_rsa_public_key key;

		key.n = modulus;
		key.nlen = n;
		key.e = exponent;
		key.elen = 3;
		Fill(modulus, n);
		modulus[0] |= 0x80;
		modulus[n-1] |= 1;
		Fill(x, n);
		x[0] &= 0x7F;
		FastRsaPublic(x, n, &key);
		Show("rsa", n * 8, x, n);
	}
	for(i = 0; i < 40; i++) {
		n = (i * 17) % 600;
		Fill(k, 32);
		Fill(iv, 12);
		Fill(extra, 13);
		Fill(x, sizeof(x));
		// the largest numbers, too
		if(i % 5 == 0) {
			memset(x, 255, sizeof(x));
			memset(k, 255, 32);
		}
		for(j = 0; j < 2; j++) {
			FastPoly1305(k, iv, x + j, n, extra, 13, tag, br_chacha20_ct_run, j);
			Show("poly1305", n, tag, 16);
			FastGhash(tag, k, x + j, n);
			Show("ghash", n, tag, 16);
		}
	}
	return 0;
}

/*
 * File:    java17/files.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * /dev/random and /dev/urandom for java.security.SecureRandom, from the pool
 * of java-ssl/random.c.
 */

#include <string.h>
#include <stdlib.h>
#include "bearssl.h"
#include "../java-ssl/random.h"
#include <proto/exec.h>

static br_hmac_drbg_context generator;
static struct SignalSemaphore lock;
static int ready = 0;

void Java17Random(void *data, long length) {
	unsigned char seed[32];

	Forbid();
	if(!ready) {
		RandomInit();
		InitSemaphore(&lock);
		ready = 1;
	}
	Permit();
	ObtainSemaphore(&lock);
	if(ready == 1) {
		RandomSeed(seed);
		br_hmac_drbg_init(&generator, &br_sha256_vtable, seed, sizeof(seed));
		memset(seed, 0, sizeof(seed));
		ready = 2;
	}
	br_hmac_drbg_generate(&generator, data, length);
	ReleaseSemaphore(&lock);
}

/*
 * File:    java-ssl/tls13.h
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
 * TLS 1.3 for tls.c, on top of picotls (picotls/) with the arithmetic of
 * bignum.h, curves.h, cipher.h and BearSSL.
 *
 * The first message to the server offers both versions, and its answer
 * decides who goes on: picotls, or BearSSL as if it had sent that message.
 */

#ifndef JAMIGA_TLS13_H
#define JAMIGA_TLS13_H

struct Tls;
struct Modern;

/* tls.c: memory, filled with zeros */
void *TlsAllocate(size_t size);
void TlsRelease(void *memory);

/* More random bytes for all connections; before ModernStart() */
void ModernSeed(const unsigned char *seed, size_t length);

/* Makes tls->modern with the first message. classic: TLS 1.2 is possible,
   too. ticket: from ModernTicket() or NULL. 0: no memory */
int ModernStart(struct Tls *tls, int classic, const unsigned char *ticket, size_t length);
void ModernFree(struct Tls *tls);

/* As the functions in tls.h. ModernReceived() can end with a server that has
   chosen TLS 1.2: then tls->modern is NULL, and the rest is for BearSSL */
int ModernError(struct Tls *tls);
unsigned ModernState(struct Tls *tls);
int ModernConnected(struct Tls *tls);
int ModernResumed(struct Tls *tls);
size_t ModernReceived(struct Tls *tls, const unsigned char *data, size_t length);
size_t ModernToSend(struct Tls *tls, unsigned char *data, size_t length);
size_t ModernRead(struct Tls *tls, unsigned char *data, size_t length);
size_t ModernWrite(struct Tls *tls, const unsigned char *data, size_t length);
void ModernClose(struct Tls *tls);
const unsigned char *ModernTicket(struct Tls *tls, size_t *length);

#endif /* JAMIGA_TLS13_H */

/*
 * File:    src/inflate.h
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
 * Unpacks "deflate" data (RFC 1951), the compression of ZIP and JAR files.
 *
 * The output is one piece of memory, so it serves as the window as well:
 * apart from it only the tables (4 KB) are needed while Inflate() runs.
 */

#ifndef JAMIGA_INFLATE_H
#define JAMIGA_INFLATE_H

struct InflateInput {
	const unsigned char *p, *end;	/* the bytes that are there */
	/* Sets p and end to the bytes that follow; returns 0 if there are none.
	   May be NULL. */
	int (*more)(struct InflateInput *in);
	void *user;			/* for more() */
	/* private: */
	unsigned long bits;		/* read, but not used yet; lowest first */
	int have;			/* number of these */
	int missing;			/* bytes read after the end */
};

/*
 * Unpacks into out, at most size bytes. Returns the number of bytes, or -1
 * if the data is damaged or there is no memory for the tables.
 */
int Inflate(struct InflateInput *in, unsigned char *out, int size);

#endif

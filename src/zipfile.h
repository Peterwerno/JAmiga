/*
 * File:    src/zipfile.h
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
 * Reading classes from ZIP/JAR files.
 *
 * Entries can be stored or deflated, as the jar tool makes them. JAmiga's
 * own classes.zip, swing.zip and extra.zip are stored: that way they
 * load faster on a 68000. A ZIP file also gets around the 30 character file name limit
 * of the classic Amiga FFS, which many class files exceed (e.g.
 * ArrayIndexOutOfBoundsException.class).
 */

#ifndef JAMIGA_ZIPFILE_H
#define JAMIGA_ZIPFILE_H

struct ZipIndex;

/* Reads the index of a ZIP file (the JAmiga index entry JAMIGA.IDX at the
   front if there is one, else the central directory). NULL on failure. */
struct ZipIndex *ZipOpenIndex(const char *zipName);

/* Frees an index from ZipOpenIndex() */
void ZipFreeIndex(struct ZipIndex *zip);

/*
 * Looks up an entry. Returns its uncompressed size, or -1 if the entry
 * does not exist and -2 if it is encrypted or compressed with something
 * else than deflate.
 */
int ZipEntrySize(struct ZipIndex *zip, const char *entryName);

/*
 * Reads an entry into buf, unpacked. Returns the number of bytes, 0 if the
 * data is damaged. The ZIP file
 * stays open while the index exists, so calls must not overlap (the class
 * loader is serialized).
 */
int ZipReadEntry(struct ZipIndex *zip, const char *entryName, unsigned char *buf, int bufLen);

/*
 * The value of a main attribute in the manifest of a JAR, such as
 * "Main-Class", as a new string (free() it), or NULL.
 */
char *ZipManifestValue(struct ZipIndex *zip, const char *name);

#endif

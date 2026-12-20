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
 * Only stored (uncompressed) entries are supported, so no inflater is
 * needed on a 68000 ("zip -0" or "jar cf0"). A ZIP file also gets around
 * the 30 character file name limit of the classic Amiga FFS, which many
 * class files exceed (e.g. ArrayIndexOutOfBoundsException.class).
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
 * does not exist and -2 if it is compressed.
 */
int ZipEntrySize(struct ZipIndex *zip, const char *entryName);

/*
 * Reads an entry into buf. Returns the number of bytes read. The ZIP file
 * stays open while the index exists, so calls must not overlap (the class
 * loader is serialized).
 */
int ZipReadEntry(struct ZipIndex *zip, const char *entryName, unsigned char *buf, int bufLen);

#endif

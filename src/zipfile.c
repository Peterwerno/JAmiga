/*
 * File:    src/zipfile.c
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

#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "zipfile.h"

#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
#include <stdio.h>
typedef FILE *ZFILE;
static ZFILE zOpen(const char *name) { return fopen(name, "rb"); }
static void zClose(ZFILE f) { fclose(f); }
static int zSeek(ZFILE f, long pos) { return fseek(f, pos, SEEK_SET) == 0; }
static long zSize(ZFILE f) { fseek(f, 0, SEEK_END); return ftell(f); }
static int zRead(ZFILE f, void *buf, int len) { return (int)fread(buf, 1, len, f); }
#else
#include <proto/dos.h>
typedef BPTR ZFILE;
static ZFILE zOpen(const char *name) { return Open((STRPTR)name, MODE_OLDFILE); }
static void zClose(ZFILE f) { Close(f); }
static int zSeek(ZFILE f, long pos) { return Seek(f, pos, OFFSET_BEGINNING) >= 0; }
static long zSize(ZFILE f) { long s; Seek(f, 0, OFFSET_END); s = Seek(f, 0, OFFSET_CURRENT); return s; }
static int zRead(ZFILE f, void *buf, int len) { return (int)Read(f, buf, len); }
#endif

struct ZipEntry {
	const char *name;
	unsigned long localOffset;	/* offset of the local file header */
	unsigned long size;		/* uncompressed size */
	unsigned long compSize;
	unsigned short method;
};

struct ZipIndex {
	char *fileName;
	ZFILE file;		/* kept open: opening a file per class is slow on FFS */
	int count;
	struct ZipEntry *entries;	/* sorted by name */
	char *names;
};

/* ZIP numbers are little endian, the 68k is big endian */
static unsigned long le16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned long le32(const unsigned char *p) {
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
	       ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static int compareEntries(const void *a, const void *b) {
	return strcmp(((const struct ZipEntry *)a)->name, ((const struct ZipEntry *)b)->name);
}

void ZipFreeIndex(struct ZipIndex *zip) {
	if(!zip) return;
	if(zip->file) zClose(zip->file);
	free(zip->fileName);
	free(zip->entries);
	free(zip->names);
	free(zip);
}

struct ZipIndex *ZipOpenIndex(const char *zipName) {
	ZFILE f;
	long fileSize, tailPos;
	int tailLen, i, count;
	unsigned char *tail = NULL, *cd = NULL, *p, *eocd = NULL;
	unsigned long cdSize, cdOffset, namesLen = 0;
	struct ZipIndex *zip = NULL;
	char *namePtr;

	f = zOpen(zipName);
	if(!f) return NULL;

	/* The end of central directory record is in the last 22+65535 bytes */
	fileSize = zSize(f);
	if(fileSize < 22) goto fail;
	tailLen = fileSize < 22 + 65535 ? (int)fileSize : 22 + 65535;
	tailPos = fileSize - tailLen;
	tail = malloc(tailLen);
	if(!tail || !zSeek(f, tailPos) || zRead(f, tail, tailLen) != tailLen) goto fail;
	for(p = tail + tailLen - 22; p >= tail; p--) {
		if(p[0] == 'P' && p[1] == 'K' && p[2] == 5 && p[3] == 6) { eocd = p; break; }
	}
	if(!eocd) goto fail;
	count = (int)le16(eocd + 10);
	cdSize = le32(eocd + 12);
	cdOffset = le32(eocd + 16);
	free(tail); tail = NULL;

	cd = malloc(cdSize);
	if(!cd || !zSeek(f, cdOffset) || zRead(f, cd, (int)cdSize) != (int)cdSize) goto fail;

	/* First pass: size of all names */
	for(i = 0, p = cd; i < count; i++) {
		if(p + 46 > cd + cdSize || le32(p) != 0x02014b50) goto fail;
		namesLen += le16(p + 28) + 1;
		p += 46 + le16(p + 28) + le16(p + 30) + le16(p + 32);
	}

	zip = calloc(1, sizeof(struct ZipIndex));
	if(!zip) goto fail;
	zip->entries = malloc(sizeof(struct ZipEntry) * (count ? count : 1));
	zip->names = malloc(namesLen ? namesLen : 1);
	zip->fileName = malloc(strlen(zipName) + 1);
	if(!zip->entries || !zip->names || !zip->fileName) goto fail;
	strcpy(zip->fileName, zipName);

	namePtr = zip->names;
	for(i = 0, p = cd; i < count; i++) {
		int nameLen = (int)le16(p + 28);
		struct ZipEntry *e = &zip->entries[i];
		memcpy(namePtr, p + 46, nameLen);
		namePtr[nameLen] = 0;
		e->name = namePtr;
		e->method = (unsigned short)le16(p + 10);
		e->compSize = le32(p + 20);
		e->size = le32(p + 24);
		e->localOffset = le32(p + 42);
		namePtr += nameLen + 1;
		p += 46 + nameLen + le16(p + 30) + le16(p + 32);
	}
	zip->count = count;
	/* ci/classpath.sh writes the entries sorted; only sort other ZIPs */
	for(i = 1; i < count; i++)
		if(strcmp(zip->entries[i - 1].name, zip->entries[i].name) > 0) break;
	if(i < count)
		qsort(zip->entries, count, sizeof(struct ZipEntry), compareEntries);

	free(cd);
	zip->file = f;
	return zip;

fail:
	free(tail);
	free(cd);
	ZipFreeIndex(zip);
	zClose(f);
	return NULL;
}

static struct ZipEntry *findEntry(struct ZipIndex *zip, const char *entryName) {
	struct ZipEntry key;
	if(!zip) return NULL;
	key.name = entryName;
	return bsearch(&key, zip->entries, zip->count, sizeof(struct ZipEntry), compareEntries);
}

int ZipEntrySize(struct ZipIndex *zip, const char *entryName) {
	struct ZipEntry *e = findEntry(zip, entryName);
	if(!e) return -1;
	if(e->method != 0) return -2;
	return (int)e->size;
}

int ZipReadEntry(struct ZipIndex *zip, const char *entryName, unsigned char *buf, int bufLen) {
	struct ZipEntry *e = findEntry(zip, entryName);
	unsigned char lh[30];
	unsigned char skipBuf[256];
	ZFILE f;
	int retVal = 0;

	if(!e || e->method != 0) return 0;
	if(bufLen > (int)e->size) bufLen = (int)e->size;
	f = zip->file;
	if(!f) return 0;
	/* The local header can have a different extra field than the central one */
	if(zSeek(f, e->localOffset) && zRead(f, lh, 30) == 30 && le32(lh) == 0x04034b50) {
		int skip = (int)(le16(lh + 26) + le16(lh + 28));
		/* Read over name and extra field instead of a second Seek():
		   on FFS a Seek() can walk the file's block list */
		if(skip <= (int)sizeof(skipBuf) ? zRead(f, skipBuf, skip) == skip :
		   zSeek(f, e->localOffset + 30 + skip))
			retVal = zRead(f, buf, bufLen);
	}
	return retVal;
}

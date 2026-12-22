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
#include <sys/stat.h>
typedef FILE *ZFILE;
static ZFILE zOpen(const char *name) { return fopen(name, "rb"); }
static void zClose(ZFILE f) { fclose(f); }
static int zSeek(ZFILE f, long pos) { return fseek(f, pos, SEEK_SET) == 0; }
static long zSize(ZFILE f) { fseek(f, 0, SEEK_END); return ftell(f); }
static long zSizeQuick(ZFILE f) { struct stat st; return fstat(fileno(f), &st) ? -1 : (long)st.st_size; }
static int zRead(ZFILE f, void *buf, int len) { return (int)fread(buf, 1, len, f); }
#else
#include <proto/dos.h>
#include <dos/dos.h>
typedef BPTR ZFILE;
static ZFILE zOpen(const char *name) { return Open((STRPTR)name, MODE_OLDFILE); }
static void zClose(ZFILE f) { Close(f); }
static int zSeek(ZFILE f, long pos) { return Seek(f, pos, OFFSET_BEGINNING) >= 0; }
static long zSize(ZFILE f) { long s; Seek(f, 0, OFFSET_END); s = Seek(f, 0, OFFSET_CURRENT); return s; }
/* The file size from the file header block: unlike Seek(OFFSET_END) this
   does not walk the file's block list on FFS */
static long zSizeQuick(ZFILE f) {
	long size = -1;
	struct FileInfoBlock *fib = (struct FileInfoBlock *)AllocDosObject(DOS_FIB, NULL);
	if(fib) {
		if(ExamineFH(f, fib)) size = fib->fib_Size;
		FreeDosObject(DOS_FIB, fib);
	}
	return size;
}
static int zRead(ZFILE f, void *buf, int len) { return (int)Read(f, buf, len); }
#endif

struct ZipEntry {
	const char *name;
	unsigned long localOffset;	/* offset of the local file header */
	unsigned long size;		/* uncompressed size */
	unsigned long compSize;
	unsigned short method;
	int next;			/* next entry in the same hash bucket, -1 = end */
};

/*
 * Class files are read through a buffer: classes.zip stores the classes
 * in the order the VM loads them at start-up, so one Read() fetches the
 * next few classes. Before, every class cost a Seek() and three Read()
 * calls.
 */
#define ZIP_READ_AHEAD 32768

struct ZipIndex {
	char *fileName;
	ZFILE file;		/* kept open: opening a file per class is slow on FFS */
	int count;
	struct ZipEntry *entries;
	int *buckets;		/* hash table: first entry per bucket, -1 = none */
	unsigned int bucketMask;
	char *names;
	unsigned char *rbuf;	/* read-ahead buffer */
	long rbufPos;		/* file offset of rbuf[0] */
	int rbufLen;		/* valid bytes in rbuf */
	long filePos;		/* where the file stands now, -1 = unknown */
};

/* ZIP numbers are little endian, the 68k is big endian */
static unsigned long le16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned long le32(const unsigned char *p) {
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
	       ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}
/* The JAmiga index entry (see below) is big endian */
static unsigned long be16(const unsigned char *p) { return (p[0] << 8) | p[1]; }
static unsigned long be32(const unsigned char *p) {
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
	       ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

static unsigned int nameHash(const char *name) {
	unsigned int h = 0;
	while(*name) h = (h << 5) - h + (unsigned char)*name++;
	return h;
}

void ZipFreeIndex(struct ZipIndex *zip) {
	if(!zip) return;
	if(zip->file) zClose(zip->file);
	free(zip->fileName);
	free(zip->entries);
	free(zip->buckets);
	free(zip->names);
	free(zip->rbuf);
	free(zip);
}

unsigned long zipReads = 0, zipSeeks = 0, zipReadBytes = 0;	/* JAMIGAPROF statistics */

/* Reads len bytes at pos, skipping the Seek() when the file is there already */
static int readAt(struct ZipIndex *zip, long pos, void *buf, int len) {
	int got;
	zipReads++;
	zipReadBytes += len;
	if(zip->filePos != pos) {
		zipSeeks++;
		if(!zSeek(zip->file, pos)) { zip->filePos = -1; return -1; }
	}
	got = zRead(zip->file, buf, len);
	zip->filePos = got >= 0 ? pos + got : -1;
	return got;
}

/* Allocates entries and hash table for count entries */
static int allocEntries(struct ZipIndex *zip, int count) {
	unsigned int n = 16;
	while(n < (unsigned int)count) n <<= 1;
	zip->entries = malloc(sizeof(struct ZipEntry) * (count ? count : 1));
	zip->buckets = malloc(sizeof(int) * n);
	if(!zip->entries || !zip->buckets) return 0;
	memset(zip->buckets, 0xff, sizeof(int) * n);
	zip->bucketMask = n - 1;
	return 1;
}

static void hashEntries(struct ZipIndex *zip) {
	int i;
	for(i = 0; i < zip->count; i++) {
		unsigned int b = nameHash(zip->entries[i].name) & zip->bucketMask;
		zip->entries[i].next = zip->buckets[b];
		zip->buckets[b] = i;
	}
}

/*
 * The JAmiga index: ci/classpath.sh writes a stored entry named
 * JAMIGA.IDX as the very first entry of classes.zip, so the VM finds all
 * names and offsets with one read at the front of the file instead of
 * seeking to the central directory at the end (on FFS a Seek() to the
 * end of a 3 MB file walks its whole block list; with the 64 KB tail
 * search and the 120 KB central directory this took 2 s on an A1200).
 * Layout, big endian:
 *   "JIDX", version (4) = 1, ZIP file size (4), entry count (4), then per
 *   entry (sorted by name): local header offset (4), size (4), shared
 *   prefix length with the previous name (1), suffix length (1), suffix.
 * Version 2 has the name's hash (nameHash(), 4 bytes) after the size, so
 * the VM need not hash all 800 names at start-up (~0.1 s on an A1200).
 * The index is used only if the ZIP still has the size it was made for;
 * each read also checks the local header, so a changed ZIP falls back to
 * the central directory.
 */
#define ZIP_INDEX_NAME "JAMIGA.IDX"

static int openFrontIndex(struct ZipIndex *zip) {
	unsigned char *lh, *idx = NULL, *p, *end;
	int nameLen, extraLen, count, i, got;
	unsigned long idxSize, namesLen = 0, version;
	int hdr;
	long fileSize;
	char *namePtr, *prev = NULL;
	int prevLen = 0;

	got = readAt(zip, 0, zip->rbuf, ZIP_READ_AHEAD);
	if(got < 30) return 0;
	zip->rbufPos = 0;
	zip->rbufLen = got;
	lh = zip->rbuf;
	if(le32(lh) != 0x04034b50 || le16(lh + 8) != 0) return 0;
	nameLen = (int)le16(lh + 26);
	extraLen = (int)le16(lh + 28);
	if(nameLen != (int)strlen(ZIP_INDEX_NAME) || 30 + nameLen > got || memcmp(lh + 30, ZIP_INDEX_NAME, nameLen)) return 0;
	idxSize = le32(lh + 18);
	if(idxSize < 16) return 0;
	idx = malloc(idxSize);
	if(!idx) return 0;
	{
		long start = 30 + nameLen + extraLen;
		long inBuf = got - start;
		if(inBuf < 0) inBuf = 0;
		if(inBuf > (long)idxSize) inBuf = (long)idxSize;
		memcpy(idx, zip->rbuf + start, inBuf);
		if(inBuf < (long)idxSize &&
		   readAt(zip, start + inBuf, idx + inBuf, (int)(idxSize - inBuf)) != (int)(idxSize - inBuf)) goto fail;
	}
	version = be32(idx + 4);
	if(memcmp(idx, "JIDX", 4) || (version != 1 && version != 2)) goto fail;
	hdr = (version == 2) ? 14 : 10;	// bytes before the name suffix
	fileSize = zSizeQuick(zip->file);
	if(fileSize < 0 || (unsigned long)fileSize != be32(idx + 8)) goto fail;
	count = (int)be32(idx + 12);
	end = idx + idxSize;

	/* First pass: check the entries, size of all names */
	for(i = 0, p = idx + 16; i < count; i++) {
		if(p + hdr > end || p + hdr + p[hdr - 1] > end) goto fail;
		namesLen += p[hdr - 2] + p[hdr - 1] + 1;
		p += hdr + p[hdr - 1];
	}
	zip->names = malloc(namesLen ? namesLen : 1);
	if(!zip->names || !allocEntries(zip, count)) goto fail;
	namePtr = zip->names;
	for(i = 0, p = idx + 16; i < count; i++) {
		struct ZipEntry *e = &zip->entries[i];
		int shared = p[hdr - 2], suffix = p[hdr - 1];
		if(shared > prevLen) goto fail;
		if(shared) memcpy(namePtr, prev, shared);
		memcpy(namePtr + shared, p + hdr, suffix);
		namePtr[shared + suffix] = 0;
		e->name = prev = namePtr;
		prevLen = shared + suffix;
		e->localOffset = be32(p);
		e->size = e->compSize = be32(p + 4);
		e->method = 0;
		if(version == 2) {
			unsigned int b = be32(p + 8) & zip->bucketMask;
			e->next = zip->buckets[b];
			zip->buckets[b] = i;
		}
		namePtr += shared + suffix + 1;
		p += hdr + suffix;
	}
	zip->count = count;
	if(version == 1) hashEntries(zip);
	free(idx);
	return 1;

fail:
	free(idx);
	free(zip->names); zip->names = NULL;
	free(zip->entries); zip->entries = NULL;
	free(zip->buckets); zip->buckets = NULL;
	return 0;
}

/* Reads the index from the central directory at the end of the file */
static int openCentralDirectory(struct ZipIndex *zip) {
	ZFILE f = zip->file;
	long fileSize, tailPos;
	int tailLen, i, count;
	unsigned char *tail = NULL, *cd = NULL, *p, *eocd = NULL;
	unsigned long cdSize, cdOffset, namesLen = 0;
	char *namePtr;

	/* The end of central directory record is in the last 22+65535 bytes */
	fileSize = zSize(f);
	zip->filePos = -1;
	if(fileSize < 22) goto fail;
	tailLen = fileSize < 22 + 65535 ? (int)fileSize : 22 + 65535;
	tailPos = fileSize - tailLen;
	tail = malloc(tailLen);
	if(!tail || readAt(zip, tailPos, tail, tailLen) != tailLen) goto fail;
	for(p = tail + tailLen - 22; p >= tail; p--) {
		if(p[0] == 'P' && p[1] == 'K' && p[2] == 5 && p[3] == 6) { eocd = p; break; }
	}
	if(!eocd) goto fail;
	count = (int)le16(eocd + 10);
	cdSize = le32(eocd + 12);
	cdOffset = le32(eocd + 16);
	free(tail); tail = NULL;

	cd = malloc(cdSize);
	if(!cd || readAt(zip, cdOffset, cd, (int)cdSize) != (int)cdSize) goto fail;

	/* First pass: size of all names */
	for(i = 0, p = cd; i < count; i++) {
		if(p + 46 > cd + cdSize || le32(p) != 0x02014b50) goto fail;
		namesLen += le16(p + 28) + 1;
		p += 46 + le16(p + 28) + le16(p + 30) + le16(p + 32);
	}

	zip->names = malloc(namesLen ? namesLen : 1);
	if(!zip->names || !allocEntries(zip, count)) goto fail;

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
	hashEntries(zip);
	free(cd);
	return 1;

fail:
	free(tail);
	free(cd);
	free(zip->names); zip->names = NULL;
	free(zip->entries); zip->entries = NULL;
	free(zip->buckets); zip->buckets = NULL;
	return 0;
}

struct ZipIndex *ZipOpenIndex(const char *zipName) {
	struct ZipIndex *zip = calloc(1, sizeof(struct ZipIndex));

	if(!zip) return NULL;
	zip->fileName = malloc(strlen(zipName) + 1);
	zip->rbuf = malloc(ZIP_READ_AHEAD);
	if(!zip->fileName || !zip->rbuf) goto fail;
	strcpy(zip->fileName, zipName);
	zip->file = zOpen(zipName);
	if(!zip->file) goto fail;
	zip->filePos = 0;
	if(!openFrontIndex(zip) && !openCentralDirectory(zip)) goto fail;
	return zip;

fail:
	ZipFreeIndex(zip);
	return NULL;
}

static struct ZipEntry *findEntry(struct ZipIndex *zip, const char *entryName) {
	int i;
	if(!zip || !zip->buckets) return NULL;
	for(i = zip->buckets[nameHash(entryName) & zip->bucketMask]; i >= 0; i = zip->entries[i].next)
		if(!strcmp(zip->entries[i].name, entryName)) return &zip->entries[i];
	return NULL;
}

int ZipEntrySize(struct ZipIndex *zip, const char *entryName) {
	struct ZipEntry *e = findEntry(zip, entryName);
	if(!e) return -1;
	if(e->method != 0) return -2;
	return (int)e->size;
}

/*
 * Makes sure that the read-ahead buffer holds [pos, pos + len) as far as
 * it fits. Only a read that goes on from the buffer (start-up order, see
 * ci/class-order.txt) fills the whole buffer; any other reads just
 * what is needed. Reading ahead after a jump mostly fetched classes that
 * were never used, and every byte costs: on AROS the file system copies
 * block by block (an AWT start read 2.4 MB for 0.5 MB of classes).
 * Returns 0 on read errors.
 */
static int fillBuffer(struct ZipIndex *zip, long pos, int len) {
	int want, got;
	long end = zip->rbufPos + zip->rbufLen;

	if(pos >= zip->rbufPos && pos + len <= end) return 1;
	if(len > ZIP_READ_AHEAD) len = ZIP_READ_AHEAD;
	want = (pos >= zip->rbufPos && pos <= end) ? ZIP_READ_AHEAD : len;
	got = readAt(zip, pos, zip->rbuf, want);
	zip->rbufPos = pos;
	zip->rbufLen = got > 0 ? got : 0;
	return got >= len;
}

static int readEntry(struct ZipIndex *zip, struct ZipEntry *e, unsigned char *buf, int bufLen) {
	unsigned char *lh;
	long data, have;
	int nameLen = (int)strlen(e->name);

	/* local header + name + a little for the extra field, and the data */
	if(!fillBuffer(zip, (long)e->localOffset, 30 + nameLen + 64 + bufLen)) {
		if(zip->rbufLen < 30 + nameLen || zip->rbufPos != (long)e->localOffset) return -1;
	}
	lh = zip->rbuf + (e->localOffset - zip->rbufPos);
	/* The local header can have a different extra field than the central one */
	if(le32(lh) != 0x04034b50 || (int)le16(lh + 26) != nameLen || memcmp(lh + 30, e->name, nameLen)) return -1;
	data = (long)e->localOffset + 30 + nameLen + (long)le16(lh + 28);

	if(bufLen <= ZIP_READ_AHEAD && !fillBuffer(zip, data, bufLen)) return -1;
	/* copy what the buffer has, read the rest directly */
	have = 0;
	if(data >= zip->rbufPos && data < zip->rbufPos + zip->rbufLen) {
		have = zip->rbufPos + zip->rbufLen - data;
		if(have > bufLen) have = bufLen;
		memcpy(buf, zip->rbuf + (data - zip->rbufPos), have);
	}
	if(have < bufLen && readAt(zip, data + have, buf + have, (int)(bufLen - have)) != (int)(bufLen - have)) return -1;
	return bufLen;
}

int ZipReadEntry(struct ZipIndex *zip, const char *entryName, unsigned char *buf, int bufLen) {
	struct ZipEntry *e = findEntry(zip, entryName);
	int got;

	if(!e || e->method != 0 || !zip->file) return 0;
	if(bufLen > (int)e->size) bufLen = (int)e->size;
	got = readEntry(zip, e, buf, bufLen);
	if(got < 0) {
		/* The index does not match the ZIP (changed after it was made):
		   use the central directory from now on */
		free(zip->names); zip->names = NULL;
		free(zip->entries); zip->entries = NULL;
		free(zip->buckets); zip->buckets = NULL;
		zip->count = 0;
		zip->rbufLen = 0;
		if(!openCentralDirectory(zip)) return 0;
		e = findEntry(zip, entryName);
		if(!e || e->method != 0) return 0;
		if(bufLen > (int)e->size) bufLen = (int)e->size;
		got = readEntry(zip, e, buf, bufLen);
	}
	return got < 0 ? 0 : got;
}

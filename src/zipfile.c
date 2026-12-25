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
#include "inflate.h"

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

/*
 * What the VM keeps of each entry, sorted by the hash of the name. The names
 * themselves (110 KB for the class libraries with Swing) are not kept: the
 * local header in the ZIP has the name, too, and is read with the data anyway.
 */
struct ZipEntry {
	unsigned long hash;		/* nameHash() */
	unsigned long localOffset;	/* offset of the local file header */
	unsigned long size;		/* uncompressed size, | ZIP_DEFLATED */
};

#define ZIP_DEFLATED 0x80000000UL
#define ZIP_UNSUPPORTED 0xFFFFFFFFUL	/* size: encrypted, or another compression */

/*
 * Class files are read through a buffer: classes.zip stores the classes
 * in the order the VM loads them at start-up, so one Read() fetches the
 * next few classes. Before, every class cost a Seek() and three Read()
 * calls.
 */
#define ZIP_READ_AHEAD 32768
#define ZIP_READ_FIRST 4096

struct ZipIndex {
	char *fileName;
	ZFILE file;		/* kept open: opening a file per class is slow on FFS */
	int count;
	struct ZipEntry *entries;
	unsigned char *rbuf;	/* read-ahead buffer */
	long rbufPos;		/* file offset of rbuf[0] */
	int rbufLen;		/* valid bytes in rbuf */
	int ahead;		/* the last read-ahead, see fillBuffer() */
	int moreLen;		/* see moreInput() */
	long filePos;		/* where the file stands now, -1 = unknown */
};

/* ZIP numbers are little endian, the 68k is big endian */
static unsigned long le16(const unsigned char *p) { return p[0] | (p[1] << 8); }
static unsigned long le32(const unsigned char *p) {
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
	       ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}
/* The JAmiga index entry (see below) is big endian */
static unsigned long be32(const unsigned char *p) {
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
	       ((unsigned long)p[2] << 8) | (unsigned long)p[3];
}

static unsigned long nameHash(const unsigned char *name, int length) {
	unsigned long h = 0;
	while(length-- > 0) h = (h << 5) - h + *name++;
	return h;
}

void ZipFreeIndex(struct ZipIndex *zip) {
	if(!zip) return;
	if(zip->file) zClose(zip->file);
	free(zip->fileName);
	free(zip->entries);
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

/*
 * The JAmiga index: ci/classpath.sh writes a stored entry named
 * JAMIGA.IDX as the very first entry of classes.zip, so the VM finds all
 * entries with one read at the front of the file instead of
 * seeking to the central directory at the end (on FFS a Seek() to the
 * end of a 3 MB file walks its whole block list; with the 64 KB tail
 * search and the 120 KB central directory this took 2 s on an A1200).
 * Layout, big endian:
 *   "JIDX", version (4) = 3, ZIP file size (4), entry count (4), then per
 *   entry (sorted by hash) the three longs of struct ZipEntry.
 * The index is used only if the ZIP still has the size it was made for;
 * each read also checks the local header, so a changed ZIP falls back to
 * the central directory.
 */
#define ZIP_INDEX_NAME "JAMIGA.IDX"
#define ZIP_INDEX_VERSION 3
#define ZIP_INDEX_HEADER 16

static int openFrontIndex(struct ZipIndex *zip) {
	unsigned char *lh, *idx;
	int nameLen, got, i;
	long start, fileSize;
	unsigned long count, bytes, inBuf;

	got = readAt(zip, 0, zip->rbuf, ZIP_READ_AHEAD);
	if(got < 30) return 0;
	zip->rbufPos = 0;
	zip->rbufLen = got;
	lh = zip->rbuf;
	if(le32(lh) != 0x04034b50 || le16(lh + 8) != 0) return 0;
	nameLen = (int)le16(lh + 26);
	if(nameLen != (int)strlen(ZIP_INDEX_NAME) || 30 + nameLen > got || memcmp(lh + 30, ZIP_INDEX_NAME, nameLen)) return 0;
	start = 30 + nameLen + (long)le16(lh + 28);
	idx = zip->rbuf + start;
	if(start + ZIP_INDEX_HEADER > got || memcmp(idx, "JIDX", 4) || be32(idx + 4) != ZIP_INDEX_VERSION) return 0;
	fileSize = zSizeQuick(zip->file);
	if(fileSize < 0 || (unsigned long)fileSize != be32(idx + 8)) return 0;
	count = be32(idx + 12);
	bytes = count * sizeof(struct ZipEntry);
	if(sizeof(struct ZipEntry) != 12 || count > (unsigned long)fileSize / 12 || le32(lh + 18) != ZIP_INDEX_HEADER + bytes) return 0;

	/* The rest is the table itself */
	zip->entries = malloc(bytes ? bytes : 1);
	if(!zip->entries) return 0;
	start += ZIP_INDEX_HEADER;
	inBuf = got - start;
	if(inBuf > bytes) inBuf = bytes;
	memcpy(zip->entries, zip->rbuf + start, inBuf);
	if(inBuf < bytes && readAt(zip, start + inBuf, (char *)zip->entries + inBuf, (int)(bytes - inBuf)) != (int)(bytes - inBuf)) {
		free(zip->entries);
		zip->entries = NULL;
		return 0;
	}
#if (JA_TARGETOS == JA_LINUX) || (JA_TARGETOS == JA_MACOSX)
	/* (all others are big endian) */
	for(i = 0; i < (int)(count * 3); i++) {
		unsigned long *v = &zip->entries[0].hash + i;
		*v = be32((unsigned char *)v);
	}
#else
	(void)i;
#endif
	zip->count = (int)count;
	return 1;
}

static int compareEntries(const void *a, const void *b) {
	unsigned long x = ((const struct ZipEntry *)a)->hash, y = ((const struct ZipEntry *)b)->hash;
	return x < y ? -1 : x > y;
}

/* Reads the index from the central directory at the end of the file */
static int openCentralDirectory(struct ZipIndex *zip) {
	ZFILE f = zip->file;
	long fileSize, tailPos;
	int tailLen, want, i, count;
	unsigned char *tail = NULL, *cd = NULL, *p, *eocd = NULL;
	unsigned long cdSize, cdOffset;

	/* The end of central directory record is in the last 22+65535 bytes,
	   without a comment (nearly always) in the last 22 */
	fileSize = zSize(f);
	zip->filePos = -1;
	if(fileSize < 22) goto fail;
	for(want = 512; !eocd; want = 22 + 65535) {
		tailLen = fileSize < want ? (int)fileSize : want;
		tailPos = fileSize - tailLen;
		tail = malloc(tailLen);
		if(!tail || readAt(zip, tailPos, tail, tailLen) != tailLen) goto fail;
		for(p = tail + tailLen - 22; p >= tail; p--) {
			if(p[0] == 'P' && p[1] == 'K' && p[2] == 5 && p[3] == 6) { eocd = p; break; }
		}
		if(eocd) break;
		if(want > 512 || tailPos == 0) goto fail;
		free(tail); tail = NULL;
	}
	count = (int)le16(eocd + 10);
	cdSize = le32(eocd + 12);
	cdOffset = le32(eocd + 16);
	free(tail); tail = NULL;

	if(cdSize > (unsigned long)fileSize) goto fail;
	cd = malloc(cdSize ? cdSize : 1);
	if(!cd || readAt(zip, cdOffset, cd, (int)cdSize) != (int)cdSize) goto fail;

	zip->entries = malloc(sizeof(struct ZipEntry) * (count ? count : 1));
	if(!zip->entries) goto fail;
	for(i = 0, p = cd; i < count; i++) {
		struct ZipEntry *e = &zip->entries[i];
		if(p + 46 > cd + cdSize || le32(p) != 0x02014b50) goto fail;
		if(p + 46 + le16(p + 28) > cd + cdSize || le32(p + 42) >= (unsigned long)fileSize) goto fail;
		e->hash = nameHash(p + 46, (int)le16(p + 28));
		e->size = le32(p + 24);
		if((e->size & ZIP_DEFLATED) || (le16(p + 8) & 1)) e->size = ZIP_UNSUPPORTED;
		else if(le16(p + 10) == 8) e->size |= ZIP_DEFLATED;
		else if(le16(p + 10) != 0) e->size = ZIP_UNSUPPORTED;
		e->localOffset = le32(p + 42);
		p += 46 + le16(p + 28) + le16(p + 30) + le16(p + 32);
	}
	qsort(zip->entries, count, sizeof(struct ZipEntry), compareEntries);
	zip->count = count;
	free(cd);
	return 1;

fail:
	free(tail);
	free(cd);
	free(zip->entries); zip->entries = NULL;
	zip->count = 0;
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
	zip->ahead = ZIP_READ_AHEAD;
	if(!openFrontIndex(zip) && !openCentralDirectory(zip)) goto fail;
	return zip;

fail:
	ZipFreeIndex(zip);
	return NULL;
}

/*
 * Makes sure that the read-ahead buffer holds [pos, pos + len) as far as
 * it fits. Only a read that goes on from the buffer (start-up order, see
 * ci/class-order.txt) reads more, twice as much each time up to the whole
 * buffer; any other reads just what is needed. Reading ahead after a jump
 * mostly fetched classes that were never used, and every byte costs: on AROS
 * the file system copies block by block (an AWT start read 2.4 MB for 0.5 MB
 * of classes, a Swing start 3.3 MB for 1.4 MB).
 * Returns 0 on read errors.
 */
static int fillBuffer(struct ZipIndex *zip, long pos, int len) {
	int want, got;
	long end = zip->rbufPos + zip->rbufLen;

	if(pos >= zip->rbufPos && pos + len <= end) return 1;
	if(len > ZIP_READ_AHEAD) len = ZIP_READ_AHEAD;
	want = len;
	if(pos >= zip->rbufPos && pos <= end) {
		zip->ahead = zip->ahead ? zip->ahead * 2 : ZIP_READ_FIRST;
		if(zip->ahead > ZIP_READ_AHEAD) zip->ahead = ZIP_READ_AHEAD;
		if(want < zip->ahead) want = zip->ahead;
	}
	else zip->ahead = 0;
	got = readAt(zip, pos, zip->rbuf, want);
	zip->rbufPos = pos;
	zip->rbufLen = got > 0 ? got : 0;
	return got >= len;
}

/*
 * How many bytes of data to read at first. The compressed size is not in the
 * index (JAMIGA.IDX has no room for it), and often not in the local header
 * either: the jar tool writes it behind the data. Classes shrink to about
 * half; if there is more, moreInput() reads it.
 */
static int firstRead(const struct ZipEntry *e) {
	if(e->size == ZIP_UNSUPPORTED) return 0;
	if(e->size & ZIP_DEFLATED) return (int)((e->size & ~ZIP_DEFLATED) >> 1) + 128;
	return (int)e->size;
}

/*
 * Checks the local header of an entry; the buffer then holds it and as much
 * of the data as fits. Returns the position of the data in the file, 0 if the
 * entry has another name with the same hash, or -1 if the index does not
 * match the ZIP (changed after the index was made).
 */
static long checkEntry(struct ZipIndex *zip, struct ZipEntry *e, const char *name, int nameLen) {
	unsigned char *lh;
	long pos = (long)e->localOffset;
	int len = 30 + nameLen, n;

	/* local header + name + a little for the extra field, and the data */
	if(!fillBuffer(zip, pos, len + 64 + firstRead(e)) &&
	   (pos < zip->rbufPos || pos + len > zip->rbufPos + zip->rbufLen)) return -1;
	lh = zip->rbuf + (pos - zip->rbufPos);
	if(le32(lh) != 0x04034b50) return -1;
	n = (int)le16(lh + 26);
	if(n == nameLen && !memcmp(lh + 30, name, nameLen))
		/* The local header can have a different extra field than the central one */
		return pos + len + (long)le16(lh + 28);
	if(pos + 30 + n <= zip->rbufPos + zip->rbufLen && nameHash(lh + 30, n) != e->hash) return -1;
	return 0;
}

/* Finds an entry and the position of its data; NULL if there is none */
static struct ZipEntry *findEntry(struct ZipIndex *zip, const char *name, long *data) {
	int nameLen = (int)strlen(name), low, high, middle, stale, tries;
	unsigned long hash = nameHash((const unsigned char *)name, nameLen);

	if(!zip || !zip->file) return NULL;
	for(tries = 0; tries < 2; tries++) {
		stale = 0;
		low = 0;
		high = zip->count;
		while(low < high) {
			middle = (low + high) >> 1;
			if(zip->entries[middle].hash < hash) low = middle + 1;
			else high = middle;
		}
		for(; low < zip->count && zip->entries[low].hash == hash && !stale; low++) {
			*data = checkEntry(zip, &zip->entries[low], name, nameLen);
			if(*data > 0) return &zip->entries[low];
			stale = *data < 0;
		}
		if(!stale) return NULL;
		/* use the central directory from now on */
		free(zip->entries);
		zip->entries = NULL;
		zip->count = 0;
		zip->rbufLen = 0;
		if(!openCentralDirectory(zip)) return NULL;
	}
	return NULL;
}

int ZipEntrySize(struct ZipIndex *zip, const char *entryName) {
	long data;
	struct ZipEntry *e = findEntry(zip, entryName, &data);
	if(!e) return -1;
	if(e->size == ZIP_UNSUPPORTED) return -2;
	return (int)(e->size & ~ZIP_DEFLATED);
}

/* The compressed data goes on behind the read-ahead buffer (see Inflate()) */
#define ZIP_READ_MORE 1024
static int moreInput(struct InflateInput *in) {
	struct ZipIndex *zip = (struct ZipIndex *)in->user;
	long pos = zip->rbufPos + zip->rbufLen;
	int got = readAt(zip, pos, zip->rbuf, zip->moreLen);

	zip->rbufPos = pos;
	zip->rbufLen = got > 0 ? got : 0;
	in->p = zip->rbuf;
	in->end = zip->rbuf + zip->rbufLen;
	return zip->rbufLen > 0;
}

/* Unpacks a deflated entry straight from the read-ahead buffer */
static int readDeflated(struct ZipIndex *zip, struct ZipEntry *e, long data, unsigned char *buf, int bufLen) {
	struct InflateInput in;

	/* The extra field of the local header can reach beyond the buffer */
	if(data >= zip->rbufPos + zip->rbufLen && !fillBuffer(zip, data, 1)) return 0;
	in.p = zip->rbuf + (data - zip->rbufPos);
	in.end = zip->rbuf + zip->rbufLen;
	in.more = moreInput;
	in.user = zip;
	/* a quarter of what firstRead() took */
	zip->moreLen = firstRead(e) >> 2;
	if(zip->moreLen < ZIP_READ_MORE) zip->moreLen = ZIP_READ_MORE;
	if(zip->moreLen > ZIP_READ_AHEAD) zip->moreLen = ZIP_READ_AHEAD;
	return Inflate(&in, buf, bufLen) == bufLen ? bufLen : 0;
}

int ZipReadEntry(struct ZipIndex *zip, const char *entryName, unsigned char *buf, int bufLen) {
	long data, have;
	struct ZipEntry *e = findEntry(zip, entryName, &data);

	if(!e || e->size == ZIP_UNSUPPORTED) return 0;
	if(bufLen > (int)(e->size & ~ZIP_DEFLATED)) bufLen = (int)(e->size & ~ZIP_DEFLATED);
	if(e->size & ZIP_DEFLATED) return readDeflated(zip, e, data, buf, bufLen);
	if(bufLen <= ZIP_READ_AHEAD && !fillBuffer(zip, data, bufLen)) return 0;
	/* copy what the buffer has, read the rest directly */
	have = 0;
	if(data >= zip->rbufPos && data < zip->rbufPos + zip->rbufLen) {
		have = zip->rbufPos + zip->rbufLen - data;
		if(have > bufLen) have = bufLen;
		memcpy(buf, zip->rbuf + (data - zip->rbufPos), have);
	}
	if(have < bufLen && readAt(zip, data + have, buf + have, (int)(bufLen - have)) != (int)(bufLen - have)) return 0;
	return bufLen;
}

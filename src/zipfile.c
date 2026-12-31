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
#ifdef JAMIGA_JDK17
#include "../java17/image.h"
#endif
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
 * Class files are read through buffers. classes.zip, swing.zip and extra.zip
 * have the classes that programs load at start-up in front, in the order in
 * which they do it (ci/class-order.txt); there each read fetches a whole
 * buffer. That order is never quite right: threads load at the same time, and
 * each program needs other classes. So there are up to three streams, each
 * with its own file handle and buffer, and the one goes on that has the
 * shortest way forwards. A step backwards is what costs on FFS: the file
 * system follows the list of blocks from the start of the file again (60 ms
 * on average in swing.zip with AROS on an A1200, a third of the time in
 * which a Swing program started).
 */
#define ZIP_STREAMS 3
#define ZIP_BUFFER 16384
#define ZIP_READ_FIRST 4096	/* read-ahead at other places, see fillBuffer() */
#define ZIP_BLOCK 512		/* whole blocks go straight to the buffer */

struct ZipStream {
	ZFILE file;		/* kept open: opening a file per class is slow on FFS */
	long filePos;		/* where the file stands now, -1 = unknown */
	unsigned char *buf;	/* read-ahead buffer */
	long pos;		/* file offset of buf[0] */
	int len;		/* valid bytes in buf */
	int ahead;		/* the last read-ahead, see fillBuffer() */
	unsigned long used;	/* larger = later */
};

struct ZipIndex {
	char *fileName;
	int count;
	struct ZipEntry *entries;
	long orderedEnd;	/* up to here the entries are in the order of loading */
	struct ZipStream streams[ZIP_STREAMS];
	int streamCount;
	unsigned long clock;	/* for used */
	struct ZipStream *s;	/* the one that fillBuffer() took */
	int moreLen;		/* see moreInput() */
#ifdef JAMIGA_JDK17
	struct ModuleImage *image;	/* it is lib/modules, not a ZIP file */
#endif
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
	int i;
	if(!zip) return;
	for(i = 0; i < zip->streamCount; i++) {
		zClose(zip->streams[i].file);
		free(zip->streams[i].buf);
	}
#ifdef JAMIGA_JDK17
	ImageFree(zip->image);
#endif
	free(zip->fileName);
	free(zip->entries);
	free(zip);
}

unsigned long zipReads = 0, zipSeeks = 0, zipReadBytes = 0;	/* JAMIGAPROF statistics */

/* Opens the file once more. Returns 0 if that is not possible */
static int addStream(struct ZipIndex *zip) {
	struct ZipStream *s = &zip->streams[zip->streamCount];

	if(zip->streamCount == ZIP_STREAMS) return 0;
	s->buf = malloc(ZIP_BUFFER);
	if(!s->buf) return 0;
	s->file = zOpen(zip->fileName);
	if(!s->file) {
		free(s->buf);
		return 0;
	}
	s->filePos = 0;
	s->pos = 0;
	s->len = 0;
	s->ahead = 0;
	zip->streamCount++;
	zip->s = s;
	return 1;
}

/* Reads len bytes at pos, skipping the Seek() when the file is there already */
static int readAt(struct ZipStream *s, long pos, void *buf, int len) {
	int got;
	zipReads++;
	zipReadBytes += len;
	if(s->filePos != pos) {
		zipSeeks++;
		if(!zSeek(s->file, pos)) { s->filePos = -1; return -1; }
	}
	got = zRead(s->file, buf, len);
	s->filePos = got >= 0 ? pos + got : -1;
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
 *   "JIDX", version (4) = 4, ZIP file size (4), entry count (4), end of the
 *   entries that are in the order of loading (4), then per entry (sorted by
 *   hash) the three longs of struct ZipEntry.
 * The index is used only if the ZIP still has the size it was made for;
 * each read also checks the local header, so a changed ZIP falls back to
 * the central directory.
 */
#define ZIP_INDEX_NAME "JAMIGA.IDX"
#define ZIP_INDEX_VERSION 4
#define ZIP_INDEX_HEADER 20

static int openFrontIndex(struct ZipIndex *zip) {
	struct ZipStream *s = zip->s;
	unsigned char *lh, *idx;
	int nameLen, got, i;
	long start, fileSize;
	unsigned long count, bytes, inBuf;

	got = readAt(s, 0, s->buf, ZIP_BUFFER);
	if(got < 30) return 0;
	s->pos = 0;
	s->len = got;
	lh = s->buf;
	if(le32(lh) != 0x04034b50 || le16(lh + 8) != 0) return 0;
	nameLen = (int)le16(lh + 26);
	if(nameLen != (int)strlen(ZIP_INDEX_NAME) || 30 + nameLen > got || memcmp(lh + 30, ZIP_INDEX_NAME, nameLen)) return 0;
	start = 30 + nameLen + (long)le16(lh + 28);
	idx = s->buf + start;
	if(start + ZIP_INDEX_HEADER > got || memcmp(idx, "JIDX", 4) || be32(idx + 4) != ZIP_INDEX_VERSION) return 0;
	fileSize = zSizeQuick(s->file);
	if(fileSize < 0 || (unsigned long)fileSize != be32(idx + 8)) return 0;
	count = be32(idx + 12);
	zip->orderedEnd = (long)be32(idx + 16);
	bytes = count * sizeof(struct ZipEntry);
	if(sizeof(struct ZipEntry) != 12 || count > (unsigned long)fileSize / 12 || le32(lh + 18) != ZIP_INDEX_HEADER + bytes) return 0;

	/* The rest is the table itself */
	zip->entries = malloc(bytes ? bytes : 1);
	if(!zip->entries) return 0;
	start += ZIP_INDEX_HEADER;
	inBuf = got - start;
	if(inBuf > bytes) inBuf = bytes;
	memcpy(zip->entries, s->buf + start, inBuf);
	if(inBuf < bytes && readAt(s, start + inBuf, (char *)zip->entries + inBuf, (int)(bytes - inBuf)) != (int)(bytes - inBuf)) {
		free(zip->entries);
		zip->entries = NULL;
		zip->orderedEnd = 0;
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
	struct ZipStream *s = zip->s;
	long fileSize, tailPos;
	int tailLen, want, i, count;
	unsigned char *tail = NULL, *cd = NULL, *p, *eocd = NULL;
	unsigned long cdSize, cdOffset;

	/* The end of central directory record is in the last 22+65535 bytes,
	   without a comment (nearly always) in the last 22 */
	fileSize = zSize(s->file);
	s->filePos = -1;
	zip->orderedEnd = 0;
	if(fileSize < 22) goto fail;
	for(want = 512; !eocd; want = 22 + 65535) {
		tailLen = fileSize < want ? (int)fileSize : want;
		tailPos = fileSize - tailLen;
		tail = malloc(tailLen);
		if(!tail || readAt(s, tailPos, tail, tailLen) != tailLen) goto fail;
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
	if(!cd || readAt(s, cdOffset, cd, (int)cdSize) != (int)cdSize) goto fail;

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
	if(!zip->fileName) goto fail;
	strcpy(zip->fileName, zipName);
#ifdef JAMIGA_JDK17
	zip->image = ImageOpen(zipName);
	if(zip->image) return zip;
#endif
	if(!addStream(zip)) goto fail;
	if(!openFrontIndex(zip) && !openCentralDirectory(zip)) goto fail;
	return zip;

fail:
	ZipFreeIndex(zip);
	return NULL;
}

/*
 * Makes sure that a buffer (zip->s) holds [pos, pos + len) as far as it fits.
 * Among the classes in the order of loading a read fills the buffer.
 * Elsewhere only a read that goes on from the buffer reads more, twice as
 * much each time; any other reads just what is needed, as the neighbours are
 * mostly classes that are never used.
 * Returns 0 on read errors.
 */
static int fillBuffer(struct ZipIndex *zip, long pos, int len) {
	struct ZipStream *s, *best = NULL, *oldest = NULL;
	int i, want, got, keep = 0;
	long start;

	for(i = 0; i < zip->streamCount; i++) {
		s = &zip->streams[i];
		if(pos >= s->pos && pos + len <= s->pos + s->len) {
			zip->s = s;
			s->used = ++zip->clock;
			return 1;
		}
		if(s->filePos >= 0 && s->filePos <= pos + len && (!best || s->filePos > best->filePos)) best = s;
		if(!oldest || s->used < oldest->used) oldest = s;
	}
	/* The nearest one in front of it (it can have the first part already) */
	if(best && (best->filePos > pos && (pos < best->pos || pos >= best->pos + best->len))) best = NULL;
	if(best) s = best;
	else if(addStream(zip)) s = zip->s;
	else s = oldest;
	zip->s = s;
	s->used = ++zip->clock;

	start = pos & ~(long)(ZIP_BLOCK - 1);
	if(pos + len > start + ZIP_BUFFER) {
		/* does not fit from the start of the block */
		start = pos;
		if(len > ZIP_BUFFER) len = ZIP_BUFFER;
	}
	if(pos >= s->pos && pos <= s->pos + s->len && s->filePos == s->pos + s->len) {
		s->ahead = s->ahead ? s->ahead * 2 : ZIP_READ_FIRST;
		if(s->ahead > ZIP_BUFFER) s->ahead = ZIP_BUFFER;
		/* The first part is in the buffer: go on behind it */
		if(start < s->pos) start = s->pos;
		keep = (int)(s->pos + s->len - start);
		if(keep < 0) keep = 0;
		if(keep) memmove(s->buf, s->buf + (start - s->pos), keep);
	}
	else s->ahead = 0;
	want = (int)(((pos + len - start) + ZIP_BLOCK - 1) & ~(ZIP_BLOCK - 1));
	if(want < s->ahead) want = s->ahead;
	if(pos < zip->orderedEnd || want > ZIP_BUFFER) want = ZIP_BUFFER;
	got = want > keep ? readAt(s, start + keep, s->buf + keep, want - keep) : 0;
	s->pos = start;
	s->len = keep + (got > 0 ? got : 0);
	return s->pos + s->len >= pos + len;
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
	   (pos < zip->s->pos || pos + len > zip->s->pos + zip->s->len)) return -1;
	lh = zip->s->buf + (pos - zip->s->pos);
	if(le32(lh) != 0x04034b50) return -1;
	n = (int)le16(lh + 26);
	if(n == nameLen && !memcmp(lh + 30, name, nameLen))
		/* The local header can have a different extra field than the central one */
		return pos + len + (long)le16(lh + 28);
	if(pos + 30 + n <= zip->s->pos + zip->s->len && nameHash(lh + 30, n) != e->hash) return -1;
	return 0;
}

/* Finds an entry and the position of its data; NULL if there is none */
static struct ZipEntry *findEntry(struct ZipIndex *zip, const char *name, long *data) {
	int nameLen = (int)strlen(name), low, high, middle, stale, tries, i;
	unsigned long hash = nameHash((const unsigned char *)name, nameLen);

	if(!zip) return NULL;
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
		for(i = 0; i < zip->streamCount; i++) zip->streams[i].len = 0;
		if(!openCentralDirectory(zip)) return NULL;
	}
	return NULL;
}

int ZipEntrySize(struct ZipIndex *zip, const char *entryName) {
	long data;
	struct ZipEntry *e;
#ifdef JAMIGA_JDK17
	if(zip->image) return ImageEntrySize(zip->image, entryName);
#endif
	e = findEntry(zip, entryName, &data);
	if(!e) return -1;
	if(e->size == ZIP_UNSUPPORTED) return -2;
	return (int)(e->size & ~ZIP_DEFLATED);
}

/* The compressed data goes on behind the read-ahead buffer (see Inflate()) */
#define ZIP_READ_MORE 1024
static int moreInput(struct InflateInput *in) {
	struct ZipIndex *zip = (struct ZipIndex *)in->user;
	struct ZipStream *s = zip->s;
	long pos = s->pos + s->len;
	int got = readAt(s, pos, s->buf, zip->moreLen);

	s->pos = pos;
	s->len = got > 0 ? got : 0;
	in->p = s->buf;
	in->end = s->buf + s->len;
	return s->len > 0;
}

/* Unpacks a deflated entry straight from the read-ahead buffer */
static int readDeflated(struct ZipIndex *zip, struct ZipEntry *e, long data, unsigned char *buf, int bufLen) {
	struct InflateInput in;
	struct ZipStream *s;

	/* The extra field of the local header can reach beyond the buffer */
	if(data >= zip->s->pos + zip->s->len && !fillBuffer(zip, data, 1)) return 0;
	s = zip->s;
	in.p = s->buf + (data - s->pos);
	in.end = s->buf + s->len;
	in.more = moreInput;
	in.user = zip;
	/* a quarter of what firstRead() took */
	zip->moreLen = firstRead(e) >> 2;
	if(zip->moreLen < ZIP_READ_MORE) zip->moreLen = ZIP_READ_MORE;
	if(zip->moreLen > ZIP_BUFFER) zip->moreLen = ZIP_BUFFER;
	return Inflate(&in, buf, bufLen) == bufLen ? bufLen : 0;
}

int ZipReadEntry(struct ZipIndex *zip, const char *entryName, unsigned char *buf, int bufLen) {
	long data, have;
	struct ZipEntry *e;
	struct ZipStream *s;

#ifdef JAMIGA_JDK17
	if(zip->image) return ImageReadEntry(zip->image, entryName, buf, bufLen);
#endif
	e = findEntry(zip, entryName, &data);

	if(!e || e->size == ZIP_UNSUPPORTED) return 0;
	if(bufLen > (int)(e->size & ~ZIP_DEFLATED)) bufLen = (int)(e->size & ~ZIP_DEFLATED);
	if(e->size & ZIP_DEFLATED) return readDeflated(zip, e, data, buf, bufLen);
	if(bufLen <= ZIP_BUFFER && !fillBuffer(zip, data, bufLen)) return 0;
	s = zip->s;
	/* copy what the buffer has, read the rest directly */
	have = 0;
	if(data >= s->pos && data < s->pos + s->len) {
		have = s->pos + s->len - data;
		if(have > bufLen) have = bufLen;
		memcpy(buf, s->buf + (data - s->pos), have);
	}
	if(have < bufLen && readAt(s, data + have, buf + have, (int)(bufLen - have)) != (int)(bufLen - have)) return 0;
	return bufLen;
}

/* (signed JARs have long ones, but the main attributes come first) */
#define MANIFEST_NAME "META-INF/MANIFEST.MF"
#define MANIFEST_MAX 32768

static int sameLetter(char a, char b) {
	if(a >= 'A' && a <= 'Z') a += 32;
	if(b >= 'A' && b <= 'Z') b += 32;
	return a == b;
}

char *ZipManifestValue(struct ZipIndex *zip, const char *name) {
	int len = ZipEntrySize(zip, MANIFEST_NAME), i;
	char *buf, *p, *q, *value = NULL;

	if(len <= 0) return NULL;
	if(len > MANIFEST_MAX) len = MANIFEST_MAX;
	buf = malloc(len + 1);
	if(!buf) return NULL;
	if(ZipReadEntry(zip, MANIFEST_NAME, (unsigned char *)buf, len) == len) {
		buf[len] = 0;
		/* line by line, up to the empty line behind the main attributes */
		for(p = buf; *p && *p != '\r' && *p != '\n'; ) {
			for(i = 0; name[i] && sameLetter(p[i], name[i]); i++) ;
			if(!name[i] && p[i] == ':') {
				value = q = buf;	/* (moved to the front) */
				p += i + 1;
				if(*p == ' ') p++;
				for(;;) {
					while(*p && *p != '\r' && *p != '\n') *q++ = *p++;
					if(*p == '\r') p++;
					if(*p == '\n') p++;
					if(*p != ' ') break;
					p++;	/* the line goes on */
				}
				while(q > value && q[-1] == ' ') q--;
				*q = 0;
				break;
			}
			while(*p && *p != '\r' && *p != '\n') p++;
			if(*p == '\r') p++;
			if(*p == '\n') p++;
		}
	}
	if(!value || !*value) {
		free(buf);
		return NULL;
	}
	return value;
}

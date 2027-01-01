/*
 * File:    java17/image.c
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
 * lib/modules, the file with all modules of a Java class library (the JDK
 * calls it jimage). An index is at the front: a hash table, the places of the
 * entries and their names. It stays in memory, the entries are read when they
 * are needed. The file has to be made for a computer with big endian numbers
 * (jlink --endian big).
 */

#include "java17.h"
#include "image.h"
#include <proto/dos.h>
#include <stdlib.h>
#include <string.h>

#define IMAGE_MAGIC 0xCAFEDADAUL
#define HASH_START 0x01000193UL

struct ImageHeader {
	unsigned long magic, version, flags, entries, tableLength, locationsSize, stringsSize;
};

/* The numbers that describe an entry; the first four are places in the names */
enum { AT_END, AT_MODULE, AT_PARENT, AT_BASE, AT_EXTENSION, AT_OFFSET, AT_COMPRESSED, AT_SIZE, AT_COUNT };

#define PACKAGES 64	/* (a power of two) */
#define PIECE 32768L	/* (too) */
#define MIN_PIECES 8
#define MAX_PIECES 512

struct ModuleImage {
	BPTR file;
	long contents;		/* where the index ends */
	unsigned long tableLength, locationsSize, stringsSize;
	const long *redirect;
	const unsigned long *offsets;
	const unsigned char *locations;
	const char *strings;
	struct { char *name; const char *module; } packages[PACKAGES];	/* those used last */
	void *index;
	struct Piece { char *data; long used; } *pieces;	/* of the file, by their place */
	long places;		/* so many are in this array */
	long kept, limit;	/* that many pieces are in memory, and at most */
	short ring[MAX_PIECES];	/* the places of those in memory */
	long hand;
	long position;		/* of the file, behind the index */
};

/* The modules that a class loader written in Java loads (the platform class
   loader of the JDK); the VM must not find their classes itself */
static const char *const otherModules[] = {
	"java.compiler", "java.net.http", "java.scripting", "java.security.jgss", "java.smartcardio", "java.sql",
	"java.sql.rowset", "java.transaction.xa", "java.xml.crypto", "jdk.accessibility", "jdk.charsets",
	"jdk.crypto.cryptoki", "jdk.crypto.ec", "jdk.dynalink", "jdk.httpserver", "jdk.jsobject", "jdk.localedata",
	"jdk.naming.dns", "jdk.security.auth", "jdk.security.jgss", "jdk.xml.dom", "jdk.zipfs", NULL
};

/* With -DIMAGE_LIST the names of all entries that are read go into this file,
   see java17/order.txt */
#ifdef IMAGE_LIST
static BPTR list;
#endif

struct ModuleImage *ImageOpen(const char *fileName) {
	struct ImageHeader header;
	struct ModuleImage *image = calloc(1, sizeof(struct ModuleImage));
	long size;
	char *p;

	if(!image) return NULL;
	image->file = Open((STRPTR)fileName, MODE_OLDFILE);
	if(!image->file) goto fail;
	if(Read(image->file, &header, sizeof(header)) != sizeof(header) || header.magic != IMAGE_MAGIC) goto fail;
	if(!header.tableLength || header.tableLength > 0x100000 || header.locationsSize > 0x4000000 || header.stringsSize > 0x4000000) goto fail;
	size = header.tableLength * 8 + header.locationsSize + header.stringsSize;
	image->index = p = malloc(size);
	if(!p || Read(image->file, p, size) != size) goto fail;
	image->contents = sizeof(header) + size;
	image->position = -1;
	image->tableLength = header.tableLength;
	image->locationsSize = header.locationsSize;
	image->stringsSize = header.stringsSize;
	image->redirect = (const long *)p;
	image->offsets = (const unsigned long *)(p + header.tableLength * 4);
	image->locations = (const unsigned char *)p + header.tableLength * 8;
	image->strings = p + header.tableLength * 8 + header.locationsSize;
#ifdef IMAGE_LIST
	list = Open((STRPTR)IMAGE_LIST, MODE_NEWFILE);
#endif
	if(!header.stringsSize || image->strings[header.stringsSize - 1]) goto fail;
	return image;

fail:
	ImageFree(image);
	return NULL;
}

void ImageFree(struct ModuleImage *image) {
	int i;

	if(!image) return;
	if(image->file) Close(image->file);
	for(i = 0; i < PACKAGES; i++) free(image->packages[i].name);
	for(i = 0; i < image->places; i++) free(image->pieces[i].data);
	free(image->pieces);
	free(image->index);
#ifdef IMAGE_LIST
	if(list) Close(list);
	list = 0;
#endif
	free(image);
}

static unsigned long Hash(const char *text, unsigned long hash) {
	while(*text) hash = (hash * HASH_START) ^ (unsigned char)*text++;
	return hash;
}

/* The rest of name behind text, NULL if it does not begin with it */
static const char *Behind(const char *name, const char *text) {
	int length = strlen(text);
	return strncmp(name, text, length) ? NULL : name + length;
}

/* Puts the numbers of "/module/package/name.extension" into at. Returns 0 if
   there is no such entry */
static int Find(struct ModuleImage *image, const char *name, unsigned long *at) {
	unsigned long slot = (Hash(name, HASH_START) & 0x7FFFFFFF) % image->tableLength, value;
	long redirect = image->redirect[slot];
	const unsigned char *p, *end = image->locations + image->locationsSize;
	const char *text;
	int i, length;

	if(!redirect) return 0;
	if(redirect < 0) slot = -1 - redirect;
	else slot = (Hash(name, redirect) & 0x7FFFFFFF) % image->tableLength;
	if(slot >= image->tableLength || image->offsets[slot] >= image->locationsSize) return 0;

	memset(at, 0, AT_COUNT * sizeof(*at));
	for(p = image->locations + image->offsets[slot]; p < end && (i = *p >> 3) != AT_END; ) {
		length = (*p++ & 7) + 1;
		if(i >= AT_COUNT || p + length > end) return 0;
		for(value = 0; length; length--) value = (value << 8) | *p++;
		at[i] = value;
	}
	for(i = AT_MODULE; i <= AT_EXTENSION; i++) if(at[i] >= image->stringsSize) return 0;

	/* (the hash of a name that does not exist leads to another entry) */
	text = image->strings + at[AT_MODULE];
	if(*text && (*name++ != '/' || !(name = Behind(name, text)) || *name++ != '/')) return 0;
	text = image->strings + at[AT_PARENT];
	if(*text && (!(name = Behind(name, text)) || *name++ != '/')) return 0;
	if(!(name = Behind(name, image->strings + at[AT_BASE]))) return 0;
	text = image->strings + at[AT_EXTENSION];
	if(*text && (*name++ != '.' || !(name = Behind(name, text)))) return 0;
	return !*name;
}

static long ReadFile(struct ModuleImage *image, long offset, void *buf, long length) {
	if(image->position != offset && Seek(image->file, image->contents + offset, OFFSET_BEGINNING) < 0) {
		image->position = -1;
		return -1;
	}
	length = Read(image->file, buf, length);
	image->position = length < 0 ? -1 : offset + length;
	return length;
}

/* Takes the memory of a piece that has not been used since the hand came by */
static char *OldPiece(struct ModuleImage *image) {
	struct Piece *piece;
	char *data;

	if(!image->kept) return NULL;
	for(;;) {
		if(image->hand >= image->kept) image->hand = 0;
		piece = &image->pieces[image->ring[image->hand]];
		if(!piece->used) break;
		piece->used = 0;
		image->hand++;
	}
	data = piece->data;
	piece->data = NULL;
	image->ring[image->hand] = image->ring[--image->kept];
	return data;
}

/* Reads the piece at this place, and those before it if it is faster to read
   on than to go there */
static struct Piece *ReadPiece(struct ModuleImage *image, long place) {
	long from = place, length;
	struct Piece *piece;
	char *data;

	if(place >= image->places) {
		piece = realloc(image->pieces, (place + 64) * sizeof(struct Piece));
		if(!piece) return NULL;
		memset(piece + image->places, 0, (place + 64 - image->places) * sizeof(struct Piece));
		image->pieces = piece;
		image->places = place + 64;
	}
	if(!image->limit) {
		image->limit = AvailMem(MEMF_ANY) / 32 / PIECE;
		if(image->limit < MIN_PIECES) image->limit = MIN_PIECES;
		if(image->limit > MAX_PIECES) image->limit = MAX_PIECES;
	}
	if(image->position >= 0 && !(image->position & (PIECE - 1))) {
		from = image->position / PIECE;
		if(from > place || place - from > place / (image->limit < 256 ? 4 : 2) + 2 || place - from >= image->limit) from = place;
	}
	for(; from <= place; from++) {
		data = image->kept < image->limit ? malloc(PIECE) : NULL;
		if(!data) data = OldPiece(image);
		if(!data) return NULL;
		length = ReadFile(image, from * PIECE, data, PIECE);
		if(length <= 0 || image->pieces[from].data) free(data);	/* (the end, or it was there already) */
		else {
			if(length < PIECE) memset(data + length, 0, PIECE - length);
			image->pieces[from].data = data;
			image->pieces[from].used = 0;
			image->ring[image->kept++] = from;
		}
		if(length <= 0) break;
	}
	return image->pieces[place].data ? &image->pieces[place] : NULL;
}

/* To go to another place in the file takes long with the FFS, which has to
   follow the chain of blocks from the start of the file: as long as it takes
   to read on for a third of that way. Classes that are needed one after the
   other are close together (see order.txt), so whole pieces of the file are
   read, also some that are skipped, and as many are kept as the memory of
   the Amiga allows. */
static int ReadAt(struct ModuleImage *image, unsigned long offset, void *buf, int length) {
	struct Piece *piece;
	long place, part;

	while(length > 0) {
		place = offset / PIECE;
		piece = place < image->places && image->pieces[place].data ? &image->pieces[place] : ReadPiece(image, place);
		if(!piece) return ReadFile(image, offset, buf, length) == length;
		piece->used = 1;
		part = PIECE - (offset & (PIECE - 1));
		if(part > length) part = length;
		memcpy(buf, piece->data + (offset & (PIECE - 1)), part);
		buf = (char *)buf + part;
		offset += part;
		length -= part;
	}
	return 1;
}

/* Those with most of the classes */
static const char *const bigModules[] = { "java.base", "java.desktop", "java.datatransfer", "java.logging", "java.xml", "java.prefs", NULL };

/* The module that a package (java/lang) is in, NULL if there is none or if
   another class loader has it. fileName is an entry of this package */
static const char *ModuleOf(struct ModuleImage *image, const char *package, const char *fileName) {
	int slot = Hash(package, HASH_START) & (PACKAGES - 1), i;
	unsigned long at[AT_COUNT], entry[2], offset;
	const char *module = NULL;
	char name[512], *p;

	if(image->packages[slot].name && !strcmp(image->packages[slot].name, package)) return image->packages[slot].module;
	if(strlen(package) > 400) return NULL;
	/* "/packages/java.lang" has pairs of numbers: 1 if this module has
	   nothing in the package itself, and the name of the module */
	strcpy(name, "/packages/");
	strcat(name, package);
	for(p = name + 10; *p; p++) if(*p == '/') *p = '.';
	if(Find(image, name, at)) {
		/* (the list of the packages is at the end of the file, far from the classes) */
		for(i = 0; bigModules[i] && !module; i++) {
			unsigned long there[AT_COUNT];

			name[0] = '/';
			strcpy(name + 1, bigModules[i]);
			strcat(name, "/");
			strcat(name, fileName);
			if(Find(image, name, there)) module = image->strings + there[AT_MODULE];
		}
		for(offset = 0; offset + sizeof(entry) <= at[AT_SIZE] && !module; offset += sizeof(entry)) {
			if(!ReadAt(image, at[AT_OFFSET] + offset, entry, sizeof(entry))) return NULL;
			if(!entry[0] && entry[1] < image->stringsSize) module = image->strings + entry[1];
		}
	}
	for(i = 0; module && otherModules[i]; i++) if(!strcmp(module, otherModules[i])) module = NULL;
	free(image->packages[slot].name);
	image->packages[slot].name = strdup(package);
	image->packages[slot].module = module;
	return module;
}

/* Looks for "java/lang/Object.class" in the module that has the package */
static int FindFile(struct ModuleImage *image, const char *fileName, unsigned long *at) {
	const char *slash = strrchr(fileName, '/'), *module;
	char name[512];

	if(!slash || strlen(fileName) > 400) return 0;
	memcpy(name, fileName, slash - fileName);
	name[slash - fileName] = 0;
	module = ModuleOf(image, name, fileName);
	if(!module) return 0;
	name[0] = '/';
	strcpy(name + 1, module);
	strcat(name, "/");
	strcat(name, fileName);
	return Find(image, name, at);
}

int ImageEntrySize(struct ModuleImage *image, const char *fileName) {
	unsigned long at[AT_COUNT];

	if(!FindFile(image, fileName, at)) return -1;
	return at[AT_COMPRESSED] ? -2 : (int)at[AT_SIZE];
}

int ImageReadEntry(struct ModuleImage *image, const char *fileName, unsigned char *buf, int length) {
	unsigned long at[AT_COUNT];

	if(!FindFile(image, fileName, at) || at[AT_COMPRESSED]) return 0;
	if(length > (int)at[AT_SIZE]) length = at[AT_SIZE];
#ifdef IMAGE_LIST
	if(list) {
		FPrintf(list, "/%s/%s\n", (ULONG)(image->strings + at[AT_MODULE]), (ULONG)fileName);
		Flush(list);
	}
#endif
	return ReadAt(image, at[AT_OFFSET], buf, length) ? length : 0;
}

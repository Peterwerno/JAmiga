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
#define LISTED 32768UL	/* (too) */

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
	char *listed;		/* a piece of the file with what "/packages" has */
	unsigned long listedAt;
	long listedLength;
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
	free(image->listed);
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

static int ReadAt(struct ModuleImage *image, unsigned long offset, void *buf, int length) {
	return Seek(image->file, image->contents + offset, OFFSET_BEGINNING) >= 0 && Read(image->file, buf, length) == length;
}

/* Entries of "/packages" are small and all in one place, far from the classes.
   To go there and back takes long with the FFS, which has to follow the chain
   of blocks of the whole file. So a piece of them is kept. */
static int ReadListed(struct ModuleImage *image, unsigned long offset, void *buf, int length) {
	if(!image->listed) image->listed = malloc(LISTED);
	if(!image->listed) return ReadAt(image, offset, buf, length);
	if(offset < image->listedAt || offset + length > image->listedAt + image->listedLength) {
		image->listedAt = offset & ~(LISTED / 2 - 1UL);
		image->listedLength = 0;
		if(Seek(image->file, image->contents + image->listedAt, OFFSET_BEGINNING) < 0) return 0;
		image->listedLength = Read(image->file, image->listed, LISTED);
		if(image->listedLength < 0) image->listedLength = 0;
		if(offset + length > image->listedAt + image->listedLength) return 0;
	}
	memcpy(buf, image->listed + (offset - image->listedAt), length);
	return 1;
}

/* The module that a package (java/lang) is in, NULL if there is none or if
   another class loader has it */
static const char *ModuleOf(struct ModuleImage *image, const char *package) {
	int slot = Hash(package, HASH_START) & (PACKAGES - 1), i;
	unsigned long at[AT_COUNT], entry[2], offset;
	const char *module = NULL;
	char name[256], *p;

	if(image->packages[slot].name && !strcmp(image->packages[slot].name, package)) return image->packages[slot].module;
	if(strlen(package) > sizeof(name) - 12) return NULL;
	/* "/packages/java.lang" has pairs of numbers: 1 if this module has
	   nothing in the package itself, and the name of the module */
	strcpy(name, "/packages/");
	strcat(name, package);
	for(p = name + 10; *p; p++) if(*p == '/') *p = '.';
	if(Find(image, name, at)) {
		for(offset = 0; offset + sizeof(entry) <= at[AT_SIZE] && !module; offset += sizeof(entry)) {
			if(!ReadListed(image, at[AT_OFFSET] + offset, entry, sizeof(entry))) return NULL;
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
	module = ModuleOf(image, name);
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

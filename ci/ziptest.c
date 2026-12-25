/*
 * ziptest.c - tests src/zipfile.c and src/inflate.c on the computer that
 * builds JAmiga (see ci/ziptest.py):
 *
 *   ziptest file.zip names.txt > data   size (4 bytes, big endian) and bytes
 *                                       of each entry named in names.txt
 *   ziptest -fuzz file.zip names.txt    reads all, prints nothing (for
 *                                       damaged files)
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zipfile.h"

int main(int argc, char **argv) {
	int fuzz = argc > 1 && !strcmp(argv[1], "-fuzz");
	struct ZipIndex *zip = ZipOpenIndex(argv[1 + fuzz]);
	FILE *names = fopen(argv[2 + fuzz], "r");
	char name[1000];

	if(!names) return 2;
	if(!zip) return fuzz ? 0 : 1;
	while(fgets(name, sizeof(name), names)) {
		unsigned char *buf;
		int size, got, i;
		name[strcspn(name, "\n")] = 0;
		size = ZipEntrySize(zip, name);
		if(fuzz && size > 1000000) continue;
		if(!fuzz) for(i = 24; i >= 0; i -= 8) putchar(size >> i);
		if(size < 0) continue;
		/* exactly as large as needed, so that the sanitizer sees every overrun */
		buf = malloc(size ? size : 1);
		got = ZipReadEntry(zip, name, buf, size);
		if(!fuzz) {
			if(got != size) {
				fprintf(stderr, "%s: %d of %d bytes\n", name, got, size);
				return 1;
			}
			fwrite(buf, 1, size, stdout);
			/* only the first part */
			if(size > 1) {
				unsigned char *part = malloc(size / 2);
				got = ZipReadEntry(zip, name, part, size / 2);
				for(i = 0; i < got && part[i] == buf[i]; i++) ;
				if(got != size / 2 || i < got) {
					fprintf(stderr, "%s: first half: %d of %d bytes, %d right\n", name, got, size / 2, i);
					return 1;
				}
				free(part);
			}
		}
		free(buf);
	}
	fclose(names);
	ZipFreeIndex(zip);
	return 0;
}

/*
 * imgtest.c - tests the picture decoders of jamint.library on the computer
 * that builds JAmiga:
 *
 *   gcc -DIMGTEST -fsanitize=address,undefined -Ijamiga/jamint \
 *       -o imgtest ci/imgtest.c jamiga/jamint/imgdecode.c
 *   imgtest picture.gif > pixels         width, height, then ARGB (big endian)
 *   imgtest -fuzz 2000 picture.gif ...   damaged copies must not crash it
 *
 * ci/imgtest.py compares the pixels with those of Pillow.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <stdio.h>
#include <string.h>
#include "imgdecode.h"

struct Out {
    struct ImageSink sink;
    int width, height, next;
    BOOL quiet;
};

static void Put32(ULONG v) {
    putchar(v >> 24);
    putchar(v >> 16);
    putchar(v >> 8);
    putchar(v);
}

static BOOL Size(struct ImageSink *sink, int w, int h) {
    struct Out *o = (struct Out *)sink;
    o->width = w;
    o->height = h;
    if(!o->quiet) {
        Put32(w);
        Put32(h);
    }
    return !o->quiet || (ULONG)w * h < 1000000;
}

static void Row(struct ImageSink *sink, int y, ULONG *argb) {
    struct Out *o = (struct Out *)sink;
    int x;
    if(y != o->next++) abort();
    if(!o->quiet) for(x = 0; x < o->width; x++) Put32(argb[x]);
}

static UBYTE *Load(const char *name, ULONG *size) {
    FILE *f = fopen(name, "rb");
    UBYTE *data;
    if(!f) exit(2);
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    rewind(f);
    data = malloc(*size);
    if(fread(data, 1, *size, f) != *size) exit(2);
    fclose(f);
    return data;
}

int main(int argc, char **argv) {
    ULONG size;
    if(argc > 3 && !strcmp(argv[1], "-fuzz")) {
        int rounds = atoi(argv[2]), i, k, a, ok = 0;
        for(a = 3; a < argc; a++) {
            UBYTE *data = Load(argv[a], &size);
            srand(1);
            for(i = 0; i < rounds; i++) {
                struct Out o = { { Size, Row }, 0, 0, 0, TRUE };
                ULONG n = i % 4 == 0 ? rand() % size : size;
                UBYTE *copy = malloc(n);        // exact, to find reads past the end
                memcpy(copy, data, n);
                for(k = rand() % 6; k > 0 && n > 0; k--) copy[(k & 1) ? rand() % n : rand() % (n < 700 ? n : 700)] = rand();
                if(ImgDecode(copy, n, &o.sink) == IMG_OK) {
                    if(o.next != o.height) abort();
                    ok++;
                }
                free(copy);
            }
            free(data);
        }
        printf("fuzz: %d files, %d rounds each, %d still pictures\n", argc - 3, rounds, ok);
    }
    else {
        struct Out o = { { Size, Row }, 0, 0, 0, FALSE };
        UBYTE *data = Load(argv[1], &size);
        int r = ImgDecode(data, size, &o.sink);
        free(data);
        return r == IMG_OK ? 0 : 1;
    }
    return 0;
}

/*
 * File:    src/lines.c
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
 * This file finds out file names and line numbers for stack traces.
 *
 * A Throwable only keeps the methods and program counters. The rest is looked
 * up when somebody wants to see the stack trace, in one of two places:
 *
 * - Classes of programs have their line numbers behind the byte code
 *   (METHOD_FLAG_LINES), in a form that takes about one byte for each line
 *   of the source; the class file has four.
 * - Those of our own class library are in the file lines.dat next to
 *   classes.zip, which is only read for a stack trace. So they take no memory,
 *   and loading the classes takes no longer. Without that file everything
 *   works, but the library has no line numbers.
 *
 * The short form, in both places (numbers are big endian):
 *   2 bytes: the first line, that of pc 0. 0: no line numbers, nothing follows
 *   then for each further entry
 *     1 byte:  (pc - last pc) << 3 | (line - last line + 1), or
 *     5 bytes: 0xFF, pc (2), line (2)
 *   1 byte: 0
 *
 * lines.dat (made by ci/lines.py):
 *   "JLIN", version (4), then 257 offsets (4 each) of 256 groups and of their end.
 *   A class is in the group nameHash(name) & 255. For each class there:
 *   hash (4), length of what follows (2), length of the name of the source
 *   file (1; 0: it is that of the class), this name, the sum of the code
 *   lengths of all methods (2), and the methods, sorted by name and type.
 */

#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "lines.h"
#include "jnienv.h"
#include "interpreter.h"
#include "runtime.h"
#include "gc.h"
#include <proto/exec.h>
#include <proto/dos.h>

#define LINES_FILE	"lines.dat"
#define LINES_VERSION	1
#define LINES_GROUPS	256
#define LINES_HEADER	(8 + 4 * (LINES_GROUPS + 1))

/* A deeper stack is cut: the innermost frames matter */
#define MAX_TRACE	256

#define WORD(p)	(((p)[0] << 8) | (p)[1])
#define LONG32(p)	(((unsigned long)WORD(p) << 16) | WORD((p) + 2))

/* While frames are described: the file and its group read last */
struct LinesFile {
    BPTR file;
    int tried;
    unsigned char header[LINES_HEADER];
    unsigned char *group;
    int groupNumber;
    long groupSize;
};

/*
 * The lines found last. java.util.logging asks for a stack trace with each
 * message, always from the same places.
 */
#define CACHE_SIZE	32
static struct LineCache {
    struct MethodInfo *method;
    char *file;
    int pc;
    int line;
} lineCache[CACHE_SIZE];

int EncodeLines(const unsigned char *attrs, const struct ClassInfo *clInfo, int *nameIdx, unsigned char *out) {
    int count = WORD(attrs), size = 0, pc = 0, line = 0, newPc, newLine, n, idx;
    unsigned long length;
    const unsigned char *p = attrs + 2, *entry;
    int code;

    for(; count > 0; count--) {
        idx = WORD(p);
        length = LONG32(p + 2);
        p += 6;
        if(idx > 0 && idx < clInfo->constPoolCount && clInfo->constPool[idx].type == CONSTPOOL_TYPE_UTF8 &&
           (idx == *nameIdx || (!*nameIdx && !strcmp("LineNumberTable", (char *)clInfo->constPool[idx].content) && (*nameIdx = idx)))) {
            for(n = WORD(p), entry = p + 2; n > 0; n--, entry += 4) {
                newPc = WORD(entry);
                newLine = WORD(entry + 2);
                if(!size) {
                    if(!newLine) continue;
                    if(out) {
                        *out++ = newLine >> 8;
                        *out++ = newLine;
                    }
                    size = 2;
                    pc = 0;
                    line = newLine;
                    if(!newPc) continue;
                }
                code = ((newPc - pc) << 3) | (newLine - line + 1);
                if(newPc >= pc && newPc - pc < 32 && newLine >= line - 1 && newLine <= line + 6 && code != 0 && code != 0xFF) {
                    if(out) *out++ = code;
                    size++;
                }
                else {
                    if(out) {
                        *out++ = 0xFF;
                        *out++ = newPc >> 8;
                        *out++ = newPc;
                        *out++ = newLine >> 8;
                        *out++ = newLine;
                    }
                    size += 5;
                }
                pc = newPc;
                line = newLine;
            }
        }
        p += length;
    }
    if(!size) return 0;
    if(out) *out = 0;
    return size + 1;
}

/* Finds the line for a pc in the short form (-1: none). Returns its end */
static const unsigned char *DecodeLines(const unsigned char *p, const unsigned char *end, int wanted, int *result) {
    int pc = 0, line, best = 0, code;

    *result = -1;
    if(p + 2 > end) return end;
    line = WORD(p);
    p += 2;
    if(!line) return p;
    *result = line;
    while(p < end && (code = *p++) != 0) {
        if(code == 0xFF) {
            if(p + 4 > end) return end;
            pc = WORD(p);
            line = WORD(p + 2);
            p += 4;
        }
        else {
            pc += code >> 3;
            line += (code & 7) - 1;
        }
        if(pc <= wanted && pc >= best) {
            best = pc;
            *result = line;
        }
    }
    return p;
}

static unsigned long NameHash(const char *name) {
    unsigned long h = 0;
    while(*name) h = (h << 5) - h + *(const unsigned char *)name++;
    return h;
}

/* Opens lines.dat next to classes.zip. Returns 0 if there is none */
static int OpenLinesFile(JavaVM *vm, struct LinesFile *lf) {
    struct VMInfo *vmInfo = (struct VMInfo *)(*vm)->reserved2;
    char path[300];
    int i, len;

    if(lf->tried) return lf->file != 0;
    lf->tried = 1;
    for(i = 0; i < vmInfo->classPathCount; i++) {
        len = strlen(vmInfo->classPaths[i]) - 11;
        if(len < 0 || strcmp(vmInfo->classPaths[i] + len, "classes.zip")) continue;
        if(len + sizeof(LINES_FILE) > sizeof(path)) return 0;
        memcpy(path, vmInfo->classPaths[i], len);
        strcpy(path + len, LINES_FILE);
        lf->file = Open((STRPTR)path, MODE_OLDFILE);
        if(!lf->file) return 0;
        if(Read(lf->file, lf->header, LINES_HEADER) == LINES_HEADER && !memcmp(lf->header, "JLIN", 4) &&
           LONG32(lf->header + 4) == LINES_VERSION) return 1;
        Close(lf->file);
        lf->file = 0;
        return 0;
    }
    return 0;
}

/* Finds a class in lines.dat. Returns its data, or NULL */
static const unsigned char *FindLinesOfClass(JavaVM *vm, struct LinesFile *lf, const char *name, const unsigned char **end) {
    unsigned long hash = NameHash(name);
    int group = hash & (LINES_GROUPS - 1);
    const unsigned char *p, *groupEnd;

    if(!OpenLinesFile(vm, lf)) return NULL;
    if(!lf->group || lf->groupNumber != group) {
        long start = LONG32(lf->header + 8 + 4 * group), size = LONG32(lf->header + 12 + 4 * group) - start;

        free(lf->group);
        lf->group = NULL;
        if(size <= 0 || size > 65536) return NULL;
        lf->group = malloc(size);
        if(!lf->group) return NULL;
        if(Seek(lf->file, start, OFFSET_BEGINNING) < 0 || Read(lf->file, lf->group, size) != size) {
            free(lf->group);
            lf->group = NULL;
            return NULL;
        }
        lf->groupNumber = group;
        lf->groupSize = size;
    }
    groupEnd = lf->group + lf->groupSize;
    for(p = lf->group; p + 6 <= groupEnd; p = *end) {
        *end = p + 6 + WORD(p + 4);
        if(*end > groupEnd) return NULL;
        if(LONG32(p) == hash) return p + 6;
    }
    return NULL;
}

/* The source file that a class of this name is in, if nobody tells: A$1 in A.java */
static char *GuessFileName(const char *className) {
    const char *start = strrchr(className, '/'), *end;
    char name[150];
    int len;

    start = start ? start + 1 : className;
    end = strchr(start, '$');
    len = end ? end - start : (int)strlen(start);
    if(len + 6 > (int)sizeof(name)) return NULL;
    memcpy(name, start, len);
    strcpy(name + len, ".java");
    return InternUtf8((unsigned char *)name, len + 5);
}

/* A class of our own library: from lines.dat */
static char *FindLibraryLine(JavaVM *vm, struct LinesFile *lf, struct ClassInfo *cl, struct MethodInfo *method, int pc, int *line) {
    const unsigned char *end, *p = FindLinesOfClass(vm, lf, (char *)cl->className, &end);
    char *file;
    int i, rank = 0, sum = 0, order;

    if(!p) return NULL;
    file = *p ? InternUtf8((unsigned char *)p + 1, *p) : GuessFileName((char *)cl->className);
    p += 1 + *p;
    for(i = 0; i < cl->methodCount; i++) {
        struct MethodInfo *m = &cl->methods[i];
        sum += m->codeLength;
        order = strcmp(m->name, method->name);
        if(order < 0 || (order == 0 && strcmp(m->type, method->type) < 0)) rank++;
    }
    // (lines.dat of another version?)
    if(p + 2 > end || WORD(p) != (sum & 0xFFFF)) return NULL;
    p += 2;
    for(; rank >= 0; rank--) p = DecodeLines(p, end, pc, line);
    return file;
}

/* File name (NULL: unknown) and line (-1: unknown) of a byte code */
static char *FindLine(JavaVM *vm, struct LinesFile *lf, struct ClassInfo *cl, struct MethodInfo *method, int pc, int *line) {
    struct LineCache *c = &lineCache[(((unsigned long)method >> 2) + pc) % CACHE_SIZE];
    char *file = NULL;
    int found = 0;

    *line = -1;
    if(cl->sourceFile) file = (char *)cl->constPool[cl->sourceFile].content;
    if(method->flags & METHOD_FLAG_LINES) {
        const unsigned char *table = method->code + method->codeLength;
        // (its end is certain: we wrote it)
        DecodeLines(table, table + 0x7FFFFF, pc, line);
        return file;
    }
#ifdef JAMIGA_JDK17
    return file;	// (OpenJDK has all lines in its classes)
#endif
    if(cl->loader || (cl->status & CLASS_STATUS_APPCLASS)) return file;

    Forbid();
    if(c->method == method && c->pc == pc) {
        file = c->file;
        *line = c->line;
        found = 1;
    }
    Permit();
    if(found) return file;
    file = FindLibraryLine(vm, lf, cl, method, pc, line);
    Forbid();
    c->method = method;
    c->pc = pc;
    c->file = file;
    c->line = *line;
    Permit();
    return file;
}

/*
 * The frames that create the Throwable itself (fillInStackTrace and the
 * constructors of Throwable classes) are left out, as in the JDK.
 */
jintArray StackFrames(JNIEnv *env) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    struct VMThread *thrd = (struct VMThread *)(*env)->reserved1;
    struct MethodFrame *f, *first = NULL;
    jclass throwable = (*env)->FindClass(env, "java/lang/Throwable");
    jintArray result;
    jint *p;
    int count = 0;

    for(f = thrd ? thrd->currentFrame : NULL; f && count < MAX_TRACE; f = f->caller) {
        struct MethodInfo *m = f->runningMethod;
        struct ClassInfo *cl;

        if(!m || !m->name) continue;
#ifdef JAMIGA_JDK17
        if(Java17HiddenFrame(m)) continue;
#endif
        if(!first) {
            cl = (struct ClassInfo *)GetHeapAddress(*vm, m->clazz);
            if(!cl || !cl->className) continue;
            if(!strcmp((char *)cl->className, "java/lang/VMThrowable") || !strcmp(m->name, "fillInStackTrace")) continue;
            if(!strcmp(m->name, "<init>") && throwable &&
               (*env)->IsAssignableFrom(env, m->clazz, throwable) == JNI_TRUE) continue;
            first = f;
        }
        count++;
    }
    result = (*env)->NewIntArray(env, 2 * count);
    if(!result) return NULL;
    p = (*env)->GetIntArrayElements(env, result, NULL);
    if(!p) return NULL;
    {
        jint *to = p;
        for(f = first; f && count > 0; f = f->caller) {
            if(!f->runningMethod || !f->runningMethod->name) continue;
#ifdef JAMIGA_JDK17
            if(Java17HiddenFrame(f->runningMethod)) continue;
#endif
            *to++ = (jint)f->runningMethod;
            *to++ = f->pc;
            count--;
        }
    }
    (*env)->ReleaseIntArrayElements(env, result, p, 0);
    return result;
}

#ifdef JAMIGA_JDK17
/* File name (NULL: unknown) and line (-1: unknown, -2: native) of a method */
char *MethodLine(JNIEnv *env, struct MethodInfo *method, int pc, int *line) {
    struct ClassInfo *cl = *(struct ClassInfo **)method->clazz;

    *line = -1;
    if(method->flags & METHOD_FLAG_NATIVE) *line = -2;
    else if(method->flags & METHOD_FLAG_LINES) DecodeLines(method->code + method->codeLength, method->code + method->codeLength + 0x7FFFFF, pc, line);
    return cl->sourceFile ? (char *)cl->constPool[cl->sourceFile].content : NULL;
}
#endif

/* Appends a decimal number and a space */
static char *PutNumber(char *p, int value) {
    char digits[12];
    int n = 0;

    if(value < 0) {
        *p++ = '-';
        value = -value;
    }
    do { digits[n++] = '0' + value % 10; value /= 10; } while(value);
    while(n) *p++ = digits[--n];
    *p++ = ' ';
    return p;
}

jstring DescribeFrames(JNIEnv *env, jintArray frames) {
    JavaVM *vm = (JavaVM *)(*env)->reserved0;
    int count = (*env)->GetArrayLength(env, frames) / 2, i;
    int size = 0, used = 0, need, line, pc;
    jint *pairs = (*env)->GetIntArrayElements(env, frames, NULL);
    struct LinesFile *lf = calloc(1, sizeof(struct LinesFile));
    char *buf = NULL, *larger, *file, *p;
    jstring result = NULL;

    if(!pairs || !lf) goto done;
    for(i = 0; i < count; i++) {
        struct MethodInfo *m = (struct MethodInfo *)pairs[2 * i];
        struct ClassInfo *cl = (struct ClassInfo *)GetHeapAddress(*vm, m->clazz);

        // The pc is behind the byte code that was running (see the search for
        // exception handlers in interpreter.c), except at the start
        pc = pairs[2 * i + 1];
        if(pc > 0) pc--;
        file = NULL;
        if(!(m->flags & METHOD_FLAG_NATIVE)) file = FindLine(vm, lf, cl, m, pc, &line);
        else {
            line = -2;
            if(cl->sourceFile) file = (char *)cl->constPool[cl->sourceFile].content;
        }

        need = strlen((char *)cl->className) + strlen(m->name) + (file ? strlen(file) : 0) + 20;
        if(used + need > size) {
            size = used + need + 2048;
            larger = malloc(size);
            if(!larger) goto done;
            if(buf) {
                memcpy(larger, buf, used);
                free(buf);
            }
            buf = larger;
        }
        p = buf + used;
        strcpy(p, (char *)cl->className); p += strlen(p);
        *p++ = ' ';
        strcpy(p, m->name); p += strlen(p);
        *p++ = ' ';
        p = PutNumber(p, line);
        if(file) { strcpy(p, file); p += strlen(p); }
        *p++ = '\n';
        *p = 0;
        used = p - buf;
    }
    result = (*env)->NewStringUTF(env, buf ? buf : "");
done:
    if(pairs) (*env)->ReleaseIntArrayElements(env, frames, pairs, 0);
    if(lf) {
        if(lf->file) Close(lf->file);
        free(lf->group);
        free(lf);
    }
    free(buf);
    return result;
}

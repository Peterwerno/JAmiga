/*
 * File:    tools/javac17.c
 * Project: JAmiga
 *
 * Copyright (C) 2027 Peter Werno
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
 * javac for the version with Java 17: starts java with ecj.jar, both in the
 * drawer of this program, and the arguments as they are. Java 17 is the
 * default, and annotation processors are off unless they are asked for:
 * looking for one reads all classes, minutes on a 68060.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "../config.h"

#define PATHLEN 512
#ifdef JA_NATIVE_PPC
#define STACK 524288
#else
#define STACK 200000
#endif

__attribute__((used)) static const char versionTag[] =
    "$VER: javac 0.17 (" JAMIGA_VERSION_DATE ") JAmiga " JAMIGA_VERSION_NUMBER;

int main(int argc, char *argv[]) {
    static char dir[PATHLEN], name[PATHLEN + 16];
    const char *arguments = (const char *)GetArgStr();
    struct Process *process = (struct Process *)FindTask(NULL);
    APTR oldWindowPtr = process->pr_WindowPtr;
    int i, len, release = 1, processors = 0;
    BPTR program, lock = GetProgramDir();
    LONG result;
    char *line;

    if(!lock || !NameFromLock(lock, (STRPTR)dir, PATHLEN - 1)) {
        printf("javac: its own drawer is not known\n");
        return RETURN_FAIL;
    }
    len = strlen(dir);
    if(len && dir[len - 1] != ':') strcpy(dir + len, "/");

    for(i = 1; i < argc; i++) {
        const char *a = argv[i];
        if(!strcmp(a, "-source") || !strcmp(a, "-target") || !strcmp(a, "--release") || (*a == '-' && a[1] >= '1' && a[1] <= '9')) release = 0;
        if(!strncmp(a, "-proc", 5)) processors = 1;    /* -proc:, -processor, -processorpath */
    }
    if(!arguments) arguments = "";
    line = malloc(strlen(dir) + strlen(arguments) + 64);
    if(!line) return RETURN_FAIL;
    sprintf(line, "-jar \"%secj.jar\" %s%s%s", dir, release ? "-17 " : "", processors ? "" : "-proc:none ", arguments);
    len = strlen(line);
    if(line[len - 1] != '\n') strcpy(line + len++, "\n");

    /* java runs in this process: Ctrl-C reaches it, and PROGDIR: is the same */
    process->pr_WindowPtr = (APTR)-1;
    sprintf(name, "%sjava", dir);
    program = LoadSeg((CONST_STRPTR)name);
    if(program) {
        result = RunCommand(program, STACK, (CONST_STRPTR)line, len);
        UnLoadSeg(program);
    }
    else {
        printf("javac: cannot start %s\n", name);
        result = RETURN_FAIL;
    }
    process->pr_WindowPtr = oldWindowPtr;
    free(line);
    return result == -1 ? RETURN_FAIL : result;    /* errors in the source: not 0 */
}

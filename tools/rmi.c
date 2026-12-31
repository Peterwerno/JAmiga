/*
 * rmi.c - the commands rmic, rmiregistry and rmid of JAmiga
 *
 * All are Java programs in extra.zip (de.jamiga.rmi). These commands start
 * them with the java command of the same drawer. Compiled with -DREGISTRY it
 * is rmiregistry, with -DRMID rmid, else rmic.
 *
 * Usage: rmic [options] <class names>, rmiregistry [port],
 * rmid [options]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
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

#ifdef REGISTRY
#define NAME "rmiregistry"
#define MAIN "de.jamiga.rmi.RegistryImpl"
#elif defined(RMID)
#define NAME "rmid"
#define MAIN "de.jamiga.rmi.Rmid"
#else
#define NAME "rmic"
#define MAIN "de.jamiga.rmi.Rmic"
#endif
#define PATHLEN 512
#ifdef JA_NATIVE_PPC
#define STACK 524288
#else
#define STACK 65536
#endif

__attribute__((used)) static const char versionTag[] =
    "$VER: " NAME " 0.10 (" JAMIGA_VERSION_DATE ") JAmiga " JAMIGA_VERSION_NUMBER;

/* A string that grows */
struct Text { char *s; int len, size; };

/* No "Please insert volume ENV:" requesters, as in java */
static struct Process *process;
static APTR oldWindowPtr;

static void RestoreWindowPtr(void) {
    process->pr_WindowPtr = oldWindowPtr;
}

static void Fail(const char *message, const char *what) {
    printf(NAME ": %s%s\n", message, what ? what : "");
    exit(RETURN_ERROR);
}

static void AddChar(struct Text *t, char c) {
    if(t->len + 2 > t->size) {
        t->size = t->size ? 2 * t->size : 256;
        t->s = realloc(t->s, t->size);
        if(!t->s) Fail("not enough memory", NULL);
    }
    t->s[t->len++] = c;
    t->s[t->len] = 0;
}

static void Add(struct Text *t, const char *s) {
    while(*s) AddChar(t, *s++);
}

/* An argument for the command line of java, in quotes if it needs them */
static void AddArg(struct Text *t, const char *s) {
    if(t->len) AddChar(t, ' ');
    if(*s && !strpbrk(s, " \t\"*;=")) {
        Add(t, s);
        return;
    }
    AddChar(t, '"');
    for(; *s; s++) {
        if(*s == '"' || *s == '*') AddChar(t, '*');
        AddChar(t, *s);
    }
    AddChar(t, '"');
}

#if !defined(REGISTRY) && !defined(RMID)
/* A list of paths, divided by "," or ";", in Java's notation: "/x" (parent
 * drawer) is "../x" there, and "" is "." */
static void AddPaths(struct Text *t, const char *list) {
    struct Text path = { NULL, 0, 0 };
    int i, start = 1;

    for(i = 0; ; i++) {
        char c = list[i];
        if((c == 0 || c == ',' || c == ';') && (!i || list[i - 1] == ',' || list[i - 1] == ';')) AddChar(&path, '.');
        if(!c) break;
        if(c == '/' && start) Add(&path, "..");
        AddChar(&path, c == ';' ? ',' : c);
        start = c == '/' || c == ':' || c == ',' || c == ';';
    }
    AddArg(t, path.s);
    free(path.s);
}
#endif

/* The drawer of this command, so that name can be appended */
static void ProgramDir(char *dir, const char *command) {
    BPTR lock = GetProgramDir();
    int len;

    dir[0] = 0;
    if(lock && NameFromLock(lock, (STRPTR)dir, PATHLEN)) {
        len = strlen(dir);
        if(len && dir[len - 1] != ':' && dir[len - 1] != '/' && len < PATHLEN - 1) strcpy(dir + len, "/");
    }
    else if(strlen(command) < PATHLEN) {
        strcpy(dir, command);
        *PathPart((STRPTR)dir) = 0;
        if(dir[0] && dir[strlen(dir) - 1] != ':') strcat(dir, "/");
    }
}

int main(int argc, char *argv[]) {
    static char dir[PATHLEN], name[PATHLEN + 16], variable[1024];
    struct Text line = { NULL, 0, 0 };
    BPTR program;
    LONG result;
    int i, hasPath;

    process = (struct Process *)FindTask(NULL);
    oldWindowPtr = process->pr_WindowPtr;
    process->pr_WindowPtr = (APTR)-1;
    atexit(RestoreWindowPtr);

    hasPath = GetVar((CONST_STRPTR)"CLASSPATH", (STRPTR)variable, sizeof(variable), 0) > 0;
    /* -Jx: x is for java itself */
    for(i = 1; i < argc; i++) if(!strncmp(argv[i], "-J", 2) && argv[i][2]) AddArg(&line, argv[i] + 2);
#if defined(REGISTRY) || defined(RMID)
    /* The registry loads the interfaces of the objects that it knows, and rmid
     * gives its class path to the programs that it starts */
    if(hasPath) {
        AddArg(&line, "-cp");
        AddArg(&line, variable);
    }
    AddArg(&line, MAIN);
    for(i = 1; i < argc; i++) if(strncmp(argv[i], "-J", 2)) AddArg(&line, argv[i]);
#else
    AddArg(&line, MAIN);
    if(hasPath) {
        AddArg(&line, "-classpath");
        AddPaths(&line, variable);
    }
    for(i = 1; i < argc; i++) {
        if(!strncmp(argv[i], "-J", 2)) continue;
        AddArg(&line, argv[i]);
        if((!strcmp(argv[i], "-d") || !strcmp(argv[i], "-cp") || !strcmp(argv[i], "-classpath")) && i + 1 < argc) AddPaths(&line, argv[++i]);
    }
#endif
    AddChar(&line, '\n');

    /* java runs in this process: Ctrl-C reaches it, and PROGDIR: is the same */
    ProgramDir(dir, argv[0]);
    sprintf(name, "%sjava", dir);
    program = LoadSeg((CONST_STRPTR)name);
    if(!program) Fail("cannot start ", name);
    fflush(stdout);
    result = RunCommand(program, STACK, (CONST_STRPTR)line.s, line.len);
    UnLoadSeg(program);
    return result == -1 ? RETURN_FAIL : result;
}

/*
 * javac.c - the Java compiler command of JAmiga
 *
 * The compiler itself is ECJ, the Eclipse compiler for Java, a Java program
 * in ecj.jar. This command takes the options that Sun's javac has, translates
 * them for ECJ and starts it with the java command. java, classes.zip,
 * swing.zip, extra.zip and ecj.jar have to be in the same drawer as javac.
 *
 * Usage: javac [options] <files>, e.g. javac Hallo.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosasl.h>
#include <dos/dosextens.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include "../config.h"

#define ECJ_MAIN "de.jamiga.javac.Main"     /* tools/ecj */
#define PATHLEN 512
#ifdef JA_NATIVE_PPC
#define STACK 524288
#else
#define STACK 65536
#endif
#ifdef __amigaos4__
#define FOUND_PATH ap_Buffer
#else
#define FOUND_PATH ap_Buf
#endif

__attribute__((used)) static const char versionTag[] =
    "$VER: javac 0.10 (" JAMIGA_VERSION_DATE ") JAmiga " JAMIGA_VERSION_NUMBER;

/* A string that grows */
struct Text { char *s; int len, size; };

static struct Text options, files;          /* for ECJ */
static struct Text classPath, sourcePath, bootPath, outPath;
static const char *source, *target, *encoding;
static int warnings, fileCount;

/* No "Please insert volume ENV:" requesters, as in java */
static struct Process *process;
static APTR oldWindowPtr;

static void RestoreWindowPtr(void) {
    process->pr_WindowPtr = oldWindowPtr;
}

static void Fail(const char *message, const char *what) {
    printf("javac: %s%s\n", message, what ? what : "");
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

/* A path in Java's notation: "/x" (parent drawer) is "../x" there, "" is "."
 * and "SYS:x" is "SYS:./x", because ECJ knows only "/" in front of a name */
static void AddPath(struct Text *t, const char *path, int len) {
    int i, start = 1;
    if(!len) AddChar(t, '.');
    for(i = 0; i < len; i++) {
        if(path[i] == '/' && start) Add(t, "..");
        AddChar(t, path[i]);
        start = path[i] == '/' || path[i] == ':';
        if(path[i] == ':') Add(t, i + 1 < len ? "./" : ".");
    }
}

/* A list of paths, divided by "," (or ";"; ":" belongs to the volume) */
static void AddPathList(struct Text *t, const char *list) {
    int len;
    for(;;) {
        len = strcspn(list, ",;");
        if(t->len) AddChar(t, ',');
        AddPath(t, list, len);
        if(!list[len]) break;
        list += len + 1;
    }
}

static void AddFile(const char *name) {
    struct Text path = { NULL, 0, 0 };
    AddPath(&path, name, strlen(name));
    AddArg(&files, path.s);
    free(path.s);
    fileCount++;
}

/* The Shell leaves patterns to the commands: #?.java, and *.java as well */
static void AddFiles(const char *name) {
    struct Text pattern = { NULL, 0, 0 };
    struct AnchorPath *anchor;
    const char *p;
    int found = 0;
    LONG error;

    if(!strpbrk(name, "*#?")) {
        BPTR lock = Lock((CONST_STRPTR)name, SHARED_LOCK);
        if(!lock) Fail("file not found: ", name);
        UnLock(lock);
        AddFile(name);
        return;
    }
    for(p = name; *p; p++) {
        if(*p == '*') Add(&pattern, "#?");
        else AddChar(&pattern, *p);
    }
#ifdef __amigaos4__
    anchor = AllocDosObjectTags(DOS_ANCHORPATH, ADO_Strlen, PATHLEN, TAG_END);
    if(!anchor) Fail("not enough memory", NULL);
#else
    anchor = calloc(1, sizeof(struct AnchorPath) + PATHLEN);
    if(!anchor) Fail("not enough memory", NULL);
    anchor->ap_Strlen = PATHLEN;
#endif
    for(error = MatchFirst((CONST_STRPTR)pattern.s, anchor); !error; error = MatchNext(anchor)) {
        if(anchor->ap_Info.fib_DirEntryType > 0) continue;
        AddFile((char *)anchor->FOUND_PATH);
        found = 1;
    }
    MatchEnd(anchor);
#ifdef __amigaos4__
    FreeDosObject(DOS_ANCHORPATH, anchor);
#else
    free(anchor);
#endif
    free(pattern.s);
    if(!found) Fail("no files match ", name);
}

static void Usage(void) {
    printf("Usage: javac [options] <source files>\n"
           "where options include:\n"
           "  -d <drawer>               where to put the class files\n"
           "  -classpath, -cp <path>    where to find other classes and sources: drawers,\n"
           "                            JAR and ZIP files, divided by \",\" (default: the\n"
           "                            CLASSPATH variable, else the current drawer)\n"
           "  -sourcepath <path>        where to find more sources\n"
           "  -bootclasspath <path>     instead of classes.zip, swing.zip, extra.zip\n"
           "  -source <release>         1.3 or 1.4 (default)\n"
           "  -target <release>         class files for Java 1.1 to 1.4 (default)\n"
           "  -g, -g:none, -g:{lines,vars,source}\n"
           "                            debugging information\n"
           "  -deprecation              show where deprecated methods are used\n"
           "  -Xlint                    show all warnings\n"
           "  -nowarn                   show no warnings (default)\n"
           "  -encoding <encoding>      character set of the source files\n"
           "  -verbose                  show which files are read and written\n"
           "  -version                  show the version\n"
           "  -help                     show this text\n"
           "  @<file>                   read options and file names from a file\n"
           "Files can be patterns: javac #?.java\n");
}

static int IsOption(const char *arg, const char *name) {
    return !strcmp(arg, name);
}

static void ParseArgs(int argc, char **argv, int depth);

/* @file: options and file names, divided by spaces or line ends */
static void ParseArgFile(const char *name, int depth) {
    FILE *f = depth < 4 ? fopen(name, "r") : NULL;
    struct Text word = { NULL, 0, 0 };
    char **args = NULL;
    int c, quote = 0, inWord = 0, count = 0;

    if(!f) Fail("cannot read ", name);
    do {
        c = getc(f);
        if(c == EOF || (!quote && (c == ' ' || c == '\t' || c == '\n' || c == '\r'))) {
            if(inWord) {
                args = realloc(args, (count + 1) * sizeof(char *));
                if(!args) Fail("not enough memory", NULL);
                AddChar(&word, 0);
                args[count++] = word.s;
                word.s = NULL;
                word.len = word.size = 0;
                inWord = 0;
            }
        }
        else {
            inWord = 1;
            if(c == '"' || c == '\'') {
                if(!quote) { quote = c; continue; }
                if(quote == c) { quote = 0; continue; }
            }
            AddChar(&word, c);
        }
    } while(c != EOF);
    fclose(f);
    ParseArgs(count, args, depth + 1);
}

static void ParseArgs(int argc, char **argv, int depth) {
    static const char *withValue[] = { "-d", "-classpath", "-cp", "-sourcepath", "-bootclasspath",
        "-source", "-target", "-encoding", "-extdirs", "-endorseddirs", NULL };
    int i, k;

    for(i = 0; i < argc; i++) {
        char *arg = argv[i], *value = NULL;

        if(arg[0] == '@') {
            ParseArgFile(arg + 1, depth);
            continue;
        }
        if(arg[0] != '-') {
            AddFiles(arg);
            continue;
        }
        for(k = 0; withValue[k]; k++) {
            if(!IsOption(arg, withValue[k])) continue;
            if(i + 1 >= argc) Fail("a value is missing after ", arg);
            value = argv[++i];
        }
        if(IsOption(arg, "-d")) {
            outPath.len = 0;
            AddPath(&outPath, value, strlen(value));
        }
        else if(IsOption(arg, "-classpath") || IsOption(arg, "-cp")) {
            classPath.len = 0;
            AddPathList(&classPath, value);
        }
        else if(IsOption(arg, "-sourcepath")) {
            sourcePath.len = 0;
            AddPathList(&sourcePath, value);
        }
        else if(IsOption(arg, "-bootclasspath")) {
            bootPath.len = 0;
            AddPathList(&bootPath, value);
        }
        else if(IsOption(arg, "-source")) source = value;
        else if(IsOption(arg, "-target")) target = value;
        else if(IsOption(arg, "-encoding")) encoding = value;
        else if(IsOption(arg, "-extdirs") || IsOption(arg, "-endorseddirs"))
            printf("javac: %s is ignored\n", arg);
        else if(!strncmp(arg, "-g", 2) && (!arg[2] || arg[2] == ':')) AddArg(&options, arg);
        else if(IsOption(arg, "-verbose")) AddArg(&options, arg);
        else if(IsOption(arg, "-deprecation") || IsOption(arg, "-Xlint:deprecation")) warnings |= 1;
        else if(IsOption(arg, "-Xlint") || IsOption(arg, "-Xlint:all")) warnings |= 2;
        else if(IsOption(arg, "-nowarn") || IsOption(arg, "-Xlint:none")) warnings = 0;
        else if(IsOption(arg, "-O") || !strncmp(arg, "-J", 2)) ;    /* nothing to do */
        else if(IsOption(arg, "-version")) {
            printf("javac %s (JAmiga, with the Eclipse compiler ECJ 2.1)\n", JAMIGA_VERSION_NUMBER);
            exit(RETURN_OK);
        }
        else if(IsOption(arg, "-help") || IsOption(arg, "-?")) {
            Usage();
            exit(RETURN_OK);
        }
        else Fail("unknown option (see javac -help): ", arg);
    }
}

/* The n of a release "1.n" or "n"; stops if it is not in min..4 */
static int Release(const char *option, const char *release, int min) {
    const char *n = strncmp(release, "1.", 2) ? release : release + 2;
    int value = atoi(n);
    if(value < min || value > 4 || n[1]) {
        printf("javac: %s %s: JAmiga knows Java 1.%d to 1.4\n", option, release, min);
        exit(RETURN_ERROR);
    }
    return value;
}

static void AddReleases(void) {
    char arg[8];
    int src, tgt;

    tgt = target ? Release("-target", target, 1) : 0;
    src = source ? Release("-source", source, 1) : (tgt && tgt < 4) ? 3 : 4;
    if(!tgt) tgt = src < 4 ? 3 : 4;
    if(src == 4 && tgt < 4) Fail("-source 1.4 needs -target 1.4", NULL);
    if(src < 3) src = 3;                /* the oldest one of ECJ */
    AddArg(&options, tgt == 4 ? "-1.4" : "-1.3");
    sprintf(arg, "1.%d", src);
    AddArg(&options, "-source");
    AddArg(&options, arg);
    sprintf(arg, "1.%d", tgt);
    AddArg(&options, "-target");
    AddArg(&options, arg);
}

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

static int Exists(const char *name) {
    BPTR lock = Lock((CONST_STRPTR)name, SHARED_LOCK);
    if(lock) UnLock(lock);
    return lock != 0;
}

int main(int argc, char *argv[]) {
    static char dir[PATHLEN], name[PATHLEN + 16], variable[1024];
    struct Text line = { NULL, 0, 0 };
    BPTR program;
    LONG result;

    process = (struct Process *)FindTask(NULL);
    oldWindowPtr = process->pr_WindowPtr;
    process->pr_WindowPtr = (APTR)-1;
    atexit(RestoreWindowPtr);

    if(argc < 2) {
        Usage();
        return RETURN_ERROR;
    }
    ParseArgs(argc - 1, argv + 1, 0);
    if(!fileCount) Fail("no source files", NULL);
    AddReleases();
    if(!warnings) AddArg(&options, "-nowarn");
    else if(warnings == 1) AddArg(&options, "-warn:deprecation");
    else AddArg(&options, "-warn:constructorName,deprecation,maskedCatchBlock,packageDefaultMethod,"
                          "unusedImport,unusedLocal,unusedPrivate,staticReceiver,noEffectAssign,"
                          "interfaceNonInherited,noImplicitStringConversion");

    if(outPath.len) {
        AddArg(&options, "-d");
        AddArg(&options, outPath.s);
    }
    if(encoding) {
        AddArg(&options, "-encoding");
        AddArg(&options, encoding);
    }

    ProgramDir(dir, argv[0]);
    if(!classPath.len) {
        if(GetVar((CONST_STRPTR)"CLASSPATH", (STRPTR)variable, sizeof(variable), 0) > 0) AddPathList(&classPath, variable);
        else Add(&classPath, ".");
    }
    /* ECJ looks for sources in the class path */
    if(sourcePath.len) {
        AddChar(&classPath, ',');
        Add(&classPath, sourcePath.s);
    }

    sprintf(name, "%secj.jar", dir);
    if(!Exists(name)) Fail("the compiler is missing: ", name);
    AddArg(&line, "-cp");
    AddArg(&line, name);
    AddArg(&line, ECJ_MAIN);
    if(bootPath.len) {
        AddArg(&line, "-");
        AddArg(&line, "-bootclasspath");
        AddArg(&line, bootPath.s);
    }
    else AddArg(&line, dir);        /* classes.zip and the others of this drawer */
    AddArg(&line, "-classpath");
    AddArg(&line, classPath.s);
    AddChar(&line, ' ');
    Add(&line, options.s);
    AddChar(&line, ' ');
    Add(&line, files.s);
    AddChar(&line, '\n');

    /* java runs in this process: Ctrl-C reaches it, and PROGDIR: is the same */
    sprintf(name, "%sjava", dir);
    program = LoadSeg((CONST_STRPTR)name);
    if(!program) Fail("cannot start ", name);
    fflush(stdout);
    result = RunCommand(program, STACK, (CONST_STRPTR)line.s, line.len);
    UnLoadSeg(program);
    return result == -1 ? RETURN_FAIL : result;    /* 10: errors in the source */
}

/*
 * File:    java17/files.c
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
 * Files. OpenJDK sees a Unix system: an absolute path begins with a slash. So
 * the drawer Work:Java is /Work:Java for it, see Java17Path().
 */

#include "java17.h"
#include <dos/dosextens.h>
#include <strings.h>

/* The open files: Java numbers them (0 to 2 are those of the Shell) */
static struct OpenFile *files = NULL;
#define FILE_COUNT 2048	/* NetBeans 29 has more than 500 JAR files open */

static int Table(void) {
	Forbid();
	if(!files) {
		files = calloc(FILE_COUNT, sizeof(struct OpenFile));
		if(files) {
			files[0].file = Input();
			files[1].file = files[2].file = Output();
		}
	}
	Permit();
	return files != NULL;
}

/* /dev/random or /dev/urandom, after Java17Path(). It is NIL: then, but reading gives random bytes */
int Java17IsRandom(const char *path) {
	return !strcmp(path, "dev:random") || !strcmp(path, "dev:urandom");
}

/* A number for a file or (file is 0) a directory, -1: too many are open */
int Java17NewNumber(BPTR file, const char *path, int appends) {
	char *name = strdup(path);
	int i, n = -1;

	if(!name || !Table()) return -1;
	Forbid();
	for(i = 3; i < FILE_COUNT && n < 0; i++) {
		if(files[i].users) continue;
		memset(files + i, 0, sizeof(struct OpenFile));
		files[i].file = file;
		files[i].name = name;
		files[i].users = 1;
		files[i].appends = appends;
		files[i].random = Java17IsRandom(path);
		n = i;
	}
	Permit();
	if(n < 0) free(name);
	return n;
}

/* The entry of a number, NULL: closed */
struct OpenFile *Java17File(int number) {
	if(!Table() || number < 0 || number >= FILE_COUNT) return NULL;
	return number < 3 || (files[number].users && !files[number].closed) ? files + number : NULL;
}

/* The open file with this path that has to be closed first for something */
struct OpenFile *Java17FileInUse(const char *path) {
	char *want = Java17FullName(path), *has;
	struct OpenFile *found = NULL;
	int i;

	for(i = 3; want && files && i < FILE_COUNT && !found; i++) {
		if(!files[i].users || !files[i].file) continue;
		has = Java17FullName(files[i].name);
		if(has && !strcasecmp(want, has)) found = files + i;
		free(has);
	}
	free(want);
	return found;
}

/* Around the use of the BPTR of a file that can be written: see OpenAgain() */
void Java17Enter(struct OpenFile *f) {
	Forbid();
	while(f->busy < 0) {
		Permit();
		Delay(1);
		Forbid();
	}
	f->busy++;
	Permit();
}

void Java17Leave(struct OpenFile *f) {
	Forbid();
	f->busy--;
	Permit();
}

/* Gives a file back; the last one closes it and does what had to wait */
void Java17Release(struct OpenFile *f) {
	struct OpenFile old;
	int last;

	Java17Enter(f);
	Forbid();
	last = f->users == 1;
	old = *f;
	if(!last) f->users--;
	else f->closed = 1;
	f->busy--;
	Permit();
	if(!last) return;
	if(old.file) Close(old.file);
	if(old.pending & PENDING_PROTECTION) SetProtection((STRPTR)old.name, old.protection);
	// (after that: in AROS, SetProtection() changes the date)
	if(old.pending & PENDING_DATE) SetFileDate((STRPTR)old.name, &old.date);
	if(old.pending & PENDING_DELETE) DeleteFile((STRPTR)old.name);
	free(old.name);
	free(old.window);
	f->users = 0;
}

void Java17CloseNumber(int number) {
	struct OpenFile *f = number > 2 ? Java17File(number) : NULL;

	if(!f) return;
	f->closed = 1;
	Java17Release(f);
}

/*
 * At the end of the VM, when its other threads have gone: closes what the
 * program has left open. AmigaDOS does not do that, and the files would be
 * "in use" until the next start of the machine.
 */
void Java17CloseFiles(void) {
	int i;

	for(i = 3; files && i < FILE_COUNT; i++) {
		if(!files[i].users) continue;
		files[i].users = 1;
		files[i].busy = 0;
		Java17Release(files + i);
	}
	free(files);
	files = NULL;
}

/* The full path of something that exists, free() it; NULL: there is none */
char *Java17FullName(const char *path) {
	char *name = malloc(512);
	BPTR lock;
	int ok = 0;

	if(!name) return NULL;
	lock = Lock((STRPTR)path, SHARED_LOCK);
	if(lock) ok = NameFromLock(lock, (STRPTR)name, 512);
	else if(IoErr() == ERROR_OBJECT_IN_USE) {
		// Somebody writes it: the name of its directory and its own
		char *part = (char *)FilePart((STRPTR)path);
		strncpy(name, path, 511);
		name[511] = 0;
		if(part - path < 512) name[part - path] = 0;
		lock = Lock((STRPTR)name, SHARED_LOCK);
		if(lock) ok = NameFromLock(lock, (STRPTR)name, 512) && AddPart((STRPTR)name, (STRPTR)part, 512);
	}
	if(lock) UnLock(lock);
	if(ok) return name;
	free(name);
	return NULL;
}

/**
 * Translates a path in place (it gets no longer): the last part with the name
 * of a volume is its beginning, "/Work:Java/x" and "/Work:Java/T:x". "." and
 * ".." go, "" is the current directory. "/" alone stays: all volumes.
 */
char *Java17Path(char *path) {
	char *in = path, *out = path, *start, *p, *end;

	for(p = path; *p; p++) if(*p == ':') {
		for(in = p; in > path && in[-1] != '/'; in--) ;
	}
	if(*in == '/') {
		while(in[1] == '/') in++;
		if(!in[1]) {
			strcpy(path, "/");
			return path;
		}
		// "/Work/x" without a colon: a volume as well
		in++;
		for(p = in; *p && *p != '/'; p++) *out++ = *p;
		*out++ = ':';
		in = p;
	}
	else if((p = strchr(in, ':')) != NULL) {
		memmove(path, in, p + 1 - in);
		out = path + (p + 1 - in);
		in = p + 1;
	}
	start = out;
	while(*in) {
		while(*in == '/') in++;
		for(end = in; *end && *end != '/'; end++) ;
		if(end - in == 2 && in[0] == '.' && in[1] == '.') {
			if(out > start) {
				while(out > start && *--out != '/') ;
			}
			else if(start == path || start[-1] != ':') {
				// AmigaDOS: a slash in front is the drawer above
				*out++ = '/';
				start = out;
			}
		}
		else if(end > in && !(end - in == 1 && *in == '.')) {
			if(out > start) *out++ = '/';
			memmove(out, in, end - in);
			out += end - in;
		}
		in = end;
	}
	*out = 0;
	return path;
}

/* A full path as Java sees it, "/Work:/Java/x": every drawer is a name of its own there. free() it */
char *Java17JavaPath(const char *path) {
	char *result = malloc(strlen(path) + 3), *out = result;

	if(!result) return NULL;
	*out++ = '/';
	while(*path) {
		*out++ = *path;
		if(*path++ == ':' && *path && *path != '/') *out++ = '/';
	}
	*out = 0;
	return result;
}

/* The path in a String for AmigaDOS, free() it. NULL: exception */
static char *PathArgument(JNIEnv *env, jstring string) {
	const char *text = string ? (*env)->GetStringUTFChars(env, string, NULL) : NULL;
	const unsigned char *from;
	char *path = text ? strdup(text) : NULL, *to = path;

	// Names are in ISO-8859-1 on the Amiga
	for(from = (const unsigned char *)text; path && *from; from++) {
		if((*from & 0xE0) == 0xC0 && from[1]) {
			*to++ = ((*from & 3) << 6) | (from[1] & 0x3F);
			from++;
		}
		else *to++ = *from;
	}
	if(path) *to = 0;
	if(text) (*env)->ReleaseStringUTFChars(env, string, text);
	if(!string) RaiseException(env, "java/lang/NullPointerException", NULL);
	else if(!path) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
	return path ? Java17Path(path) : NULL;
}

/* The path in a java.io.File */
char *Java17FilePath(JNIEnv *env, jobject file) {
	static jfieldID id = 0;

	if(!file) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return NULL;
	}
	if(!id) id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/File"), "path", "Ljava/lang/String;");
	return PathArgument(env, (jstring)FIELD(file, id));
}

/* A String in ISO-8859-1, as AmigaDOS has it */
static jstring NameString(JNIEnv *env, const char *name) {
	jchar chars[256];
	int n;

	for(n = 0; name[n] && n < 256; n++) chars[n] = (unsigned char)name[n];
	return (*env)->NewString(env, chars, n);
}

static void Error(JNIEnv *env, const char *path, int notFound) {
	char text[300] = "";
	LONG code = IoErr();

	if(path) {
		strncat(text, path, 200);
		strcat(text, " (");
	}
	Fault(code, NULL, (STRPTR)text + strlen(text), 80);
	if(path) strcat(text, ")");
	RaiseException(env, notFound ? "java/io/FileNotFoundException" : "java/io/IOException", text);
}

/* The number in the field fd of a stream or a file, NULL: closed */
static unsigned long *NumberOf(JNIEnv *env, jobject stream) {
	static jfieldID numberID = 0;
	jobject fd = (jobject)FIELD(stream, (*env)->GetFieldID(env, (*env)->GetObjectClass(env, stream), "fd", "Ljava/io/FileDescriptor;"));

	if(!numberID) numberID = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/FileDescriptor"), "fd", "I");
	return fd ? &FIELD(fd, numberID) : NULL;
}

static struct OpenFile *FileArgument(JNIEnv *env, struct MethodFrame *frame) {
	unsigned long *number = NumberOf(env, OBJ(0));
	struct OpenFile *f = number ? Java17File(*number) : NULL;

	if(!f || !f->file) {
		RaiseException(env, "java/io/IOException", "Stream Closed");
		return NULL;
	}
	return f;
}

/* Examines a file; 0: there is none */
int Java17Examine(const char *path, struct FileInfoBlock *fib) {
	BPTR lock;
	int ok;

	if(Java17IsRandom(path)) {
		memset(fib, 0, sizeof(*fib));
		fib->fib_DirEntryType = -3;
		return 1;
	}
	lock = Lock((STRPTR)path, SHARED_LOCK);
	ok = lock && Examine(lock, fib);

	if(lock) UnLock(lock);
	return ok;
}

static int IsDirectory(const char *path) {
	struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
	int is = fib && Java17Examine(path, fib) && fib->fib_DirEntryType > 0;

	if(fib) FreeDosObject(DOS_FIB, fib);
	return is;
}

static void Share(const char *path, int again);
static BPTR Empty(const char *path);

/*
 * Open(). Many programs never close a stream and open its file again later;
 * that works on other systems, but here the file is in use then. When this
 * program itself has it open, the garbage collector and the cleaner of Java
 * get a moment to close the streams that nobody has any more. If there is
 * still one, both share the file, as on other systems.
 */
BPTR Java17Open(JNIEnv *env, const char *path, LONG mode) {
	BPTR file = Open((STRPTR)path, mode);
	LONG error = IoErr();
	int i;

	if(file || error != ERROR_OBJECT_IN_USE || !Java17FileInUse(path)) {
		if(!file) SetIoErr(error);
		return file;
	}
	RunGC(env);
	for(i = 0; !file && i < 4; i++) {
		Delay(1);
		file = Open((STRPTR)path, mode);
	}
	if(!file && mode == MODE_NEWFILE) file = Empty(path);
	else for(i = 0; !file && i < 2; i++) {
		Share(path, i);
		file = Open((STRPTR)path, mode);
	}
	if(!file) SetIoErr(error);
	return file;
}

/* MODE_READWRITE should make a new file, too, but that of AROS only opens */
static BPTR OpenOrCreate(JNIEnv *env, const char *path) {
	BPTR file = Java17Open(env, path, MODE_READWRITE);
	if(!file && IoErr() == ERROR_OBJECT_NOT_FOUND) file = Open((STRPTR)path, MODE_NEWFILE);
	return file;
}

static void OpenIt(JNIEnv *env, struct MethodFrame *frame, int write, int appends, int create) {
	char *path = PathArgument(env, OBJ(1));
	unsigned long *number = NumberOf(env, OBJ(0));
	BPTR file;
	int n;

	if(!path) return;
	if(IsDirectory(path)) {
		SetIoErr(ERROR_OBJECT_WRONG_TYPE);
		file = 0;
	}
	else if(Java17IsRandom(path)) file = Open((STRPTR)"NIL:", MODE_NEWFILE);
	else if(write && !create) file = OpenOrCreate(env, path);
	else file = Java17Open(env, path, write ? MODE_NEWFILE : MODE_OLDFILE);
	if(!file) Error(env, path, 1);
	else {
		if(appends) Seek(file, 0, OFFSET_END);
		n = Java17NewNumber(file, path, appends);
		if(n >= 0 && number) {
			Java17File(n)->reads = !write;
			*number = n;
		}
		else {
			Close(file);
			RaiseException(env, "java/io/FileNotFoundException", "too many open files");
		}
	}
	free(path);
}

static NATIVE(OpenInput) { OpenIt(env, frame, 0, 0, 0); }
static NATIVE(OpenOutput) { OpenIt(env, frame, 1, ARG(2) != 0, !ARG(2)); }
/* RandomAccessFile: 1 = reading only */
static NATIVE(OpenRandom) { OpenIt(env, frame, !(ARG(2) & 1), 0, 0); }

static NATIVE(CloseDescriptor) {
	jfieldID id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/FileDescriptor"), "fd", "I");
	int number = FIELD(ARG(0), id);

	FIELD(ARG(0), id) = (unsigned long)-1;
	if(Java17IsNet(number)) Java17CloseNet(env, number);
	else Java17CloseNumber(number);
}

static NATIVE(CleanupClose) {
	if(Java17IsNet((long)ARG(0))) Java17CloseNet(env, ARG(0));
	else Java17CloseNumber(ARG(0));
}
static NATIVE(NoHandle) { RESULTLONG(-1); }

static NATIVE(GetAppend) {
	struct OpenFile *f = Java17File(ARG(0));
	RESULT(f ? f->appends : 0);
}

/*
 * Seek() takes long with the FFS: it follows the chain of blocks from the
 * start of the file, whether the new position is near or not. Reading on is
 * fast. So a file that is only open for reading has a window as soon as a
 * program goes to another place in it: the position of Java is only a number
 * then, and a little more is read than the program wants. That is never given
 * out twice, and not after this program has written a file: somebody else may
 * have changed what is there.
 */
#define WINDOW 8192
/* So far ahead it is faster to read on */
#define READ_ON(position) ((position) > 0x80000 ? (position) / 16 : 32768)

struct FileWindow {
	long position;		/* that of Java */
	long real;		/* that of AmigaDOS, -1: not known */
	long start, length;	/* what is in data */
	long given;		/* so much of data has been given out */
	long size;		/* of the file, when it was last asked */
	unsigned long written;
	char data[WINDOW];
};

static unsigned long written = 0;	/* how often a file has been written */
static struct SignalSemaphore *windowLock = NULL;

static int LockWindows(void) {
	Forbid();
	if(!windowLock && (windowLock = calloc(1, sizeof(struct SignalSemaphore))) != NULL) InitSemaphore(windowLock);
	Permit();
	if(windowLock) ObtainSemaphore(windowLock);
	return windowLock != NULL;
}

/* NULL: not possible with this file */
static struct FileWindow *WindowOf(struct OpenFile *f) {
	struct FileWindow *w;
	long at;

	if(f->window || !f->reads || f->random || !f->file || !LockWindows()) return f->window;
	if(!f->window && !IsInteractive(f->file) && (at = Seek(f->file, 0, OFFSET_CURRENT)) >= 0 && (w = calloc(1, sizeof(struct FileWindow))) != NULL) {
		w->position = w->real = at;
		f->window = w;
	}
	ReleaseSemaphore(windowLock);
	return f->window;
}

/* Waits half a second until no thread uses the file; then they wait until busy is 0 */
static int Hold(struct OpenFile *f) {
	int i, free = 0;

	for(i = 0; i < 25 && !free; i++) {
		Forbid();
		if(!f->busy && f->users && !f->closed && f->file) {
			f->busy = -1;
			free = 1;
		}
		Permit();
		if(!free) Delay(1);
	}
	return free;
}

/*
 * Not every file system can change the mode of an open file. Then a file that
 * we write is closed and opened again, as AmigaDOS lets others read and write
 * it, too, after MODE_OLDFILE.
 */
static void OpenAgain(struct OpenFile *f, const char *path) {
	long at;

	if(!Hold(f)) return;
	at = IsInteractive(f->file) ? -1 : Seek(f->file, 0, OFFSET_CURRENT);
	if(at >= 0) {
		Close(f->file);
		f->file = Open((STRPTR)path, MODE_OLDFILE);
		if(f->file) Seek(f->file, at, OFFSET_BEGINNING);
	}
	f->busy = 0;
}

/* Lets others open the files with this path that we have open, too */
static void Share(const char *path, int again) {
	char *want = Java17FullName(path), *has;
	struct OpenFile *f;
	int i;

	for(i = 3; want && files && i < FILE_COUNT; i++) {
		f = files + i;
		if(!f->users || !f->file) continue;
		has = Java17FullName(f->name);
		if(has && !strcasecmp(want, has)) {
			if(!again) ChangeMode(CHANGE_FH, f->file, SHARED_LOCK);
			else if(!f->reads) OpenAgain(f, has);
		}
		free(has);
	}
	free(want);
}

/*
 * Makes a file empty that we have open. SetFileSize() would do that, too, but
 * the FFS of AROS leaves a damaged file then. So all are closed, and opened
 * again when there is the new one; for Java, they are behind its end.
 */
static BPTR Empty(const char *path) {
	struct Held { struct OpenFile *f; long at; } *held = calloc(FILE_COUNT, sizeof(struct Held));
	char *want = Java17FullName(path), *has;
	struct OpenFile *f;
	int i, n = 0, ok = held && want && LockWindows();
	BPTR file = 0;

	if(ok) {
		for(i = 3; ok && i < FILE_COUNT; i++) {
			f = files + i;
			if(!f->users || !f->file) continue;
			has = Java17FullName(f->name);
			if(has && !strcasecmp(want, has)) {
				ok = Hold(f);
				if(ok) held[n++].f = f;
			}
			free(has);
		}
		for(i = 0; ok && i < n; i++) {
			held[i].at = Seek(held[i].f->file, 0, OFFSET_CURRENT);
			Close(held[i].f->file);
		}
		// (an open file with the mode of a new one is not for others)
		if(ok && (file = Open((STRPTR)want, MODE_NEWFILE)) != 0) {
			Close(file);
			file = Open((STRPTR)want, MODE_OLDFILE);
			written++;
		}
		for(i = 0; i < n; i++) {
			f = held[i].f;
			if(ok) {
				f->file = Open((STRPTR)want, MODE_OLDFILE);
				if(f->window) {
					f->window->real = f->file ? 0 : -1;
					f->window->size = 0;
				}
				else if(f->file && held[i].at > 0) {
					if(!file) Seek(f->file, held[i].at, OFFSET_BEGINNING);
					else if(!f->beyond) f->beyond = held[i].at;
				}
			}
			f->busy = 0;
		}
		ReleaseSemaphore(windowLock);
	}
	free(want);
	free(held);
	return file;
}

/* From where the file is now, at most length bytes */
static long ReadOn(struct OpenFile *f, struct FileWindow *w, void *data, long length) {
	long n = Read(f->file, data, length);

	w->real = n < 0 ? -1 : w->real + n;
	return n;
}

/* 1: the file is at this position, 0: it ends before that, -1: error */
static int GoTo(struct OpenFile *f, struct FileWindow *w, long position) {
	long n;

	w->length = 0;
	while(w->real >= 0 && position > w->real && position - w->real <= READ_ON(position)) {
		n = ReadOn(f, w, w->data, position - w->real > WINDOW ? WINDOW : position - w->real);
		if(n <= 0) return n;
	}
	if(w->real == position) return 1;
	// (not every file system refuses to go behind the end)
	if(position > w->size) {
		w->real = Seek(f->file, 0, OFFSET_END) < 0 ? -1 : Seek(f->file, 0, OFFSET_CURRENT);
		if(w->real < 0) return -1;
		w->size = w->real;
		if(position >= w->size) return 0;
	}
	w->real = Seek(f->file, position, OFFSET_BEGINNING) < 0 ? -1 : position;
	return w->real < 0 ? -1 : 1;
}

static long ReadWindow(struct OpenFile *f, struct FileWindow *w, char *data, long length, long position) {
	long n = 0, part;

	while(length > 0) {
		if(w->written != written || position < w->start + w->given || position >= w->start + w->length) {
			part = GoTo(f, w, position);
			if(part <= 0) return n ? n : part;
			if(length >= WINDOW) {
				part = ReadOn(f, w, data, length);
				return part < 0 && !n ? part : n + (part < 0 ? 0 : part);
			}
			w->written = written;
			part = ReadOn(f, w, w->data, WINDOW);
			if(part <= 0) return n ? n : part;
			w->start = position;
			w->length = part;
			w->given = 0;
		}
		part = w->start + w->length - position;
		if(part > length) part = length;
		memcpy(data, w->data + (position - w->start), part);
		w->given = position + part - w->start;
		data += part;
		position += part;
		length -= part;
		n += part;
	}
	return n;
}

/* Reads at this position. The position of Java does not change.
   -2: not possible with this file */
long Java17ReadAt(struct OpenFile *f, void *data, long length, long position) {
	struct FileWindow *w = WindowOf(f);
	long n;

	if(!w) return -2;
	ObtainSemaphore(windowLock);
	n = ReadWindow(f, w, data, length, position);
	ReleaseSemaphore(windowLock);
	return n;
}

/*
 * Java can go behind the end of a file, AmigaDOS cannot: "beyond" is the
 * position then. What is written there comes after zeros.
 */
long Java17Position(struct OpenFile *f) {
	long at;

	if(f->window) return f->window->position;
	if(f->beyond) return f->beyond;
	Java17Enter(f);
	at = Seek(f->file, 0, OFFSET_CURRENT);
	Java17Leave(f);
	return at;
}

long Java17Size(struct OpenFile *f) {
	long at;

	if(f->window) {
		ObtainSemaphore(windowLock);
		at = Seek(f->file, 0, OFFSET_END) < 0 ? -1 : Seek(f->file, 0, OFFSET_CURRENT);
		f->window->real = at;
		ReleaseSemaphore(windowLock);
		return at;
	}
	Java17Enter(f);
	at = Seek(f->file, 0, OFFSET_END);
	if(at >= 0) at = Seek(f->file, at, OFFSET_BEGINNING);
	Java17Leave(f);
	return at < 0 ? -1 : at;
}

int Java17Seek(struct OpenFile *f, long to) {
	struct FileWindow *w = to < 0 ? NULL : WindowOf(f);
	long size;

	if(w) {
		w->position = to;
		return 0;
	}
	size = Java17Size(f);
	if(size < 0 || to < 0) return -1;
	f->beyond = to > size ? to : 0;
	Java17Enter(f);
	size = Seek(f->file, to > size ? size : to, OFFSET_BEGINNING);
	Java17Leave(f);
	return size < 0 ? -1 : 0;
}

long Java17Read(struct OpenFile *f, void *data, long length) {
	long n;

	if(f->random) {
		Java17Random(data, length);
		return length;
	}
	if(f->window) {
		ObtainSemaphore(windowLock);
		n = ReadWindow(f, f->window, data, length, f->window->position);
		if(n > 0) f->window->position += n;
		ReleaseSemaphore(windowLock);
		return n;
	}
	if(f->beyond) return 0;
	Java17Enter(f);
	n = Read(f->file, data, length);
	Java17Leave(f);
	return n;
}

/* Writes zeros up to the position "to", which is behind the end */
static int Fill(struct OpenFile *f, long to) {
	static const char zeros[256];
	long n = Seek(f->file, 0, OFFSET_END) < 0 ? -1 : Seek(f->file, 0, OFFSET_CURRENT);

	if(n < 0) return -1;
	for(n = to - n; n > 0; n -= sizeof(zeros)) {
		long part = n < (long)sizeof(zeros) ? n : (long)sizeof(zeros);
		if(Write(f->file, (APTR)zeros, part) != part) return -1;
	}
	return 0;
}

long Java17Write(struct OpenFile *f, const void *data, long length) {
	long n = 0;

	written++;
	Java17Enter(f);
	if(f->appends) Seek(f->file, 0, OFFSET_END);
	else if(f->beyond && length > 0) n = Fill(f, f->beyond);
	if(n == 0) {
		f->beyond = 0;
		if(length > 0) n = Write(f->file, (APTR)data, length);
	}
	Java17Leave(f);
	return n;
}

/* The position stays, if the file is still that long */
int Java17SetSize(struct OpenFile *f, long size) {
	long at = Java17Position(f), now = Java17Size(f);

	if(at < 0 || now < 0) return -1;
	written++;
	Java17Enter(f);
	now = size > now ? Fill(f, size) : SetFileSize(f->file, size, OFFSET_BEGINNING);
	Java17Leave(f);
	if(now < 0) return -1;
	return Java17Seek(f, at > size ? size : at);
}

static NATIVE(ReadByte) {
	struct OpenFile *file = FileArgument(env, frame);
	unsigned char byte;
	long n;

	if(!file) return;
	n = Java17Read(file, &byte, 1);
	if(n < 0) Error(env, NULL, 0);
	else RESULT(n ? (long)byte : -1);
}

static int CheckRange(JNIEnv *env, struct MethodFrame *frame) {
	if(!ARG(1)) RaiseException(env, "java/lang/NullPointerException", NULL);
	else if((long)ARG(2) < 0 || (long)ARG(3) < 0 || (long)ARG(2) > LENGTH(ARG(1)) - (long)ARG(3))
		RaiseException(env, "java/lang/IndexOutOfBoundsException", NULL);
	else return 1;
	return 0;
}

/* readBytes(byte[], int, int) */
static NATIVE(ReadBytes) {
	struct OpenFile *file;
	long n;

	if(!CheckRange(env, frame)) return;
	if(!ARG(3)) {
		RESULT(0);
		return;
	}
	if(!(file = FileArgument(env, frame))) return;
	n = Java17Read(file, (char *)ELEMENTS(ARG(1)) + ARG(2), ARG(3));
	if(n < 0) Error(env, NULL, 0);
	else RESULT(n ? n : -1);
}

static void WriteIt(JNIEnv *env, struct OpenFile *file, const void *data, long length) {
	if(length > 0 && Java17Write(file, data, length) != length) Error(env, NULL, 0);
}

/* write(int, boolean append), write0(int) */
static NATIVE(WriteByte) {
	struct OpenFile *file = FileArgument(env, frame);
	unsigned char byte = ARG(1);

	if(file) WriteIt(env, file, &byte, 1);
}

/* writeBytes(byte[], int, int [, boolean append]) */
static NATIVE(WriteBytes) {
	struct OpenFile *file;

	if(!CheckRange(env, frame)) return;
	file = FileArgument(env, frame);
	if(file) WriteIt(env, file, (char *)ELEMENTS(ARG(1)) + ARG(2), ARG(3));
}

static NATIVE(Position) {
	struct OpenFile *file = FileArgument(env, frame);
	long n = file ? Java17Position(file) : 0;

	if(n < 0) Error(env, NULL, 0);
	else if(file) RESULTLONG(n);
}

static NATIVE(Length) {
	struct OpenFile *file = FileArgument(env, frame);
	long n = file ? Java17Size(file) : 0;

	if(n < 0) Error(env, NULL, 0);
	else if(file) RESULTLONG(n);
}

static NATIVE(SeekTo) {
	struct OpenFile *file = FileArgument(env, frame);

	if(file && (ARG(1) || Java17Seek(file, ARG(2)) < 0)) Error(env, NULL, 0);
}

static NATIVE(SetLength) {
	struct OpenFile *file = FileArgument(env, frame);

	if(file && (ARG(1) || Java17SetSize(file, ARG(2)) < 0)) Error(env, NULL, 0);
}

static NATIVE(Skip) {
	struct OpenFile *f = FileArgument(env, frame);
	BPTR file = f ? f->file : 0;
	long at, want, size;

	if(!file) return;
	at = Java17Position(f);
	size = at < 0 ? -1 : Java17Size(f);
	if(size < 0) {
		Error(env, NULL, 0);
		return;
	}
	// (AmigaDOS does not go behind the end)
	want = ARG(1) ? size - at : (long)ARG(2);
	if(want > size - at) want = size - at;
	if(f->window) f->window->position += want;
	else Seek(file, want, OFFSET_CURRENT);
	RESULTLONG(want);
}

static NATIVE(Available) {
	struct OpenFile *f = FileArgument(env, frame);
	BPTR file = f ? f->file : 0;
	long at, size;

	if(!file) return;
	if(IsInteractive(file)) {
		RESULT(WaitForChar(file, 0) ? 1 : 0);
		return;
	}
	at = Java17Position(f);
	size = at < 0 ? -1 : Java17Size(f);
	RESULT(size > at ? size - at : 0);
}

/* java.io.UnixFileSystem */

/* The full path without "." and "..", with a slash in front */
static NATIVE(Canonicalize) {
	char *path = PathArgument(env, OBJ(1)), *full;

	if(!path) return;
	full = Java17JavaPath(path[0] == '/' && !path[1] ? "" : path);
	if(full) {
		RESULT(NameString(env, full));
		free(full);
	}
	else RaiseException(env, "java/lang/OutOfMemoryError", NULL);
	free(path);
}

#define BA_EXISTS	1
#define BA_REGULAR	2
#define BA_DIRECTORY	4

static NATIVE(GetAttributes) {
	char *path = Java17FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	int result = 0;

	if(!path) return;
	if(path[0] == '/' && !path[1]) result = BA_EXISTS | BA_DIRECTORY;
	else if((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
		if(Java17Examine(path, fib)) result = BA_EXISTS | (fib->fib_DirEntryType > 0 ? BA_DIRECTORY : BA_REGULAR);
		// A file that somebody writes cannot be examined, but it is there
		else if(IoErr() == ERROR_OBJECT_IN_USE) result = BA_EXISTS | BA_REGULAR;
		FreeDosObject(DOS_FIB, fib);
	}
	free(path);
	RESULT(result);
}

static void FileValue(JNIEnv *env, struct MethodFrame *frame, int time) {
	char *path = Java17FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	jlong result = 0;

	if(!path) return;
	if((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
		if(Java17Examine(path, fib))
			result = !time ? (jlong)(unsigned long)fib->fib_Size :
				((jlong)fib->fib_Date.ds_Days * 86400 + fib->fib_Date.ds_Minute * 60 + AMIGA_EPOCH) * 1000 + fib->fib_Date.ds_Tick * 20;
		FreeDosObject(DOS_FIB, fib);
	}
	free(path);
	RESULTLONG(result);
}

static NATIVE(GetLength) { FileValue(env, frame, 0); }
static NATIVE(GetTime) { FileValue(env, frame, 1); }

/* checkAccess(File, int: 4 read, 2 write, 1 execute) */
static NATIVE(CheckAccess) {
	char *path = Java17FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	int result = 0;

	if(!path) return;
	if((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
		if(Java17Examine(path, fib)) result = !(ARG(2) & 2) || !(fib->fib_Protection & FIBF_WRITE);
		FreeDosObject(DOS_FIB, fib);
	}
	free(path);
	RESULT(result);
}

static NATIVE(Delete) {
	char *path = Java17FilePath(env, OBJ(1));

	if(!path) return;
	RESULT(Java17Delete(path));
	free(path);
}

static NATIVE(CreateDirectory) {
	char *path = Java17FilePath(env, OBJ(1));
	BPTR lock;

	if(!path) return;
	lock = CreateDir((STRPTR)path);
	if(lock) UnLock(lock);
	RESULT(lock ? 1 : 0);
	free(path);
}

static NATIVE(RenameTo) {
	char *from = Java17FilePath(env, OBJ(1)), *to = from ? Java17FilePath(env, OBJ(2)) : NULL;

	if(to) RESULT(Rename((STRPTR)from, (STRPTR)to) || (IoErr() == ERROR_OBJECT_EXISTS && Java17Replace(from, to)) ? 1 : 0);
	free(from);
	free(to);
}

/* createFileExclusively(String): false if there is such a file */
static NATIVE(CreateFile) {
	char *path = PathArgument(env, OBJ(1));
	BPTR lock, file;

	if(!path) return;
	lock = Lock((STRPTR)path, SHARED_LOCK);
	if(lock) {
		UnLock(lock);
		RESULT(0);
	}
	else {
		file = Open((STRPTR)path, MODE_NEWFILE);
		if(!file) Error(env, NULL, 0);
		else {
			Close(file);
			RESULT(1);
		}
	}
	free(path);
}

/* list(File): the names, null if it is no directory */
static NATIVE(ListFiles) {
	char *path = Java17FilePath(env, OBJ(1));
	struct FileInfoBlock *fib = path ? AllocDosObject(DOS_FIB, NULL) : NULL;
	BPTR lock = fib ? Lock((STRPTR)path, SHARED_LOCK) : 0;
	jclass string = (*env)->FindClass(env, "java/lang/String");
	jobjectArray result = NULL, larger;
	int n = 0;

	free(path);
	if(lock && Examine(lock, fib) && fib->fib_DirEntryType > 0) {
		result = (*env)->NewObjectArray(env, 32, string, NULL);
		while(result && ExNext(lock, fib)) {
			if(n == LENGTH(result)) {
				larger = (*env)->NewObjectArray(env, 2 * n, string, NULL);
				if(larger) memcpy(ELEMENTS(larger), ELEMENTS(result), n * sizeof(jobject));
				result = larger;
				if(!result) break;
			}
			((jobject *)ELEMENTS(result))[n++] = NameString(env, (char *)fib->fib_FileName);
		}
		larger = result ? (*env)->NewObjectArray(env, n, string, NULL) : NULL;
		if(larger) memcpy(ELEMENTS(larger), ELEMENTS(result), n * sizeof(jobject));
		result = larger;
	}
	if(lock) UnLock(lock);
	if(fib) FreeDosObject(DOS_FIB, fib);
	if(!(*env)->ExceptionOccurred(env)) RESULT(result);
}

static NATIVE(NameMax) { RESULTLONG(107); }

/*
 * The class path of the command line. There a path is one of AmigaDOS: a slash
 * in front is the drawer above. For Java it would be the root, so that such an
 * entry becomes a full path.
 */
char *Java17ClassPath(char *path) {
	char *result = calloc(1, 1), *entry, *end, *full, *longer;
	long length;

	for(entry = path; result; entry = end + 1) {
		for(end = entry; *end && *end != ','; end++) ;
		if(!(full = malloc(end - entry + 1))) break;
		memcpy(full, entry, end - entry);
		full[end - entry] = 0;
		if(*full == '/' && !strchr(full, ':')) {
			char *found = Java17FullName(full);

			if(found) {
				free(full);
				full = found;
			}
		}
		length = strlen(result);
		longer = realloc(result, length + strlen(full) + 2);
		if(longer) {
			strcpy(longer + length, full);
			if(*end) strcat(longer, ",");
		} else free(result);
		result = longer;
		free(full);
		if(!*end) return result ? result : path;
	}
	free(result);
	return path;
}

/* Tells what of a class path does not exist */
void Java17MissingPaths(const char *path) {
	const char *entry, *end;
	char name[512], given[512], *full;

	for(entry = path; *entry; entry = *end ? end + 1 : end) {
		for(end = entry; *end && *end != ','; end++) ;
		if(end == entry || end - entry >= sizeof(name)) continue;
		memcpy(name, entry, end - entry);
		name[end - entry] = 0;
		strcpy(given, name);
		Java17Path(name);
		if((full = Java17FullName(name))) free(full);
		else Printf("       (%s does not exist)\n", (STRPTR)given);	// (no %.*s there)
	}
}

/*
 * FileSystemPreferences.lockFile0(String, int permissions, boolean shared): a
 * number and the error. Two programs that write preferences at the same time
 * would otherwise want the same new file. It is always for one of them alone,
 * since an open file cannot be made into a shared one. Java tries it five times
 * within 1.5 seconds, but the first writing of a program takes 10 seconds on a
 * 68060, so each try waits 5 seconds, too.
 */
#define LOCK_TRIES 50
#define NO_LOCK 1	/* (never the number of a file, see Java17NewNumber()) */
#define UNIX_EAGAIN 11

static NATIVE(LockPreferences) {
	char *path = PathArgument(env, OBJ(0));
	jintArray result;
	jint number = NO_LOCK, error = 0;
	BPTR file = 0;
	int i;

	if(!path) return;
	for(i = 0; i < LOCK_TRIES && !(file = Open((STRPTR)path, MODE_NEWFILE)) && IoErr() == ERROR_OBJECT_IN_USE; i++) Delay(5);
	if(file) {
		number = Java17NewNumber(file, path, 0);
		if(number < 0) {
			Close(file);
			number = NO_LOCK;
		}
	}
	else if(i == LOCK_TRIES) {
		number = 0;
		error = UNIX_EAGAIN;
	}
	// (else nothing can be written there, and Java finds out itself)
	free(path);
	result = (*env)->NewIntArray(env, 2);
	if(result) {
		((jint *)ELEMENTS(result))[0] = number;
		((jint *)ELEMENTS(result))[1] = error;
	}
	RESULT(result);
}

/* unlockFile0(int number): 0 or the error */
static NATIVE(UnlockPreferences) {
	struct OpenFile *f = ARG(0) == NO_LOCK ? NULL : Java17File(ARG(0));

	if(f) Java17Release(f);
	RESULT(0);
}

#define INPUT(name, type, function) { "java/io/FileInputStream", name, type, function, SPECIAL }
#define OUTPUT(name, type, function) { "java/io/FileOutputStream", name, type, function, SPECIAL }
#define RANDOM(name, type, function) { "java/io/RandomAccessFile", name, type, function, SPECIAL }
#define DESCRIPTOR(name, type, function) { "java/io/FileDescriptor", name, type, function, SPECIAL }
#define UNIX(name, type, function) { "java/io/UnixFileSystem", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	DESCRIPTOR("initIDs", "()V", J17_Nothing),
	DESCRIPTOR("getHandle", "(I)J", NoHandle),
	DESCRIPTOR("getAppend", "(I)Z", GetAppend),
	DESCRIPTOR("close0", "()V", CloseDescriptor),
	DESCRIPTOR("sync", "()V", J17_Nothing),
	{ "java/io/FileCleanable", "cleanupClose0", "(IJ)V", CleanupClose, SPECIAL },
	INPUT("initIDs", "()V", J17_Nothing),
	INPUT("open0", "(Ljava/lang/String;)V", OpenInput),
	INPUT("read0", "()I", ReadByte),
	INPUT("readBytes", "([BII)I", ReadBytes),
	INPUT("length0", "()J", Length),
	INPUT("position0", "()J", Position),
	INPUT("skip0", "(J)J", Skip),
	INPUT("available0", "()I", Available),
	OUTPUT("initIDs", "()V", J17_Nothing),
	OUTPUT("open0", "(Ljava/lang/String;Z)V", OpenOutput),
	OUTPUT("write", "(IZ)V", WriteByte),
	OUTPUT("writeBytes", "([BIIZ)V", WriteBytes),
	RANDOM("initIDs", "()V", J17_Nothing),
	RANDOM("open0", "(Ljava/lang/String;I)V", OpenRandom),
	RANDOM("read0", "()I", ReadByte),
	RANDOM("readBytes", "([BII)I", ReadBytes),
	RANDOM("write0", "(I)V", WriteByte),
	RANDOM("writeBytes", "([BII)V", WriteBytes),
	RANDOM("getFilePointer", "()J", Position),
	RANDOM("seek0", "(J)V", SeekTo),
	RANDOM("length", "()J", Length),
	RANDOM("setLength", "(J)V", SetLength),
	UNIX("initIDs", "()V", J17_Nothing),
	UNIX("canonicalize0", "(Ljava/lang/String;)Ljava/lang/String;", Canonicalize),
	UNIX("getBooleanAttributes0", "(Ljava/io/File;)I", GetAttributes),
	UNIX("checkAccess", "(Ljava/io/File;I)Z", CheckAccess),
	UNIX("getLastModifiedTime", "(Ljava/io/File;)J", GetTime),
	UNIX("getLength", "(Ljava/io/File;)J", GetLength),
	UNIX("delete0", "(Ljava/io/File;)Z", Delete),
	UNIX("list", "(Ljava/io/File;)[Ljava/lang/String;", ListFiles),
	UNIX("createDirectory", "(Ljava/io/File;)Z", CreateDirectory),
	UNIX("createFileExclusively", "(Ljava/lang/String;)Z", CreateFile),
	UNIX("rename0", "(Ljava/io/File;Ljava/io/File;)Z", RenameTo),
	UNIX("getNameMax0", "(Ljava/lang/String;)J", NameMax),
	{ "java/util/prefs/FileSystemPreferences", "chmod", "(Ljava/lang/String;I)I", J17_Zero, SPECIAL },
	{ "java/util/prefs/FileSystemPreferences", "lockFile0", "(Ljava/lang/String;IZ)[I", LockPreferences, SPECIAL },
	{ "java/util/prefs/FileSystemPreferences", "unlockFile0", "(I)I", UnlockPreferences, SPECIAL },
	{ "java/io/Console", "encoding", "()Ljava/lang/String;", J17_Zero, SPECIAL },
	{ "java/io/Console", "ttyStatus", "()I", J17_Zero, SPECIAL },
};

struct JNINativeLibrary java17Files = { "java17Files", 1, COUNT(methods), methods };

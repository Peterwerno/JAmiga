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
 * java.nio.file and FileChannel. OpenJDK works with a Unix system (UnixPath,
 * UnixNativeDispatcher): this has what its system calls do, with AmigaDOS.
 * The numbers are those of Linux, they are constants in the classes.
 */

#include "java17.h"
#include <strings.h>

#define O_WRONLY	1
#define O_RDWR		2
#define O_CREAT		0100
#define O_EXCL		0200
#define O_TRUNC		01000
#define O_APPEND	02000

#define S_IFREG		0100000
#define S_IFDIR		0040000

enum {
	NO_PERMISSION = 1, NOT_FOUND = 2, IO_ERROR = 5, BAD_NUMBER = 9, NO_MEMORY = 12, NO_ACCESS = 13, BUSY = 16, EXISTS = 17,
	OTHER_VOLUME = 18, NO_DIRECTORY = 20, IS_DIRECTORY = 21, INVALID = 22, TOO_MANY = 24, DISK_FULL = 28, READ_ONLY = 30, NAME_TOO_LONG = 36,
	NO_FUNCTION = 38, NOT_EMPTY = 39, NOT_SUPPORTED = 95
};

static const struct { short dos, number; const char *text; } errors[] = {
	{ ERROR_OBJECT_NOT_FOUND, NOT_FOUND, "No such file or directory" },
	{ ERROR_DIR_NOT_FOUND, NOT_FOUND, NULL },
	{ ERROR_DEVICE_NOT_MOUNTED, NOT_FOUND, NULL },
	{ ERROR_OBJECT_EXISTS, EXISTS, "File exists" },
	{ ERROR_OBJECT_WRONG_TYPE, NO_DIRECTORY, "Not a directory" },
	{ ERROR_DIRECTORY_NOT_EMPTY, NOT_EMPTY, "Directory not empty" },
	{ ERROR_RENAME_ACROSS_DEVICES, OTHER_VOLUME, "Invalid cross-device link" },
	{ ERROR_DISK_FULL, DISK_FULL, "No space left on device" },
	{ ERROR_DISK_WRITE_PROTECTED, READ_ONLY, "Read-only file system" },
	{ ERROR_DISK_NOT_VALIDATED, READ_ONLY, NULL },
	{ ERROR_DELETE_PROTECTED, NO_ACCESS, "Permission denied" },
	{ ERROR_WRITE_PROTECTED, NO_ACCESS, NULL },
	{ ERROR_READ_PROTECTED, NO_ACCESS, NULL },
	{ ERROR_OBJECT_IN_USE, BUSY, "Device or resource busy" },
	{ ERROR_NO_FREE_STORE, NO_MEMORY, "Cannot allocate memory" },
	{ ERROR_INVALID_COMPONENT_NAME, INVALID, "Invalid argument" },
	{ ERROR_ACTION_NOT_KNOWN, NO_FUNCTION, "Function not implemented" },
	{ 0, IO_ERROR, "Input/output error" },
	{ 0, NO_PERMISSION, "Operation not permitted" },
	{ 0, BAD_NUMBER, "Bad file descriptor" },
	{ 0, IS_DIRECTORY, "Is a directory" },
	{ 0, TOO_MANY, "Too many open files" },
	{ 0, NAME_TOO_LONG, "File name too long" },
	{ 0, NOT_SUPPORTED, "Operation not supported" },
};

static int ErrorNow(void) {
	LONG code = IoErr();
	int i;

	for(i = 0; i < COUNT(errors); i++) if(code && errors[i].dos == code) return errors[i].number;
	return IO_ERROR;
}

/* throws a UnixException */
static void Fail(JNIEnv *env, int number) {
	jclass clazz = (*env)->FindClass(env, "sun/nio/fs/UnixException");
	jobject error;

	if(!clazz) return;
	if(!(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)clazz);
	error = (*env)->NewObject(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(I)V"), number);
	if(error) (*env)->Throw(env, (jthrowable)error);
}

static void FailIO(JNIEnv *env) {
	char text[100] = "";

	Fault(IoErr(), NULL, (STRPTR)text, sizeof(text));
	RaiseException(env, "java/io/IOException", text);
}

static jbyteArray Bytes(JNIEnv *env, const char *text) {
	int n = strlen(text);
	jbyteArray array = (*env)->NewByteArray(env, n);

	if(array) memcpy(ELEMENTS(array), text, n);
	return array;
}

/* The path at an address for AmigaDOS, free() it */
static char *PathAt(JNIEnv *env, unsigned long address) {
	char *path = strdup((char *)address);

	if(!path) Fail(env, NO_MEMORY);
	return path ? Java17Path(path) : NULL;
}

static int IsRoot(const char *path) { return path[0] == '/' && !path[1]; }

/* 1: a directory, 0: a file, -1: there is none, -2: there is one, but somebody writes it */
static int KindOf(const char *path, struct FileInfoBlock *result) {
	struct FileInfoBlock *fib;
	int kind = -1;

	if(IsRoot(path)) {
		if(result) memset(result, 0, sizeof(*result));
		return 1;
	}
	fib = AllocDosObject(DOS_FIB, NULL);
	if(!fib) return -1;
	if(Java17Examine(path, fib)) {
		kind = fib->fib_DirEntryType > 0;
		if(result) *result = *fib;
	}
	else if(IoErr() == ERROR_OBJECT_IN_USE) {
		struct OpenFile *f = Java17FileInUse(path);
		kind = -2;
		if(result && f && ExamineFH(f->file, fib)) {
			*result = *fib;
			kind = 0;
		}
	}
	FreeDosObject(DOS_FIB, fib);
	return kind;
}

/* open0(long path, int flags, int mode) */
static NATIVE(OpenFile) {
	char *path = PathAt(env, ARG(1));
	int flags = ARG(2), kind, number = -1, error = 0, new = 0;
	int writes = (flags & (O_WRONLY | O_RDWR)) != 0;
	BPTR file = 0;

	if(!path) return;
	kind = KindOf(path, NULL);
	if(kind == -1 && !(flags & O_CREAT)) error = ErrorNow();
	else if(kind != -1 && (flags & O_CREAT) && (flags & O_EXCL)) error = EXISTS;
	else if(kind == 1) {
		if(writes) error = IS_DIRECTORY;
	}
	else {
		new = kind == -1 || (writes && (flags & O_TRUNC));
		file = Java17IsRandom(path) ? Open((STRPTR)"NIL:", MODE_NEWFILE) : Java17Open(env, path, new ? MODE_NEWFILE : MODE_OLDFILE);
		if(!file) error = ErrorNow();
	}
	if(!error) {
		number = Java17NewNumber(file, path, (flags & O_APPEND) != 0);
		if(number >= 0) Java17File(number)->reads = !writes;
		else {
			if(file) Close(file);
			error = TOO_MANY;
		}
	}
	free(path);
	if(error) Fail(env, error);
	else RESULT(number);
}

static NATIVE(CloseFile) {
	if(Java17IsNet((long)ARG(0))) Java17CloseNet(env, ARG(0));
	else Java17CloseNumber(ARG(0));
}

/* The entry of the number in local 0 */
static struct OpenFile *Number(JNIEnv *env, int number) {
	struct OpenFile *f = Java17File(number);

	if(!f) Fail(env, BAD_NUMBER);
	return f;
}

static int DropMaps(struct OpenFile *f);

/* DeleteFile(). Unix deletes an open file at once, here it goes when it is
   closed; and nobody needs what a map would still write */
int Java17Delete(const char *path) {
	struct OpenFile *f;

	if(DeleteFile((STRPTR)path)) return 1;
	if(IoErr() != ERROR_OBJECT_IN_USE) return 0;
	f = Java17FileInUse(path);
	if(f && f->closed && DropMaps(f) && DeleteFile((STRPTR)path)) return 1;
	f = Java17FileInUse(path);
	if(f) f->pending |= PENDING_DELETE;
	else SetIoErr(ERROR_OBJECT_IN_USE);
	return f != NULL;
}

/* unlink0(long path), rmdir0(long path) */
static void DeleteIt(JNIEnv *env, struct MethodFrame *frame, int directory) {
	char *path = PathAt(env, ARG(1));
	int kind, error = 0;

	if(!path) return;
	kind = KindOf(path, NULL);
	if(kind == -1) error = ErrorNow();
	else if(directory && kind != 1) error = NO_DIRECTORY;
	else if(!directory && kind == 1) error = IS_DIRECTORY;
	else if(!Java17Delete(path)) error = ErrorNow();
	free(path);
	if(error) Fail(env, error);
}

static NATIVE(Unlink) { DeleteIt(env, frame, 0); }
static NATIVE(RemoveDirectory) { DeleteIt(env, frame, 1); }

/* After Rename() has failed because of a file that is there: replaces it, as Unix does */
int Java17Replace(char *from, char *to) {
	BPTR a, b;
	int same;

	if(KindOf(from, NULL) || KindOf(to, NULL)) return 0;
	a = Lock((STRPTR)from, SHARED_LOCK);
	b = Lock((STRPTR)to, SHARED_LOCK);
	same = a && b && SameLock(a, b) == LOCK_SAME;
	if(a) UnLock(a);
	if(b) UnLock(b);
	// (a file onto itself: nothing to do)
	return same || (Java17Delete(to) && Rename((STRPTR)from, (STRPTR)to));
}

/* rename0(long from, long to): replaces a file */
static NATIVE(RenameFile) {
	char *from = PathAt(env, ARG(1)), *to = from ? PathAt(env, ARG(3)) : NULL;
	int error = 0;

	if(to && !Rename((STRPTR)from, (STRPTR)to)) {
		error = ErrorNow();
		if(error == EXISTS && Java17Replace(from, to)) error = 0;
	}
	free(from);
	free(to);
	if(error) Fail(env, error);
}

static NATIVE(MakeDirectory) {
	char *path = PathAt(env, ARG(1));
	int error = 0;
	BPTR lock;

	if(!path) return;
	if(KindOf(path, NULL) != -1) error = EXISTS;
	else {
		lock = CreateDir((STRPTR)path);
		if(lock) UnLock(lock);
		else error = ErrorNow();
	}
	free(path);
	if(error) Fail(env, error);
}

/* realpath0(long path): the full path, with a slash in front */
static NATIVE(RealPath) {
	char *path = PathAt(env, ARG(1)), *full, *result;

	if(!path) return;
	full = IsRoot(path) ? strdup("") : Java17FullName(path);
	free(path);
	if(!full) {
		Fail(env, ErrorNow());
		return;
	}
	result = Java17JavaPath(full);
	if(result) RESULT(Bytes(env, result));
	else Fail(env, NO_MEMORY);
	free(result);
	free(full);
}

static NATIVE(CurrentDirectory) {
	char dir[256], *path;

	if(!NameFromLock(((struct Process *)FindTask(NULL))->pr_CurrentDir, (STRPTR)dir, sizeof(dir))) strcpy(dir, "SYS:");
	path = Java17JavaPath(dir);
	if(path) RESULT(Bytes(env, path));
	else Fail(env, NO_MEMORY);
	free(path);
}

/* Files have no number that is always the same: one from the full name */
static unsigned long HashOf(const char *text, const char *end, unsigned long hash) {
	for(; *text && text != end; text++) hash = hash * 31 + (*text >= 'A' && *text <= 'Z' ? *text + 32 : (unsigned char)*text);
	return hash;
}

static jlong FileNumber(const char *full) { return (jlong)(HashOf(full, NULL, 7) & 0x7FFFFFFF) << 32 | HashOf(full, NULL, 1); }
static jlong VolumeNumber(const char *full) { return HashOf(full, strchr(full, ':'), 1); }

static int ModeOf(const struct FileInfoBlock *fib, int directory) {
	long bits = fib->fib_Protection;
	int mode = 0;

	if(!(bits & FIBF_READ)) mode |= 0444;
	if(!(bits & FIBF_WRITE)) mode |= 0200;
	if(directory || !(bits & FIBF_EXECUTE)) mode |= 0111;
	return mode | (directory ? S_IFDIR : S_IFREG);
}

static void SetLongField(JNIEnv *env, jobject obj, const char *name, jlong value) {
	(*env)->SetLongField(env, obj, (*env)->GetFieldID(env, (*env)->GetObjectClass(env, obj), name, "J"), value);
}

/* Fills UnixFileAttributes; path is the name of the open file f, if there is one */
static void Attributes(JNIEnv *env, const char *path, struct OpenFile *f, jobject attributes) {
	static const char *times[] = { "st_atime_sec", "st_mtime_sec", "st_ctime_sec", "st_birthtime_sec" };
	static const char *parts[] = { "st_atime_nsec", "st_mtime_nsec", "st_ctime_nsec", "st_birthtime_nsec" };
	struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
	jclass clazz = (*env)->GetObjectClass(env, attributes);
	char *full;
	int kind, i;

	if(!fib) {
		Fail(env, NO_MEMORY);
		return;
	}
	kind = f && f->file ? (ExamineFH(f->file, fib) ? 0 : -1) : KindOf(path, fib);
	if(kind < 0) {
		i = kind == -1 ? ErrorNow() : BUSY;
		FreeDosObject(DOS_FIB, fib);
		Fail(env, i);
		return;
	}
	(*env)->SetIntField(env, attributes, (*env)->GetFieldID(env, clazz, "st_mode", "I"), ModeOf(fib, kind));
	(*env)->SetIntField(env, attributes, (*env)->GetFieldID(env, clazz, "st_nlink", "I"), 1);
	full = path ? Java17FullName(path) : NULL;
	if(full) {
		SetLongField(env, attributes, "st_ino", FileNumber(full));
		SetLongField(env, attributes, "st_dev", VolumeNumber(full));
	}
	free(full);
	SetLongField(env, attributes, "st_size", kind ? 0 : (unsigned long)fib->fib_Size);
	for(i = 0; i < COUNT(times); i++) {
		SetLongField(env, attributes, times[i], (jlong)fib->fib_Date.ds_Days * 86400 + fib->fib_Date.ds_Minute * 60 + fib->fib_Date.ds_Tick / TICKS_PER_SECOND + AMIGA_EPOCH);
		SetLongField(env, attributes, parts[i], (jlong)(fib->fib_Date.ds_Tick % TICKS_PER_SECOND) * 20000000);
	}
	FreeDosObject(DOS_FIB, fib);
}

/* stat0, lstat0(long path, UnixFileAttributes) */
static NATIVE(Stat) {
	char *path = PathAt(env, ARG(1));

	if(path) Attributes(env, path, NULL, OBJ(2));
	free(path);
}

static NATIVE(StatNumber) {
	struct OpenFile *f = Number(env, ARG(0));

	if(f) Attributes(env, f->name, f, OBJ(1));
}

/* stat1(long path): the mode only, 0: there is none */
static NATIVE(StatMode) {
	char *path = PathAt(env, ARG(1));
	struct FileInfoBlock *fib = path ? AllocDosObject(DOS_FIB, NULL) : NULL;
	int kind = fib ? KindOf(path, fib) : -1;

	if(!path) return;
	RESULT(kind == -1 ? 0 : kind == -2 ? S_IFREG | 0644 : ModeOf(fib, kind));
	if(fib) FreeDosObject(DOS_FIB, fib);
	free(path);
}

static NATIVE(FileExists) {
	char *path = PathAt(env, ARG(1));

	if(!path) return;
	RESULT(KindOf(path, NULL) != -1);
	free(path);
}

/* access0(long path, int: 4 read, 2 write, 1 execute) */
static NATIVE(Access) {
	char *path = PathAt(env, ARG(1));
	struct FileInfoBlock *fib = path ? AllocDosObject(DOS_FIB, NULL) : NULL;
	int kind, error = 0;

	if(!path) return;
	kind = fib ? KindOf(path, fib) : -1;
	if(kind == -1) error = ErrorNow();
	else if(kind >= 0 && ((ModeOf(fib, kind) >> 6) & ARG(2)) != ARG(2)) error = NO_ACCESS;
	if(fib) FreeDosObject(DOS_FIB, fib);
	free(path);
	if(error) Fail(env, error);
}

/* The mode or the time of a file; what is open for writing gets it when it is
   closed. Returns 0 or the error */
static int Change(const char *path, struct OpenFile *f, int mode, jlong time) {
	struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
	struct DateStamp date;
	int kind, error = 0, what = mode >= 0 ? PENDING_PROTECTION : PENDING_DATE;
	long bits = 0;

	if(!fib) return NO_MEMORY;
	kind = KindOf(path, fib);
	if(kind == -1) error = ErrorNow();
	else if(mode >= 0) {
		bits = (kind >= 0 ? fib->fib_Protection : 0) & ~(FIBF_READ | FIBF_WRITE | FIBF_EXECUTE | FIBF_DELETE);
		if(!(mode & 0400)) bits |= FIBF_READ;
		// (who may not write may still delete, as on Unix)
		if(!(mode & 0200)) bits |= FIBF_WRITE;
		if(!(mode & 0100)) bits |= FIBF_EXECUTE;
	}
	else {
		// Microseconds since 1970
		time -= (jlong)AMIGA_EPOCH * 1000000;
		if(time < 0) time = 0;
		date.ds_Days = time / 86400000000LL;
		time %= 86400000000LL;
		date.ds_Minute = time / 60000000;
		date.ds_Tick = time % 60000000 / 20000;
	}
	FreeDosObject(DOS_FIB, fib);
	if(!error && !(mode >= 0 ? SetProtection((STRPTR)path, bits) : SetFileDate((STRPTR)path, &date))) {
		if(!f || !f->file) f = IoErr() == ERROR_OBJECT_IN_USE ? Java17FileInUse(path) : NULL;
		if(!f) error = ErrorNow();
	}
	// (MorphOS allows it for an open file, too)
	else if(!error && !f) f = Java17FileInUse(path);
	// (closing a file that was written changes its date again)
	if(!error && f && f->file) {
		f->pending |= what;
		if(mode >= 0) f->protection = bits;
		else f->date = date;
	}
	return error;
}

static void ChangeOrFail(JNIEnv *env, const char *path, struct OpenFile *f, int mode, jlong time) {
	int error = Change(path, f, mode, time);
	if(error) Fail(env, error);
}

/* java.io.UnixFileSystem: setLastModifiedTime(File, long), in milliseconds */
static NATIVE(FileSetTime) {
	char *path = Java17FilePath(env, OBJ(1));

	if(path) RESULT(!Change(path, NULL, -1, ARGLONG(2) * 1000));
	free(path);
}

/* setPermission(File, int access, boolean enable, boolean ownerOnly) */
static NATIVE(FileSetPermission) {
	char *path = Java17FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	int bits = (ARG(2) & 7) << 6, mode, kind;

	if(!path) return;
	fib = AllocDosObject(DOS_FIB, NULL);
	kind = fib ? KindOf(path, fib) : -1;
	mode = kind < 0 ? 0 : ModeOf(fib, kind);
	if(fib) FreeDosObject(DOS_FIB, fib);
	RESULT(kind >= 0 && !Change(path, NULL, (ARG(3) ? mode | bits : mode & ~bits) & 0777, 0));
	free(path);
}

static NATIVE(FileSetReadOnly) {
	char *path = Java17FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	int mode, kind;

	if(!path) return;
	fib = AllocDosObject(DOS_FIB, NULL);
	kind = fib ? KindOf(path, fib) : -1;
	mode = kind < 0 ? 0 : ModeOf(fib, kind);
	if(fib) FreeDosObject(DOS_FIB, fib);
	RESULT(kind >= 0 && !Change(path, NULL, mode & 0577, 0));
	free(path);
}

/* getSpace(File, int: 0 all, 1 free, 2 free for this program) */
static NATIVE(FileSpace) {
	char *path = Java17FilePath(env, OBJ(1));
	struct InfoData *info;
	jlong result = 0;
	BPTR lock;

	if(!path) return;
	info = AllocVec(sizeof(struct InfoData), MEMF_PUBLIC | MEMF_CLEAR);
	lock = info ? Lock((STRPTR)path, ACCESS_READ) : 0;
	if(lock) {
		if(Info(lock, info)) result = (jlong)(unsigned long)(ARG(2) ? info->id_NumBlocks - info->id_NumBlocksUsed : info->id_NumBlocks) * (unsigned long)info->id_BytesPerBlock;
		UnLock(lock);
	}
	if(info) FreeVec(info);
	free(path);
	RESULTLONG(result);
}

/* chmod0(long path, int), fchmod(int, int) */
static NATIVE(SetFileMode) {
	char *path = PathAt(env, ARG(1));

	if(path) ChangeOrFail(env, path, NULL, ARG(2) & 0777, 0);
	free(path);
}

static NATIVE(SetModeNumber) {
	struct OpenFile *f = Number(env, ARG(0));

	if(f && f->name) ChangeOrFail(env, f->name, f, ARG(1) & 0777, 0);
}

/* utimes0(long path, long access, long modification) */
static NATIVE(SetTimes) {
	char *path = PathAt(env, ARG(1));

	if(path) ChangeOrFail(env, path, NULL, -1, ARGLONG(4));
	free(path);
}

/* A drawer that is read: all names at once, because they may be deleted meanwhile */
struct Directory { struct Directory *next; char name[1]; };

static NATIVE(OpenDirectory) {
	char *path = PathAt(env, ARG(1));
	struct FileInfoBlock *fib = path ? AllocDosObject(DOS_FIB, NULL) : NULL;
	struct Directory *first = calloc(1, sizeof(struct Directory)), *last = first;
	BPTR lock = fib && first ? Lock((STRPTR)path, SHARED_LOCK) : 0;
	int error = 0;

	if(!path) {
		free(first);
		return;
	}
	if(!fib || !first) error = NO_MEMORY;
	else if(IsRoot(path)) error = NO_ACCESS;
	else if(!lock || !Examine(lock, fib)) error = ErrorNow();
	else if(fib->fib_DirEntryType <= 0) error = NO_DIRECTORY;
	else while(ExNext(lock, fib)) {
		struct Directory *entry = malloc(sizeof(struct Directory) + strlen((char *)fib->fib_FileName));
		if(!entry) {
			error = NO_MEMORY;
			break;
		}
		strcpy(entry->name, (char *)fib->fib_FileName);
		entry->next = NULL;
		last->next = entry;
		last = entry;
	}
	if(lock) UnLock(lock);
	if(fib) FreeDosObject(DOS_FIB, fib);
	free(path);
	if(!error) {
		RESULTLONG((unsigned long)first);
		return;
	}
	for(; first; first = last) {
		last = first->next;
		free(first);
	}
	Fail(env, error);
}

/* readdir(long): the next name, null at the end */
static NATIVE(ReadDirectory) {
	struct Directory *dir = (struct Directory *)ARG(1), *entry = dir->next;

	if(entry) {
		dir->next = entry->next;
		RESULT(Bytes(env, entry->name));
		free(entry);
	}
	else RESULT(0);
}

static NATIVE(CloseDirectory) {
	struct Directory *dir = (struct Directory *)ARG(1), *next;

	for(; dir; dir = next) {
		next = dir->next;
		free(dir);
	}
}

/* read, write(int, long address, int length) */
static NATIVE(ReadNumber) {
	struct OpenFile *f = Number(env, ARG(0));
	long n;

	if(!f) return;
	n = f->file ? Java17Read(f, (void *)ARG(2), ARG(3)) : -1;
	if(n < 0) Fail(env, f->file ? ErrorNow() : IS_DIRECTORY);
	else RESULT(n);
}

static NATIVE(WriteNumber) {
	struct OpenFile *f = Number(env, ARG(0));
	long n;

	if(!f) return;
	n = f->file ? Java17Write(f, (void *)ARG(2), ARG(3)) : -1;
	if(n < 0) Fail(env, f->file ? ErrorNow() : IS_DIRECTORY);
	else RESULT(n);
}

/* transfer(int to, int from, long address of a flag that stops it) */
static NATIVE(CopyFile) {
	struct OpenFile *to = Number(env, ARG(0)), *from = to ? Number(env, ARG(1)) : NULL;
	volatile int *stop = (volatile int *)ARG(3);
	char *buffer = from ? malloc(32768) : NULL;
	int error = 0;
	long n = 0;

	if(!from) return;
	if(!buffer) error = NO_MEMORY;
	while(!error && (n = Java17Read(from, buffer, 32768)) > 0) {
		if(Java17Write(to, buffer, n) != n) error = ErrorNow();
		if(stop && *stop) error = 125;
	}
	if(!error && n < 0) error = ErrorNow();
	free(buffer);
	if(error) Fail(env, error);
}

/* There is one user, with the number 0 */
static NATIVE(NameOfUser) { RESULT(Bytes(env, "amiga")); }
static NATIVE(UserOfName) { RESULT(strcmp((char *)ARG(1), "amiga") ? -1 : 0); }

static NATIVE(ErrorText) {
	const char *text = "Unknown error";
	int i;

	for(i = 0; i < COUNT(errors); i++) if(errors[i].text && errors[i].number == (int)ARG(0)) text = errors[i].text;
	RESULT(Bytes(env, text));
}

static NATIVE(NotThere) { Fail(env, NO_FUNCTION); }
static NATIVE(NoAttributes) { Fail(env, NOT_SUPPORTED); }
static NATIVE(NoLink) { Fail(env, INVALID); }
static NATIVE(NoTable) { Fail(env, NOT_FOUND); }

/* sun.nio.ch: the channels of files (closing and writing are for sockets, too) */

static long NumberIn(JNIEnv *env, jobject descriptor) {
	static jfieldID id = 0;

	if(!id) id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/FileDescriptor"), "fd", "I");
	return FIELD(descriptor, id);
}

static struct OpenFile *Channel(JNIEnv *env, jobject descriptor) {
	struct OpenFile *f = Java17File(NumberIn(env, descriptor));

	if(!f || !f->file) {
		RaiseException(env, "java/io/IOException", f ? "Is a directory" : "Bad file descriptor");
		return NULL;
	}
	return f;
}

/* IOStatus */
#define IO_EOF (-1)
#define IO_THROWN (-5)

/* Reads or writes at a position and goes back to where the file was */
static long At(struct OpenFile *f, int writes, void *data, long length, long position) {
	static struct SignalSemaphore *lock = NULL;
	long old, n = -1;

	if(!writes && (n = Java17ReadAt(f, data, length, position)) != -2) return n;
	n = -1;
	Forbid();
	if(!lock && (lock = calloc(1, sizeof(struct SignalSemaphore))) != NULL) InitSemaphore(lock);
	Permit();
	if(!lock) return -1;
	ObtainSemaphore(lock);
	old = Java17Position(f);
	if(old >= 0 && !Java17Seek(f, position)) n = writes ? Java17Write(f, data, length) : Java17Read(f, data, length);
	if(old >= 0) Java17Seek(f, old);
	ReleaseSemaphore(lock);
	return n;
}

static long Moved(JNIEnv *env, long n, long wanted, int writes) {
	if(n < 0) {
		FailIO(env);
		return IO_THROWN;
	}
	return !n && wanted > 0 && !writes ? IO_EOF : n;
}

/* read0, write0(FileDescriptor, long address, int length), pread0, pwrite0(..., long position) */
static void MoveData(JNIEnv *env, struct MethodFrame *frame, int writes, int at) {
	struct OpenFile *f;
	long n;

	n = NumberIn(env, OBJ(0));
	if(!at && Java17IsNet(n)) {
		RESULT(Java17MoveNet(env, n, (void *)ARG(2), ARG(3), writes));
		return;
	}
	f = Channel(env, OBJ(0));
	if(!f) return;
	n = at ? At(f, writes, (void *)ARG(2), ARG(3), ARG(5)) : writes ? Java17Write(f, (void *)ARG(2), ARG(3)) : Java17Read(f, (void *)ARG(2), ARG(3));
	RESULT(Moved(env, n, ARG(3), writes));
}

static NATIVE(ChannelRead) { MoveData(env, frame, 0, 0); }
static NATIVE(ChannelWrite) { MoveData(env, frame, 1, 0); }
static NATIVE(ChannelReadAt) { MoveData(env, frame, 0, 1); }
static NATIVE(ChannelWriteAt) { MoveData(env, frame, 1, 1); }

/* readv0, writev0(FileDescriptor, long address of pairs of address and length, int count) */
static void MoveAll(JNIEnv *env, struct MethodFrame *frame, int writes) {
	struct OpenFile *f;
	unsigned long *part = (unsigned long *)ARG(2);
	long i, n = 0, all = 0, wanted = 0;

	if(Java17IsNet(NumberIn(env, OBJ(0)))) {
		RESULTLONG(Java17MoveNetParts(env, NumberIn(env, OBJ(0)), part, ARG(3), writes));
		return;
	}
	f = Channel(env, OBJ(0));
	if(!f) return;
	for(i = 0; i < (long)ARG(3); i++, part += 2) {
		wanted += part[1];
		n = writes ? Java17Write(f, (void *)part[0], part[1]) : Java17Read(f, (void *)part[0], part[1]);
		if(n > 0) all += n;
		if(n != (long)part[1]) break;
	}
	RESULTLONG(Moved(env, all ? all : n, wanted, writes));
}

static NATIVE(ChannelReadAll) { MoveAll(env, frame, 0); }
static NATIVE(ChannelWriteAll) { MoveAll(env, frame, 1); }

/* seek0(FileDescriptor, long): goes to a position or (negative) tells it */
static NATIVE(ChannelSeek) {
	struct OpenFile *f = Channel(env, OBJ(0));
	jlong to = ARGLONG(1), n;

	if(!f) return;
	n = to < 0 ? Java17Position(f) : to > 0x7FFFFFFF ? -1 : Java17Seek(f, to);
	if(n < 0) FailIO(env);
	else RESULTLONG(n);
}

static NATIVE(ChannelTruncate) {
	struct OpenFile *f = Channel(env, OBJ(0));

	if(!f) return;
	if(ARG(1) || Java17SetSize(f, ARG(2)) < 0) FailIO(env);
	else RESULT(0);
}

static NATIVE(ChannelSize) {
	struct OpenFile *f = Channel(env, OBJ(0));
	long n = f ? Java17Size(f) : 0;

	if(n < 0) FailIO(env);
	else if(f) RESULTLONG(n);
}

static NATIVE(ChannelClose) {
	jfieldID id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/FileDescriptor"), "fd", "I");

	if(Java17IsNet((long)FIELD(OBJ(0), id))) Java17CloseNet(env, FIELD(OBJ(0), id));
	else Java17CloseNumber(FIELD(OBJ(0), id));
	FIELD(OBJ(0), id) = (unsigned long)-1;
}

static NATIVE(GetNumber) { RESULT(FIELD(OBJ(0), (*env)->GetFieldID(env, (*env)->GetObjectClass(env, OBJ(0)), "fd", "I"))); }
static NATIVE(SetNumber) { FIELD(OBJ(0), (*env)->GetFieldID(env, (*env)->GetObjectClass(env, OBJ(0)), "fd", "I")) = ARG(1); }
static NATIVE(NumberLimit) { RESULT(256); }
static NATIVE(PartLimit) { RESULT(16); }
static NATIVE(Unsupported) { RESULT(-4); }
static NATIVE(Largest) { RESULT(0x7FFFFFFF); }
static NATIVE(Granularity) { RESULTLONG(4096); }

/* preClose0(): threads that wait for a socket come back */
static NATIVE(ChannelEnds) {
	long number = NumberIn(env, OBJ(0));

	if(Java17IsNet(number)) Java17EndNet(env, number);
}

static NATIVE(ThreadNow) { RESULTLONG((unsigned long)FindTask(NULL)); }

/* FileKey.init(FileDescriptor) */
static NATIVE(FileKeyNew) {
	struct OpenFile *f = Channel(env, OBJ(1));
	char *full = f && f->name ? Java17FullName(f->name) : NULL;

	if(full) {
		SetLongField(env, OBJ(0), "st_ino", FileNumber(full));
		SetLongField(env, OBJ(0), "st_dev", VolumeNumber(full));
	}
	free(full);
}

/*
 * transferTo0(FileDescriptor from, long position, long count, FileDescriptor to)
 *
 * The target may be a socket or a pipe, too. If it does not wait, it may take
 * only a part: the caller comes back with the rest.
 */
static NATIVE(TransferTo) {
	struct OpenFile *from = Channel(env, OBJ(1)), *to = NULL;
	long position = ARG(3), count = ARG(5), all = 0, n = 0, part = 0, net;
	char *buffer;

	if(!from) return;
	net = NumberIn(env, OBJ(6));
	if(!Java17IsNet(net) && !(to = Channel(env, OBJ(6)))) return;
	buffer = malloc(32768);
	if(!buffer) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	while(count > 0) {
		part = At(from, 0, buffer, count < 32768 ? count : 32768, position + all);
		if(part < 0 && !all) FailIO(env);
		n = part <= 0 ? part : to ? Java17Write(to, buffer, part) : Java17MoveNet(env, net, buffer, part, 1);
		if(n <= 0) break;
		all += n;
		count -= n;
		if(n < part) break;
	}
	free(buffer);
	if(n < 0 && !all) {
		if(to && part > 0) FailIO(env);
		// (the socket has raised its exception, or is full, which is no error)
		RESULTLONG(part > 0 && !to ? n : IO_THROWN);
	}
	else RESULTLONG(all);
}

/*
 * Parts of files in memory: there is no paging, so it is a copy. What was
 * changed goes into the file with force(), when Java gives the memory back and
 * at the end of the program.
 */
struct Map {
	struct Map *next;
	struct OpenFile *file;	/* NULL: is not written */
	char *data;
	long position, length;
};
static struct Map *maps = NULL;

static int WriteMap(struct Map *map, long from, long length) {
	if(!map->file || length <= 0) return 0;
	return At(map->file, 1, map->data + from, length, map->position + from) == length ? 0 : -1;
}

/* map0(int how, long position, long length, boolean): how 1: changes go into the file */
static NATIVE(MapFile) {
	struct OpenFile *f = Channel(env, (jobject)FIELD(OBJ(0), (*env)->GetFieldID(env, (*env)->GetObjectClass(env, OBJ(0)), "fd", "Ljava/io/FileDescriptor;")));
	struct Map *map;
	long length = ARG(5), n;

	if(!f) return;
	map = ARG(4) || length < 0 ? NULL : malloc(sizeof(struct Map));
	if(map) {
		map->data = calloc(1, length ? length : 1);
		if(!map->data) {
			free(map);
			map = NULL;
		}
	}
	if(!map) {
		RaiseException(env, "java/lang/OutOfMemoryError", "Map failed");
		return;
	}
	map->position = ARG(3);
	map->length = length;
	map->file = ARG(1) == 1 ? f : NULL;
	n = At(f, 0, map->data, length, map->position);
	if(n < 0) {
		FailIO(env);
		free(map->data);
		free(map);
		return;
	}
	Forbid();
	if(map->file) f->users++;
	map->next = maps;
	maps = map;
	Permit();
	RESULTLONG((unsigned long)map->data);
}

/* unmap0(long address, long length) */
static NATIVE(UnmapFile) {
	struct Map **p, *map = NULL;

	Forbid();
	for(p = &maps; *p; p = &(*p)->next) if((unsigned long)(*p)->data == ARG(1)) {
		map = *p;
		*p = map->next;
		break;
	}
	Permit();
	if(map) {
		WriteMap(map, 0, map->length);
		if(map->file) Java17Release(map->file);
		free(map->data);
		free(map);
	}
	RESULT(0);
}

/* The maps of a file go on without it. Returns 1 if there were any */
static int DropMaps(struct OpenFile *f) {
	struct Map *map;
	int count = 0, i;

	Forbid();
	for(map = maps; map; map = map->next) if(map->file == f) {
		map->file = NULL;
		count++;
	}
	Permit();
	for(i = 0; i < count; i++) Java17Release(f);
	return count != 0;
}

/* force0(FileDescriptor, long address, long length): the address can be a bit too low */
static NATIVE(ForceMap) {
	unsigned long from = ARG(2), to = from + ARG(4), start, end;
	struct Map *map;

	for(map = maps; map; map = map->next) {
		start = (unsigned long)map->data;
		end = start + map->length;
		if(to <= start || from >= end) continue;
		if(from > start) start = from;
		if(to < end) end = to;
		if(WriteMap(map, start - (unsigned long)map->data, end - start) < 0) {
			FailIO(env);
			return;
		}
	}
}

static NATIVE(MapLoaded) { RESULT(1); }

/* At the end of the program */
void Java17WriteMaps(void) {
	struct Map *map;

	for(map = maps; map; map = map->next) WriteMap(map, 0, map->length);
}

/* jdk.internal.loader.NativeLibraries: those of java.base are in the program */

/* findBuiltinLib("zip.library"): the name, or null */
static NATIVE(FindBuiltin) {
	static const char *known[] = { "java.library", "zip.library", "nio.library", "net.library", "jimage.library", "verify.library",
		"awt.library", "fontmanager.library", "javajpeg.library", "lcms.library", "mlib_image.library", "jsound.library", "prefs.library", "management.library", "management_ext.library", "rmi.library",
		"javasound.library", "javaprint.library" };
	const char *name = OBJ(0) ? (*env)->GetStringUTFChars(env, OBJ(0), NULL) : NULL;
	int i, found = 0;

	for(i = 0; name && i < COUNT(known); i++) if(!strcmp(name, known[i])) found = 1;
	if(name) (*env)->ReleaseStringUTFChars(env, OBJ(0), name);
	RESULT(found ? OBJ(0) : NULL);
}

/* load(NativeLibraryImpl, String name, boolean builtin, ...). Most are always there,
   but sound and printing start with the first class that needs them */
static NATIVE(LoadLibrary) {
	jclass clazz = (*env)->GetObjectClass(env, OBJ(0));
	const char *name;

	if(!ARG(2)) {
		RESULT(0);
		return;
	}
	name = (*env)->GetStringUTFChars(env, OBJ(1), NULL);
	if(name) {
		if(!strcmp(name, "javasound.library") || !strcmp(name, "javaprint.library")) RegisterLibrary((JavaVM *)(*env)->reserved0, name);
		(*env)->ReleaseStringUTFChars(env, OBJ(1), name);
	}
	(*env)->SetLongField(env, OBJ(0), (*env)->GetFieldID(env, clazz, "handle", "J"), 1);
	(*env)->SetIntField(env, OBJ(0), (*env)->GetFieldID(env, clazz, "jniVersion", "I"), 0x00010008);
	RESULT(1);
}

/* jdk.internal.perf.Perf: counters that nobody reads. createLong(String, int, int, long) */
static NATIVE(NewCounter) {
	jclass clazz = (*env)->FindClass(env, "java/nio/DirectByteBuffer");
	jlong *counter = calloc(1, sizeof(jlong));

	if(!clazz || !counter) return;
	if(!(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)clazz);
	*counter = ARGLONG(4);
	RESULT((*env)->NewObject(env, clazz, (*env)->GetMethodID(env, clazz, "<init>", "(JI)V"), (jlong)(unsigned long)counter, 8));
}

#define UNIX(name, type, function) { "sun/nio/fs/UnixNativeDispatcher", name, type, function, SPECIAL }
#define FILES(name, type, function) { "sun/nio/ch/FileDispatcherImpl", name, "(Ljava/io/FileDescriptor;" type, function, SPECIAL }
#define CHANNEL(name, type, function) { "sun/nio/ch/FileChannelImpl", name, type, function, SPECIAL }
#define IOUTIL(name, type, function) { "sun/nio/ch/IOUtil", name, type, function, SPECIAL }
#define MAPPED(name, type, function) { "java/nio/MappedMemoryUtils", name, type, function, SPECIAL }
#define LIBRARIES(name, type, function) { "jdk/internal/loader/NativeLibraries", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	UNIX("init", "()I", J17_Zero),
	UNIX("getcwd", "()[B", CurrentDirectory),
	UNIX("dup", "(I)I", NotThere),
	UNIX("open0", "(JII)I", OpenFile),
	UNIX("close0", "(I)V", CloseFile),
	UNIX("link0", "(JJ)V", NotThere),
	UNIX("unlink0", "(J)V", Unlink),
	UNIX("mknod0", "(JIJ)V", NotThere),
	UNIX("rename0", "(JJ)V", RenameFile),
	UNIX("mkdir0", "(JI)V", MakeDirectory),
	UNIX("rmdir0", "(J)V", RemoveDirectory),
	UNIX("readlink0", "(J)[B", NoLink),
	UNIX("realpath0", "(J)[B", RealPath),
	UNIX("symlink0", "(JJ)V", NotThere),
	UNIX("stat0", "(JLsun/nio/fs/UnixFileAttributes;)V", Stat),
	UNIX("stat1", "(J)I", StatMode),
	UNIX("lstat0", "(JLsun/nio/fs/UnixFileAttributes;)V", Stat),
	UNIX("fstat", "(ILsun/nio/fs/UnixFileAttributes;)V", StatNumber),
	UNIX("chown0", "(JII)V", J17_Nothing),
	UNIX("lchown0", "(JII)V", J17_Nothing),
	UNIX("fchown", "(III)V", J17_Nothing),
	UNIX("chmod0", "(JI)V", SetFileMode),
	UNIX("fchmod", "(II)V", SetModeNumber),
	UNIX("utimes0", "(JJJ)V", SetTimes),
	UNIX("opendir0", "(J)J", OpenDirectory),
	UNIX("closedir", "(J)V", CloseDirectory),
	UNIX("readdir", "(J)[B", ReadDirectory),
	UNIX("read", "(IJI)I", ReadNumber),
	UNIX("write", "(IJI)I", WriteNumber),
	UNIX("access0", "(JI)V", Access),
	UNIX("exists0", "(J)Z", FileExists),
	UNIX("getpwuid", "(I)[B", NameOfUser),
	UNIX("getgrgid", "(I)[B", NameOfUser),
	UNIX("getpwnam0", "(J)I", UserOfName),
	UNIX("getgrnam0", "(J)I", UserOfName),
	UNIX("statvfs0", "(JLsun/nio/fs/UnixFileStoreAttributes;)V", NotThere),
	UNIX("strerror", "(I)[B", ErrorText),
	UNIX("fgetxattr0", "(IJJI)I", NoAttributes),
	UNIX("fsetxattr0", "(IJJI)V", NoAttributes),
	UNIX("fremovexattr0", "(IJ)V", NoAttributes),
	UNIX("flistxattr", "(IJI)I", NoAttributes),
	{ "sun/nio/fs/LinuxNativeDispatcher", "init", "()V", J17_Nothing, SPECIAL },
	{ "sun/nio/fs/LinuxNativeDispatcher", "setmntent0", "(JJ)J", NoTable, SPECIAL },
	{ "sun/nio/fs/UnixCopyFile", "transfer", "(IIJ)V", CopyFile, SPECIAL },
	FILES("read0", "JI)I", ChannelRead),
	FILES("pread0", "JIJ)I", ChannelReadAt),
	FILES("readv0", "JI)J", ChannelReadAll),
	FILES("write0", "JI)I", ChannelWrite),
	FILES("pwrite0", "JIJ)I", ChannelWriteAt),
	FILES("writev0", "JI)J", ChannelWriteAll),
	FILES("force0", "Z)I", J17_Zero),
	FILES("seek0", "J)J", ChannelSeek),
	FILES("truncate0", "J)I", ChannelTruncate),
	FILES("size0", ")J", ChannelSize),
	FILES("lock0", "ZJJZ)I", J17_Zero),
	FILES("release0", "JJ)V", J17_Nothing),
	FILES("close0", ")V", ChannelClose),
	FILES("preClose0", ")V", ChannelEnds),
	FILES("setDirect0", ")I", Unsupported),
	{ "sun/nio/ch/FileDispatcherImpl", "closeIntFD", "(I)V", CloseFile, SPECIAL },
	{ "sun/nio/ch/FileDispatcherImpl", "canTransferToFromOverlappedMap0", "()Z", J17_Zero, SPECIAL },
	{ "sun/nio/ch/FileDispatcherImpl", "init", "()V", J17_Nothing, SPECIAL },
	CHANNEL("initIDs", "()J", Granularity),
	CHANNEL("maxDirectTransferSize0", "()I", Largest),
	CHANNEL("transferTo0", "(Ljava/io/FileDescriptor;JJLjava/io/FileDescriptor;)J", TransferTo),
	CHANNEL("map0", "(IJJZ)J", MapFile),
	CHANNEL("unmap0", "(JJ)I", UnmapFile),
	MAPPED("isLoaded0", "(JJJ)Z", MapLoaded),
	MAPPED("load0", "(JJ)V", J17_Nothing),
	MAPPED("unload0", "(JJ)V", J17_Nothing),
	MAPPED("force0", "(Ljava/io/FileDescriptor;JJ)V", ForceMap),
	IOUTIL("initIDs", "()V", J17_Nothing),
	IOUTIL("iovMax", "()I", PartLimit),
	IOUTIL("fdLimit", "()I", NumberLimit),
	IOUTIL("fdVal", "(Ljava/io/FileDescriptor;)I", GetNumber),
	IOUTIL("setfdVal", "(Ljava/io/FileDescriptor;I)V", SetNumber),
	{ "sun/nio/ch/NativeThread", "init", "()V", J17_Nothing, SPECIAL },
	{ "java/io/UnixFileSystem", "setLastModifiedTime", "(Ljava/io/File;J)Z", FileSetTime, SPECIAL },
	{ "java/io/UnixFileSystem", "setPermission", "(Ljava/io/File;IZZ)Z", FileSetPermission, SPECIAL },
	{ "java/io/UnixFileSystem", "setReadOnly", "(Ljava/io/File;)Z", FileSetReadOnly, SPECIAL },
	{ "java/io/UnixFileSystem", "getSpace", "(Ljava/io/File;I)J", FileSpace, SPECIAL },
	{ "sun/nio/ch/NativeThread", "current", "()J", ThreadNow, SPECIAL },
	{ "sun/nio/ch/NativeThread", "signal", "(J)V", J17_Nothing, SPECIAL },
	{ "sun/nio/ch/NativeThread", "supportPendingSignals0", "()Z", J17_Zero, SPECIAL },
	{ "sun/nio/ch/FileKey", "initIDs", "()V", J17_Nothing, SPECIAL },
	{ "sun/nio/ch/FileKey", "init", "(Ljava/io/FileDescriptor;)V", FileKeyNew, SPECIAL },
	{ "jdk/internal/perf/Perf", "registerNatives", "()V", J17_Nothing, SPECIAL },
	{ "jdk/internal/perf/Perf", "createLong", "(Ljava/lang/String;IIJ)Ljava/nio/ByteBuffer;", NewCounter, SPECIAL },
	{ "jdk/internal/jimage/NativeImageBuffer", "getNativeMap", "(Ljava/lang/String;)Ljava/nio/ByteBuffer;", J17_Zero, SPECIAL },
	{ "sun/rmi/transport/GC", "maxObjectInspectionAge", "()J", J17_ZeroLong, SPECIAL },
	LIBRARIES("findBuiltinLib", "(Ljava/lang/String;)Ljava/lang/String;", FindBuiltin),
	LIBRARIES("load", "(Ljdk/internal/loader/NativeLibraries$NativeLibraryImpl;Ljava/lang/String;ZZZ)Z", LoadLibrary),
	LIBRARIES("unload", "(Ljava/lang/String;ZZJ)V", J17_Nothing),
	LIBRARIES("findEntry0", "(Ljdk/internal/loader/NativeLibraries$NativeLibraryImpl;Ljava/lang/String;)J", J17_ZeroLong),
};

struct JNINativeLibrary java17Nio = { "java17Nio", 1, COUNT(methods), methods };

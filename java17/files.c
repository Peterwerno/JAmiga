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

/* The open files: Java numbers them (0 to 2 are those of the Shell) */
static BPTR *files = NULL;
static unsigned char *append = NULL;
static int fileCount = 0;

static int NewNumber(BPTR file, int appends) {
	int i, n = -1;

	Forbid();
	if(!files) {
		files = calloc(256, sizeof(BPTR));
		append = calloc(256, 1);
		fileCount = files && append ? 256 : 0;
		if(fileCount) {
			files[0] = Input();
			files[1] = files[2] = Output();
		}
	}
	for(i = 3; file && i < fileCount && n < 0; i++) {
		if(files[i]) continue;
		files[i] = file;
		append[i] = appends;
		n = i;
	}
	Permit();
	return n;
}

static BPTR FileOf(int number) {
	if(!files) NewNumber(0, 0);
	return number >= 0 && number < fileCount ? files[number] : 0;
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
static char *FilePath(JNIEnv *env, jobject file) {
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

static BPTR FileArgument(JNIEnv *env, struct MethodFrame *frame) {
	unsigned long *number = NumberOf(env, OBJ(0));
	BPTR file = number ? FileOf(*number) : 0;

	if(!file) RaiseException(env, "java/io/IOException", "Stream Closed");
	return file;
}

/* Examines a file; 0: there is none */
static int ExaminePath(const char *path, struct FileInfoBlock *fib) {
	BPTR lock = Lock((STRPTR)path, SHARED_LOCK);
	int ok = lock && Examine(lock, fib);

	if(lock) UnLock(lock);
	return ok;
}

static int IsDirectory(const char *path) {
	struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
	int is = fib && ExaminePath(path, fib) && fib->fib_DirEntryType > 0;

	if(fib) FreeDosObject(DOS_FIB, fib);
	return is;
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
	else file = Open((STRPTR)path, !write ? MODE_OLDFILE : create ? MODE_NEWFILE : MODE_READWRITE);
	if(!file) Error(env, path, 1);
	else {
		if(appends) Seek(file, 0, OFFSET_END);
		n = NewNumber(file, appends);
		if(n >= 0 && number) *number = n;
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

static void CloseNumber(int number) {
	BPTR file = 0;

	Forbid();
	if(number > 2 && number < fileCount) {
		file = files[number];
		files[number] = 0;
	}
	Permit();
	if(file) Close(file);
}

static NATIVE(CloseDescriptor) {
	jfieldID id = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/io/FileDescriptor"), "fd", "I");
	int number = FIELD(ARG(0), id);

	FIELD(ARG(0), id) = (unsigned long)-1;
	CloseNumber(number);
}

static NATIVE(CleanupClose) { CloseNumber(ARG(0)); }
static NATIVE(NoHandle) { RESULTLONG(-1); }

static NATIVE(GetAppend) {
	FileOf(0);
	RESULT(ARG(0) < (unsigned long)fileCount ? append[ARG(0)] : 0);
}

static NATIVE(ReadByte) {
	BPTR file = FileArgument(env, frame);
	unsigned char byte;
	long n;

	if(!file) return;
	n = Read(file, &byte, 1);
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
	BPTR file;
	long n;

	if(!CheckRange(env, frame)) return;
	if(!ARG(3)) {
		RESULT(0);
		return;
	}
	if(!(file = FileArgument(env, frame))) return;
	n = Read(file, (char *)ELEMENTS(ARG(1)) + ARG(2), ARG(3));
	if(n < 0) Error(env, NULL, 0);
	else RESULT(n ? n : -1);
}

static void WriteIt(JNIEnv *env, BPTR file, const void *data, long length, int appends) {
	if(appends) Seek(file, 0, OFFSET_END);
	if(length > 0 && Write(file, (APTR)data, length) != length) Error(env, NULL, 0);
}

/* write(int, boolean append), write0(int) */
static NATIVE(WriteByte) {
	BPTR file = FileArgument(env, frame);
	unsigned char byte = ARG(1);

	if(file) WriteIt(env, file, &byte, 1, 0);
}

/* writeBytes(byte[], int, int [, boolean append]) */
static NATIVE(WriteBytes) {
	BPTR file;

	if(!CheckRange(env, frame)) return;
	file = FileArgument(env, frame);
	if(file) WriteIt(env, file, (char *)ELEMENTS(ARG(1)) + ARG(2), ARG(3), 0);
}

static NATIVE(Position) {
	BPTR file = FileArgument(env, frame);
	long n = file ? Seek(file, 0, OFFSET_CURRENT) : 0;

	if(n < 0) Error(env, NULL, 0);
	else if(file) RESULTLONG(n);
}

static long SizeOf(BPTR file) {
	long at = Seek(file, 0, OFFSET_END), size;

	if(at < 0) return -1;
	size = Seek(file, at, OFFSET_BEGINNING);
	return size;
}

static NATIVE(Length) {
	BPTR file = FileArgument(env, frame);
	long n = file ? SizeOf(file) : 0;

	if(n < 0) Error(env, NULL, 0);
	else if(file) RESULTLONG(n);
}

static NATIVE(SeekTo) {
	BPTR file = FileArgument(env, frame);

	if(file && (ARG(1) || Seek(file, ARG(2), OFFSET_BEGINNING) < 0)) Error(env, NULL, 0);
}

static NATIVE(SetLength) {
	BPTR file = FileArgument(env, frame);

	if(file && SetFileSize(file, ARG(2), OFFSET_BEGINNING) < 0) Error(env, NULL, 0);
}

static NATIVE(Skip) {
	BPTR file = FileArgument(env, frame);
	long at, want, size;

	if(!file) return;
	at = Seek(file, 0, OFFSET_CURRENT);
	size = at < 0 ? -1 : SizeOf(file);
	if(size < 0) {
		Error(env, NULL, 0);
		return;
	}
	// (AmigaDOS does not go behind the end)
	want = ARG(1) ? size - at : (long)ARG(2);
	if(want > size - at) want = size - at;
	Seek(file, want, OFFSET_CURRENT);
	RESULTLONG(want);
}

static NATIVE(Available) {
	BPTR file = FileArgument(env, frame);
	long at, size;

	if(!file) return;
	if(IsInteractive(file)) {
		RESULT(WaitForChar(file, 0) ? 1 : 0);
		return;
	}
	at = Seek(file, 0, OFFSET_CURRENT);
	size = at < 0 ? -1 : SizeOf(file);
	RESULT(size > at ? size - at : 0);
}

/* java.io.UnixFileSystem */

/* The full path without "." and "..", with a slash in front */
static NATIVE(Canonicalize) {
	char *path = PathArgument(env, OBJ(1)), *full;

	if(!path) return;
	full = malloc(strlen(path) + 2);
	if(full) {
		full[0] = '/';
		strcpy(full + 1, path[0] == '/' && !path[1] ? "" : path);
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
	char *path = FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	int result = 0;

	if(!path) return;
	if(path[0] == '/' && !path[1]) result = BA_EXISTS | BA_DIRECTORY;
	else if((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
		if(ExaminePath(path, fib)) result = BA_EXISTS | (fib->fib_DirEntryType > 0 ? BA_DIRECTORY : BA_REGULAR);
		FreeDosObject(DOS_FIB, fib);
	}
	free(path);
	RESULT(result);
}

#define AMIGA_EPOCH	252460800	/* 1978 instead of 1970, in seconds */

static void FileValue(JNIEnv *env, struct MethodFrame *frame, int time) {
	char *path = FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	jlong result = 0;

	if(!path) return;
	if((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
		if(ExaminePath(path, fib))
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
	char *path = FilePath(env, OBJ(1));
	struct FileInfoBlock *fib;
	int result = 0;

	if(!path) return;
	if((fib = AllocDosObject(DOS_FIB, NULL)) != NULL) {
		if(ExaminePath(path, fib)) result = !(ARG(2) & 2) || !(fib->fib_Protection & FIBF_WRITE);
		FreeDosObject(DOS_FIB, fib);
	}
	free(path);
	RESULT(result);
}

static NATIVE(Delete) {
	char *path = FilePath(env, OBJ(1));

	if(!path) return;
	RESULT(DeleteFile((STRPTR)path) ? 1 : 0);
	free(path);
}

static NATIVE(CreateDirectory) {
	char *path = FilePath(env, OBJ(1));
	BPTR lock;

	if(!path) return;
	lock = CreateDir((STRPTR)path);
	if(lock) UnLock(lock);
	RESULT(lock ? 1 : 0);
	free(path);
}

static NATIVE(RenameTo) {
	char *from = FilePath(env, OBJ(1)), *to = from ? FilePath(env, OBJ(2)) : NULL;

	if(to) RESULT(Rename((STRPTR)from, (STRPTR)to) ? 1 : 0);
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
	char *path = FilePath(env, OBJ(1));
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
	{ "java/io/Console", "encoding", "()Ljava/lang/String;", J17_Zero, SPECIAL },
	{ "java/io/Console", "ttyStatus", "()I", J17_Zero, SPECIAL },
};

struct JNINativeLibrary java17Files = { "java17Files", 1, COUNT(methods), methods };

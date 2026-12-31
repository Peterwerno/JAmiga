/*
 * File:    java17/cmm.c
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
 * Colour profiles (ICC): sun.java2d.cmm.lcms, with the library Little CMS in
 * java17/lcms.
 */

#include "draw.h"
#undef T_FLOAT	/* java17.h has another one */
#include "lcms/lcms2.h"

/* The place of a field, looked up once */
#define FIND(variable, clazz, name, type) if(!(variable)) (variable) = FieldOf(env, clazz, name, type)
#define LCMS "sun/java2d/cmm/lcms/LCMS"
#define LAYOUT "sun/java2d/cmm/lcms/LCMSImageLayout"
#define HEADER 128	/* bytes; the number of tags and 12 bytes for each follow */
#define TAG_HEAD 0x68656164	/* 'head': the header as if it were a tag */
#define MAX_PROFILES 100

/* What a sun.java2d.cmm.Profile points to: the file as it is, and opened */
struct Profile17 {
	unsigned char *data;
	long length;
	cmsHPROFILE opened;
};

/* The library reads tags of a profile when it needs them, and programs may
   share a profile. A finished transform needs no lock */
static struct SignalSemaphore lock;

static void LockLibrary(void) {
	static int ready = 0;

	Forbid();
	if(!ready) {
		InitSemaphore(&lock);
		ready = 1;
	}
	Permit();
	ObtainSemaphore(&lock);
}

static void UnlockLibrary(void) { ReleaseSemaphore(&lock); }

static void Complain(JNIEnv *env, const char *text) { RaiseException(env, "java/awt/color/CMMException", text); }

static unsigned long Get(const unsigned char *p) { return (unsigned long)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static void Put(unsigned char *p, unsigned long v) {
	p[0] = v >> 24;
	p[1] = v >> 16;
	p[2] = v >> 8;
	p[3] = v;
}

/* The thread "Java2D Disposer" calls the function once the object is gone */
static void DisposeWith(JNIEnv *env, jobject object, void (*function)(void *), void *data) {
	jclass disposer = (*env)->FindClass(env, "sun/java2d/Disposer");
	jvalue args[3];

	args[0].l = object;
	args[1].j = (jlong)(unsigned long)function;
	args[2].j = (jlong)(unsigned long)data;
	if(disposer) (*env)->CallStaticVoidMethodA(env, disposer, (*env)->GetStaticMethodID(env, disposer, "addRecord", "(Ljava/lang/Object;JJ)V"), args);
}

static void FreeProfile(void *data) {
	struct Profile17 *p = data;

	LockLibrary();
	if(p->opened) cmsCloseProfile(p->opened);
	UnlockLibrary();
	free(p->data);
	free(p);
}

static void FreeTransform(void *data) {
	LockLibrary();
	cmsDeleteTransform(data);
	UnlockLibrary();
}

/* The entry of a tag in the table, or NULL */
static unsigned char *FindTag(struct Profile17 *p, unsigned long tag) {
	unsigned char *entry = p->data + HEADER + 4;
	unsigned long count = Get(entry - 4), i, offset, size;

	for(i = 0; i < count && entry + 12 <= p->data + p->length; i++, entry += 12) {
		if(Get(entry) != tag) continue;
		offset = Get(entry + 4);
		size = Get(entry + 8);
		return offset <= p->length && size <= p->length - offset ? entry : NULL;
	}
	return NULL;
}

/* loadProfileNative(byte[] data, Object disposerRef) */
static NATIVE(LoadProfile) {
	struct Profile17 *p = NULL;
	long length = OBJ(0) ? LENGTH(ARG(0)) : 0;

	if(length >= HEADER + 4 && (p = calloc(1, sizeof(*p))) && (p->data = malloc(length))) {
		memcpy(p->data, ELEMENTS(ARG(0)), length);
		// The file may be longer than the profile
		p->length = Get(p->data) >= HEADER + 4 && Get(p->data) < length ? Get(p->data) : length;
		LockLibrary();
		p->opened = cmsOpenProfileFromMem(p->data, p->length);
		UnlockLibrary();
	}
	if(!p || !p->opened) {
		if(p) {
			free(p->data);
			free(p);
		}
		Complain(env, "Invalid profile data");
		RESULTLONG(0);
		return;
	}
	DisposeWith(env, OBJ(1), FreeProfile, p);
	RESULTLONG((unsigned long)p);
}

static void Bytes(JNIEnv *env, struct MethodFrame *frame, const unsigned char *from, long length) {
	jobject array = (*env)->NewByteArray(env, length);

	if(array) memcpy(ELEMENTS(array), from, length);
	RESULT(array);
}

/* getProfileDataNative(long profile) */
static NATIVE(ProfileData) {
	struct Profile17 *p = (struct Profile17 *)ARG(1);

	Bytes(env, frame, p->data, p->length);
}

/* getTagNative(long profile, int tag) */
static NATIVE(TagData) {
	struct Profile17 *p = (struct Profile17 *)ARG(1);
	unsigned char *entry;

	if(ARG(2) == TAG_HEAD) Bytes(env, frame, p->data, HEADER);
	else if((entry = FindTag(p, ARG(2)))) Bytes(env, frame, p->data + Get(entry + 4), Get(entry + 8));
	else RESULT(0);
}

/* setTagDataNative(long profile, int tag, byte[] data): the profile stays as it was if the new one is not valid */
static NATIVE(SetTag) {
	struct Profile17 *p = (struct Profile17 *)ARG(1);
	unsigned long tag = ARG(2), count, size, at, i, k;
	long length = OBJ(3) ? LENGTH(ARG(3)) : 0;
	unsigned char *data = NULL, *entry, *from;
	cmsHPROFILE opened = NULL;

	if(tag == TAG_HEAD) {
		if(length == HEADER && (data = malloc(p->length))) {
			memcpy(data, p->data, p->length);
			memcpy(data, ELEMENTS(ARG(3)), HEADER);
			Put(data, size = p->length);
		}
	} else if(length >= 8) {
		// All tags once more, each with its own data
		count = Get(p->data + HEADER);
		if(count > (p->length - HEADER - 4) / 12) count = 0;
		for(i = 0, size = HEADER + 4 + 12 * (count + 1) + length + 3; i < count; i++) size += Get(p->data + HEADER + 12 + 12 * i) + 3;
		if((data = calloc(1, size))) {
			memcpy(data, p->data, HEADER);
			k = 0;
			at = HEADER + 4 + 12 * (count + (FindTag(p, tag) ? 0 : 1));
			for(i = 0; i <= count; i++) {
				unsigned long bytes, name = tag;

				if(i < count) {
					name = Get(p->data + HEADER + 4 + 12 * i);
					if(!(entry = FindTag(p, name))) continue;
					from = p->data + Get(entry + 4);
					bytes = Get(entry + 8);
				} else if(FindTag(p, tag)) break;
				if(name == tag) {
					from = ELEMENTS(ARG(3));
					bytes = length;
				}
				entry = data + HEADER + 4 + 12 * k++;
				Put(entry, name);
				Put(entry + 4, at);
				Put(entry + 8, bytes);
				memcpy(data + at, from, bytes);
				at = (at + bytes + 3) & ~3;
			}
			Put(data + HEADER, k);
			Put(data, size = at);
		}
	}
	if(data) {
		LockLibrary();
		if((opened = cmsOpenProfileFromMem(data, size))) {
			cmsCloseProfile(p->opened);
			free(p->data);
			p->opened = opened;
			p->data = data;
			p->length = size;
		} else free(data);
		UnlockLibrary();
	}
	if(!opened) RaiseException(env, "java/lang/IllegalArgumentException", "Can not write tag data.");
}

/* getProfileID(ICC_Profile) */
static NATIVE(ProfileOf) {
	jobject profile = OBJ(0), result = NULL;
	jclass c = (*env)->FindClass(env, "java/awt/color/ICC_Profile");
	jmethodID m = c ? (*env)->GetMethodID(env, c, "cmmProfile", "()Lsun/java2d/cmm/Profile;") : NULL;

	if(!profile) RaiseException(env, "java/lang/NullPointerException", NULL);
	else if(m) result = (*env)->CallNonvirtualObjectMethod(env, profile, c, m);
	if((*env)->ExceptionOccurred(env)) result = NULL;
	RESULT(result);
}

/* createNativeTransform(long[] profiles, int intent, int from, boolean, int to, boolean, Object disposerRef)
   The booleans say that pixels are ints; their bytes are in the order of the
   format on a big endian machine */
static NATIVE(NewTransform) {
	cmsHPROFILE list[2 * MAX_PROFILES];
	const unsigned long *ids = ELEMENTS(ARG(0));
	long count = LENGTH(ARG(0)), i, n = 0;
	cmsHTRANSFORM t = NULL;

	LockLibrary();
	for(i = 0; i < count && count <= MAX_PROFILES; i++) {
		cmsHPROFILE p = ((struct Profile17 *)ids[2 * i + 1])->opened;
		cmsProfileClassSignature kind = cmsGetDeviceClass(p);

		list[n++] = p;
		// In the middle colours go into the space of the profile and out of it again
		if(i > 0 && i < count - 1 && kind != cmsSigAbstractClass && kind != cmsSigLinkClass
			&& cmsGetColorSpace(p) != cmsSigXYZData && cmsGetColorSpace(p) != cmsSigLabData) list[n++] = p;
	}
	if(n) t = cmsCreateMultiprofileTransform(list, n, ARG(2), ARG(4), ARG(1),
		T_EXTRA(ARG(2)) == T_EXTRA(ARG(4)) ? cmsFLAGS_COPY_ALPHA : 0);
	UnlockLibrary();
	if(t) DisposeWith(env, OBJ(6), FreeTransform, t);
	else Complain(env, "Cannot get color transform");
	RESULTLONG((unsigned long)t);
}

/* colorConvert(long transform, LCMSImageLayout from, LCMSImageLayout to) */
static NATIVE(Convert) {
	static struct { long width, height, row, offset, array; } f;
	jobject from = OBJ(2), to = OBJ(3);
	cmsHTRANSFORM t = (cmsHTRANSFORM)ARG(1);

	FIND(f.width, LAYOUT, "width", "I");
	FIND(f.height, LAYOUT, "height", "I");
	FIND(f.row, LAYOUT, "nextRowOffset", "I");
	FIND(f.offset, LAYOUT, "offset", "I");
	FIND(f.array, LAYOUT, "dataArray", "Ljava/lang/Object;");
	cmsDoTransformLineStride(t, (char *)ELEMENTS(FIELD(from, f.array)) + FIELD(from, f.offset), (char *)ELEMENTS(FIELD(to, f.array)) + FIELD(to, f.offset),
		FIELD(from, f.width), FIELD(from, f.height), FIELD(from, f.row), FIELD(to, f.row), 0, 0);
}

static struct JNINativeMethod methods[] = {
	{ LCMS, "initLCMS", "(Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ LCMS, "loadProfileNative", "([BLjava/lang/Object;)J", LoadProfile, SPECIAL },
	{ LCMS, "getProfileDataNative", "(J)[B", ProfileData, SPECIAL },
	{ LCMS, "getTagNative", "(JI)[B", TagData, SPECIAL },
	{ LCMS, "setTagDataNative", "(JI[B)V", SetTag, SPECIAL },
	{ LCMS, "getProfileID", "(Ljava/awt/color/ICC_Profile;)Lsun/java2d/cmm/lcms/LCMSProfile;", ProfileOf, SPECIAL },
	{ LCMS, "createNativeTransform", "([JIIZIZLjava/lang/Object;)J", NewTransform, SPECIAL },
	{ LCMS, "colorConvert", "(JLsun/java2d/cmm/lcms/LCMSImageLayout;Lsun/java2d/cmm/lcms/LCMSImageLayout;)V", Convert, SPECIAL },
};

struct JNINativeLibrary java17Cmm = { "java17Cmm", 1, COUNT(methods), methods };

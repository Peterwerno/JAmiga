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
 * What only reflection asks for: annotations, generic types, the parts of
 * records, names of parameters. loadClass() keeps these attributes of the
 * class file as they are, the Java side reads most of them.
 */

#include "java17.h"
#include "java_lang_VMClassLoader.h"
#include "java_lang_VMSystem.h"

enum {
	SIGNATURE, ANNOTATIONS, PARAMETER_ANNOTATIONS, ANNOTATION_DEFAULT, TYPE_ANNOTATIONS, PARAMETERS, RECORD, PERMITTED, NEST_MEMBERS, ENCLOSING_METHOD, KINDS
};
static const char *names[KINDS] = {
	"Signature", "RuntimeVisibleAnnotations", "RuntimeVisibleParameterAnnotations", "AnnotationDefault", "RuntimeVisibleTypeAnnotations",
	"MethodParameters", "Record", "PermittedSubclasses", "NestMembers", "EnclosingMethod"
};

struct Attribute {
	struct Attribute *next;
	const char *name, *type;	/* of the field or method (the pointers of the constant pool), NULL: of the class */
	int kind, length;
	unsigned char data[1];
};

static int KindOfAttribute(const char *name) {
	int i;

	for(i = 0; i < KINDS; i++) if(names[i][0] == *name && !strcmp(names[i], name)) return i;
	return -1;
}

/* An attribute that loadClass() does not need. Returns 0 if there is no memory */
int Java17Attribute(struct ClassInfo *cl, const char *name, const char *type, int index, const unsigned char *data, long length, long room) {
	struct Attribute *a;
	int kind;

	if(index <= 0 || index >= cl->constPoolCount || cl->constPool[index].type != CONSTPOOL_TYPE_UTF8 || length < 0 || length > room) return 1;
	kind = KindOfAttribute((char *)cl->constPool[index].content);
	if(kind < 0) return 1;
	a = malloc(sizeof(struct Attribute) + length);
	if(!a) return 0;
	a->name = name;
	a->type = type;
	a->kind = kind;
	a->length = length;
	memcpy(a->data, data, length);
	a->next = cl->attributes;
	cl->attributes = a;
	return 1;
}

static struct Attribute *Find(struct ClassInfo *cl, const char *name, const char *type, int kind) {
	struct Attribute *a;

	for(a = cl->attributes; a; a = a->next) if(a->kind == kind && a->name == name && a->type == type) return a;
	return NULL;
}

#define WORD(p) (((p)[0] << 8) | (p)[1])
#define LONGWORD(p) (((unsigned long)WORD(p) << 16) | WORD((p) + 2))

static const char *TextAt(struct ClassInfo *cl, int index) {
	return index > 0 && index < cl->constPoolCount && cl->constPool[index].type == CONSTPOOL_TYPE_UTF8 ? (char *)cl->constPool[index].content : NULL;
}

/* The class at an index of the constant pool; NULL can be an exception */
static jclass ClassAt(JNIEnv *env, struct ClassInfo *cl, int index) {
	unsigned long refused = osMemRefused;
	const char *name;
	jclass clazz;

	if(index <= 0 || index >= cl->constPoolCount || cl->constPool[index].type != CONSTPOOL_TYPE_CLASS) return NULL;
	name = TextAt(cl, ((struct ConstPoolClassContent *)cl->constPool[index].content)->nameIndex);
	clazz = name ? JaFindClass(env, cl->loader, name) : NULL;
	if(!clazz && name && !(*env)->ExceptionOccurred(env)) JaRaiseNoClass(env, name, refused);
	return clazz;
}

static jbyteArray ByteArray(JNIEnv *env, const unsigned char *data, int length) {
	jbyteArray result = (*env)->NewByteArray(env, length);

	if(result) memcpy(ELEMENTS(result), data, length);
	return result;
}

static jbyteArray AttributeBytes(JNIEnv *env, struct ClassInfo *cl, const char *name, const char *type, int kind) {
	struct Attribute *a = Find(cl, name, type, kind);

	return a ? ByteArray(env, a->data, a->length) : NULL;
}

static jstring SignatureOf(JNIEnv *env, struct ClassInfo *cl, const char *name, const char *type) {
	struct Attribute *a = Find(cl, name, type, SIGNATURE);
	const char *text = a && a->length == 2 ? TextAt(cl, WORD(a->data)) : NULL;

	return text ? (*env)->NewStringUTF(env, text) : NULL;
}

static void SetObject(JNIEnv *env, jobject to, const char *field, const char *type, jobject value) {
	if(value) FIELD(to, (*env)->GetFieldID(env, (*env)->GetObjectClass(env, to), field, type)) = (unsigned long)value;
}

/* For getDeclaredFields0() and so on, when the objects are made */
void Java17FieldAttributes(JNIEnv *env, jobject field, struct ClassInfo *cl, struct FieldInfo *f) {
	SetObject(env, field, "signature", "Ljava/lang/String;", SignatureOf(env, cl, f->name, f->type));
	SetObject(env, field, "annotations", "[B", AttributeBytes(env, cl, f->name, f->type, ANNOTATIONS));
}

void Java17MethodAttributes(JNIEnv *env, jobject method, struct ClassInfo *cl, struct MethodInfo *m) {
	SetObject(env, method, "signature", "Ljava/lang/String;", SignatureOf(env, cl, m->name, m->type));
	SetObject(env, method, "annotations", "[B", AttributeBytes(env, cl, m->name, m->type, ANNOTATIONS));
	SetObject(env, method, "parameterAnnotations", "[B", AttributeBytes(env, cl, m->name, m->type, PARAMETER_ANNOTATIONS));
	if(m->name[0] != '<')
		SetObject(env, method, "annotationDefault", "[B", AttributeBytes(env, cl, m->name, m->type, ANNOTATION_DEFAULT));
}

static NATIVE(ClassSignature) { RESULT(SignatureOf(env, CLASS(ARG(0)), NULL, NULL)); }
static NATIVE(ClassAnnotations) { RESULT(AttributeBytes(env, CLASS(ARG(0)), NULL, NULL, ANNOTATIONS)); }
static NATIVE(ClassTypeAnnotations) { RESULT(AttributeBytes(env, CLASS(ARG(0)), NULL, NULL, TYPE_ANNOTATIONS)); }

/* The class of a Field, Method or Constructor, and its number there */
static struct ClassInfo *Declaring(JNIEnv *env, jobject member, int *slot) {
	jclass clazz = (*env)->GetObjectClass(env, member);

	*slot = FIELD(member, (*env)->GetFieldID(env, clazz, "slot", "I"));
	return CLASS(FIELD(member, (*env)->GetFieldID(env, clazz, "clazz", "Ljava/lang/Class;")));
}

static NATIVE(FieldTypeAnnotations) {
	int slot;
	struct ClassInfo *cl = Declaring(env, OBJ(0), &slot);
	struct FieldInfo *f = slot >= 0 ? &cl->instanceVars[slot] : &cl->classVars[-slot - 1];

	RESULT(AttributeBytes(env, cl, f->name, f->type, TYPE_ANNOTATIONS));
}

static NATIVE(MethodTypeAnnotations) {
	int slot;
	struct ClassInfo *cl = Declaring(env, OBJ(0), &slot);

	RESULT(AttributeBytes(env, cl, cl->methods[slot].name, cl->methods[slot].type, TYPE_ANNOTATIONS));
}

/* Executable.getParameters0(): null if the names are not in the class file */
static NATIVE(GetParameters) {
	int slot, i, count;
	struct ClassInfo *cl = Declaring(env, OBJ(0), &slot);
	struct Attribute *a = Find(cl, cl->methods[slot].name, cl->methods[slot].type, PARAMETERS);
	jclass clazz = a ? (*env)->FindClass(env, "java/lang/reflect/Parameter") : NULL;
	jmethodID init;
	jobjectArray result;

	if(!clazz) {
		RESULT(0);
		return;
	}
	init = (*env)->GetMethodID(env, clazz, "<init>", "(Ljava/lang/String;ILjava/lang/reflect/Executable;I)V");
	count = a->length > 0 ? a->data[0] : 0;
	if(a->length < 1 + 4 * count) count = 0;
	result = (*env)->NewObjectArray(env, count, clazz, NULL);
	RESULT(result);
	for(i = 0; result && i < count; i++) {
		const unsigned char *p = a->data + 1 + 4 * i;
		const char *name = TextAt(cl, WORD(p));
		jobject one = (*env)->NewObject(env, clazz, init, name ? (*env)->NewStringUTF(env, name) : NULL, (jint)WORD(p + 2), OBJ(0), (jint)i);

		if(!one) return;
		((jobject *)ELEMENTS(result))[i] = one;
	}
}

static NATIVE(IsRecord) { RESULT(Find(CLASS(ARG(0)), NULL, NULL, RECORD) != NULL); }

static NATIVE(RecordComponents) {
	struct ClassInfo *cl = CLASS(ARG(0));
	struct Attribute *a = Find(cl, NULL, NULL, RECORD);
	jclass clazz = (*env)->FindClass(env, "java/lang/reflect/RecordComponent"), type;
	jmethodID find = (*env)->GetMethodID(env, (*env)->FindClass(env, "java/lang/Class"), "getDeclaredMethod", "(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;");
	const unsigned char *p = a ? a->data + 2 : NULL;
	int count = a ? WORD(a->data) : 0, i, j, kind;
	jobjectArray result = clazz ? (*env)->NewObjectArray(env, count, clazz, NULL) : NULL;

	if(!result) return;
	RESULT(result);
	for(i = 0; i < count; i++) {
		const char *name = TextAt(cl, WORD(p)), *descriptor = TextAt(cl, WORD(p + 2));
		int attributes = WORD(p + 4);
		jobject one = name && descriptor ? (*env)->AllocObject(env, clazz) : NULL;

		if(!one) return;
		((jobject *)ELEMENTS(result))[i] = one;
		SetObject(env, one, "clazz", "Ljava/lang/Class;", OBJ(0));
		SetObject(env, one, "name", "Ljava/lang/String;", InternString(env, name, NULL));
		type = Java17TypeClass(env, cl->loader, descriptor);
		if(!type) return;
		SetObject(env, one, "type", "Ljava/lang/Class;", type);
		for(p += 6, j = 0; j < attributes; j++, p += 6 + LONGWORD(p + 2)) {
			const char *what = TextAt(cl, WORD(p)), *text;

			kind = what ? KindOfAttribute(what) : -1;
			if(kind == SIGNATURE && (text = TextAt(cl, WORD(p + 6)))) SetObject(env, one, "signature", "Ljava/lang/String;", (*env)->NewStringUTF(env, text));
			if(kind == ANNOTATIONS) SetObject(env, one, "annotations", "[B", ByteArray(env, p + 6, LONGWORD(p + 2)));
			if(kind == TYPE_ANNOTATIONS) SetObject(env, one, "typeAnnotations", "[B", ByteArray(env, p + 6, LONGWORD(p + 2)));
		}
		SetObject(env, one, "accessor", "Ljava/lang/reflect/Method;", (*env)->CallObjectMethod(env, OBJ(0), find,
			InternString(env, name, NULL), (*env)->NewObjectArray(env, 0, (*env)->FindClass(env, "java/lang/Class"), NULL)));
		if((*env)->ExceptionOccurred(env)) return;
	}
}

/* The classes of an attribute that is a list of them, behind "first" (if not NULL) */
static jobjectArray ClassList(JNIEnv *env, struct ClassInfo *cl, struct Attribute *a, jclass first) {
	int count = a && a->length >= 2 ? WORD(a->data) : 0, extra = first != NULL, i;
	jobjectArray result = (*env)->NewObjectArray(env, count + extra, (*env)->FindClass(env, "java/lang/Class"), NULL);

	if(!result) return NULL;
	if(first) ((jobject *)ELEMENTS(result))[0] = first;
	for(i = 0; i < count; i++) {
		jclass one = ClassAt(env, cl, WORD(a->data + 2 + 2 * i));
		if(!one) return NULL;
		((jobject *)ELEMENTS(result))[i + extra] = one;
	}
	return result;
}

static NATIVE(PermittedSubclasses) {
	struct Attribute *a = Find(CLASS(ARG(0)), NULL, NULL, PERMITTED);

	RESULT(a ? ClassList(env, CLASS(ARG(0)), a, NULL) : NULL);
}

static NATIVE(NestMembers) {
	jclass host = Java17NestHost(env, (jclass)ARG(0));

	RESULT(ClassList(env, CLASS(host), Find(CLASS(host), NULL, NULL, NEST_MEMBERS), host));
}

/* getEnclosingMethod0(): the class, name and type of the method, or null */
static NATIVE(EnclosingMethod) {
	struct ClassInfo *cl = CLASS(ARG(0));
	struct Attribute *a = Find(cl, NULL, NULL, ENCLOSING_METHOD);
	jobjectArray result = a && a->length == 4 ? (*env)->NewObjectArray(env, 3, (*env)->FindClass(env, "java/lang/Object"), NULL) : NULL;
	jobject *entries = result ? ELEMENTS(result) : NULL;
	int index = a ? WORD(a->data + 2) : 0;

	RESULT(result);
	if(!result) return;
	entries[0] = ClassAt(env, cl, WORD(a->data));
	if(index > 0 && index < cl->constPoolCount && cl->constPool[index].type == CONSTPOOL_TYPE_NAMEANDTYPE) {
		struct ConstPoolNameAndTypeContent *n = cl->constPool[index].content;
		entries[1] = (*env)->NewStringUTF(env, TextAt(cl, n->nameIndex));
		entries[2] = (*env)->NewStringUTF(env, TextAt(cl, n->descriptorIndex));
	}
}

/* jdk.internal.reflect.ConstantPool: how the Java side reads annotations. The class is in the field */
static NATIVE(GetConstantPool) {
	jclass clazz = (*env)->FindClass(env, "jdk/internal/reflect/ConstantPool");
	jobject pool = clazz ? (*env)->AllocObject(env, clazz) : NULL;

	if(!pool) return;
	if(!(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED)) InitializeClass(env, (HEAPHANDLE)clazz);
	SetObject(env, pool, "constantPoolOop", "Ljava/lang/Object;", OBJ(0));
	RESULT(pool);
}

/* The entry (the class is local 1, the index 2), NULL: another type, exception */
static void *Entry(JNIEnv *env, struct MethodFrame *frame, int type) {
	struct ClassInfo *cl = CLASS(ARG(1));
	int index = ARG(2);

	if(index > 0 && index < cl->constPoolCount && cl->constPool[index].type == type) return cl->constPool[index].content;
	RaiseException(env, "java/lang/IllegalArgumentException", "Wrong type at constant pool index");
	return NULL;
}

static NATIVE(PoolSize) { RESULT(CLASS(ARG(1))->constPoolCount); }

static NATIVE(PoolText) {
	const char *text = Entry(env, frame, CONSTPOOL_TYPE_UTF8);
	if(text) RESULT(InternString(env, text, NULL));
}

static NATIVE(PoolString) {
	struct ConstPoolStringContent *s = Entry(env, frame, CONSTPOOL_TYPE_STRING);
	if(s) RESULT(InternString(env, TextAt(CLASS(ARG(1)), s->stringIndex), NULL));
}

static NATIVE(PoolClass) {
	if(Entry(env, frame, CONSTPOOL_TYPE_CLASS)) RESULT(ClassAt(env, CLASS(ARG(1)), ARG(2)));
}

static NATIVE(PoolInt) {
	struct ConstPoolIntegerContent *n = Entry(env, frame, CONSTPOOL_TYPE_INTEGER);
	if(n) RESULT(n->intValue);
}

static NATIVE(PoolFloat) {
	struct ConstPoolIntegerContent *n = Entry(env, frame, CONSTPOOL_TYPE_FLOAT);
	if(n) RESULT(n->intValue);
}

static NATIVE(PoolLong) {
	struct ConstPoolLongContent *n = Entry(env, frame, CONSTPOOL_TYPE_LONG);
	if(n) RESULTLONG(n->longValue);
}

static NATIVE(PoolDouble) {
	struct ConstPoolLongContent *n = Entry(env, frame, CONSTPOOL_TYPE_DOUBLE);
	if(n) RESULTLONG(n->longValue);
}

static NATIVE(PoolTag) {
	struct ClassInfo *cl = CLASS(ARG(1));
	RESULT(ARG(2) > 0 && ARG(2) < (unsigned long)cl->constPoolCount ? cl->constPool[ARG(2)].type : 0);
}

/*
 * Assertions. main.c made a text of the options, a line for each: + or -, then
 * S for the classes of the system or what is behind the colon.
 */

/* Is name ("java/lang/String") the text behind the colon ("java.lang.String")? */
static int SameName(const char *name, const char *text, int length) {
	for(; length; length--, name++, text++) if(*name != *text && !(*name == '/' && *text == '.')) return 0;
	return 1;
}

/* desiredAssertionStatus0(Class): the class itself decides, then the nearest
   package, then the option without a name. The last one of them counts */
static NATIVE(WantsAssertions) {
	struct ClassInfo *clazz = CLASS(ARG(0));
	const char *name = clazz->className, *line, *end, *slash = strrchr(name, '/');
	int package = slash ? slash - name : 0;
	int on = 0, best = -1, rank, length;

	for(line = jamigaAssertions; line && *line; line = end + 1) {
		end = strchr(line, '\n');
		length = end - line - 2;
		if(line[1] != ':') rank = (line[1] == 'S') == !clazz->loader ? 0 : -1;
		else if(length >= 3 && !strncmp(end - 3, "...", 3)) {
			length -= 3;
			rank = length ? -1 : package ? -1 : 1;
			if(length && length <= package && (length == package || name[length] == '/') && SameName(name, line + 2, length)) rank = length + 1;
		}
		else rank = length == (int)strlen(name) && SameName(name, line + 2, length) ? 1000000 : -1;
		if(rank >= 0 && rank >= best) {
			best = rank;
			on = line[0] == '+';
		}
	}
	RESULT(on);
}

/* For retrieveDirectives(): AssertionStatusDirectives */
static NATIVE(Directives) {
	jclass clazz = (*env)->FindClass(env, "java/lang/AssertionStatusDirectives");
	jclass string = (*env)->FindClass(env, "java/lang/String");
	jobject result = clazz ? (*env)->AllocObject(env, clazz) : NULL, texts[2], flags[2];
	int count[2] = { 0, 0 }, pass, i;
	const char *line, *end;
	char *name;

	if(!result) return;
	RESULT(result);
	for(pass = 0; pass < 2; pass++) {
		if(pass) {
			for(i = 0; i < 2; i++) {
				texts[i] = (*env)->NewObjectArray(env, count[i], string, NULL);
				flags[i] = (*env)->NewBooleanArray(env, count[i]);
				if(!texts[i] || !flags[i]) return;
				SetObject(env, result, i ? "packages" : "classes", "[Ljava/lang/String;", texts[i]);
				SetObject(env, result, i ? "packageEnabled" : "classEnabled", "[Z", flags[i]);
				count[i] = 0;
			}
		}
		for(line = jamigaAssertions; line && *line; line = end + 1) {
			end = strchr(line, '\n');
			if(line[1] == '\n') {
				(*env)->SetBooleanField(env, result, (*env)->GetFieldID(env, clazz, "deflt", "Z"), line[0] == '+');
				continue;
			}
			if(line[1] != ':') continue;
			// "name..." is a package with all below it, "..." the one without a name
			i = end - line >= 5 && !strncmp(end - 3, "...", 3);
			if(pass) {
				int length = end - line - 2 - (i ? 3 : 0);
				name = malloc(length + 1);
				if(!name) return;
				memcpy(name, line + 2, length);
				name[length] = 0;
				if(length) ((jobject *)ELEMENTS(texts[i]))[count[i]] = (*env)->NewStringUTF(env, name);
				((unsigned char *)ELEMENTS(flags[i]))[count[i]] = line[0] == '+';
				free(name);
			}
			count[i]++;
		}
	}
}

#define CLASSM(name, type, function) { "java/lang/Class", name, type, function, SPECIAL }
#define POOL(name, type, function) { "jdk/internal/reflect/ConstantPool", name, "(Ljava/lang/Object;" type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	CLASSM("getGenericSignature0", "()Ljava/lang/String;", ClassSignature),
	CLASSM("getRawAnnotations", "()[B", ClassAnnotations),
	CLASSM("getRawTypeAnnotations", "()[B", ClassTypeAnnotations),
	CLASSM("getConstantPool", "()Ljdk/internal/reflect/ConstantPool;", GetConstantPool),
	CLASSM("getEnclosingMethod0", "()[Ljava/lang/Object;", EnclosingMethod),
	CLASSM("isRecord0", "()Z", IsRecord),
	CLASSM("getRecordComponents0", "()[Ljava/lang/reflect/RecordComponent;", RecordComponents),
	CLASSM("getPermittedSubclasses0", "()[Ljava/lang/Class;", PermittedSubclasses),
	CLASSM("getNestMembers0", "()[Ljava/lang/Class;", NestMembers),
	CLASSM("desiredAssertionStatus0", "(Ljava/lang/Class;)Z", WantsAssertions),
	{ "java/lang/ClassLoader", "retrieveDirectives", "()Ljava/lang/AssertionStatusDirectives;", Directives, SPECIAL },
	{ "java/lang/reflect/Field", "getTypeAnnotationBytes0", "()[B", FieldTypeAnnotations, SPECIAL },
	{ "java/lang/reflect/Executable", "getTypeAnnotationBytes0", "()[B", MethodTypeAnnotations, SPECIAL },
	{ "java/lang/reflect/Executable", "getParameters0", "()[Ljava/lang/reflect/Parameter;", GetParameters, SPECIAL },
	POOL("getSize0", ")I", PoolSize),
	POOL("getUTF8At0", "I)Ljava/lang/String;", PoolText),
	POOL("getStringAt0", "I)Ljava/lang/String;", PoolString),
	POOL("getClassAt0", "I)Ljava/lang/Class;", PoolClass),
	POOL("getIntAt0", "I)I", PoolInt),
	POOL("getFloatAt0", "I)F", PoolFloat),
	POOL("getLongAt0", "I)J", PoolLong),
	POOL("getDoubleAt0", "I)D", PoolDouble),
	POOL("getTagAt0", "I)B", PoolTag),
};

struct JNINativeLibrary java17Reflect = { "java17Reflect", 1, COUNT(methods), methods };

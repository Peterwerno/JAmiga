/*
 * File:    java17/invoke.c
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
 * java.lang.invoke: method handles, VarHandles and invokedynamic
 *
 * The Java side turns every method handle into a LambdaForm, and that into
 * byte code of a hidden class. What it needs from the VM is little: to look
 * up members (MemberName), and a few calls whose method is only known at run
 * time (invokeBasic, linkTo...). A call of invokedynamic, MethodHandle.invoke()
 * and invokeExact() or of a VarHandle is linked when it runs first: the Java
 * side then names a static method that does it, and one more argument for it.
 *
 * What a constant pool entry of such a call has found is in "specialMethod"
 * (struct Site); "reference" stays empty, so the native code of the JIT
 * leaves all of them to JitInvoke().
 */

#include "java17.h"
#include "java_lang_VMSystem.h"
#include "monitor.h"

struct MethodFrame *CreateNewFrame(JNIEnv *env, struct MethodInfo *methodInfo);

extern jclass primitiveVoid, primitiveBoolean, primitiveByte, primitiveChar, primitiveShort, primitiveInt, primitiveLong, primitiveFloat, primitiveDouble;

struct MethodInfo *Java17VirtualMethod(JNIEnv *env, HEAPHANDLE object, struct MethodInfo *method);	/* interpreter.c */
jclass Java17PoolClass(JNIEnv *env, struct ClassInfo *cl, int index);

/* java.lang.invoke.MemberName.flags */
#define MEMBER_METHOD		0x00010000
#define MEMBER_CONSTRUCTOR	0x00020000
#define MEMBER_FIELD		0x00040000
#define MEMBER_FINAL		0x00200000	/* no setter for it */
#define MEMBER_KIND(kind)	((unsigned long)(kind) << 24)
#define KIND_OF(flags)		(((flags) >> 24) & 15)

/* Kinds of references, those of the class file */
#define REF_GETFIELD	1
#define REF_GETSTATIC	2
#define REF_PUTFIELD	3
#define REF_PUTSTATIC	4
#define REF_VIRTUAL	5
#define REF_STATIC	6
#define REF_SPECIAL	7
#define REF_NEW		8
#define REF_INTERFACE	9

enum { SITE_LINKED, SITE_BASIC, SITE_STATIC, SITE_SPECIAL, SITE_VIRTUAL, SITE_INTERFACE };

struct Site {
	int kind;
	int slots;			/* arguments on the stack, all of them */
	struct MethodInfo *method;	/* SITE_LINKED */
	HEAPHANDLE appendix;		/* its last argument, NULL: none */
};

/* Fields of java.lang.invoke, and the methods that link */
static jfieldID memberClazz, memberName, memberType, memberFlags, memberMethod;
static jfieldID handleForm, formEntry, typeReturn, typeParameters;
static jfieldID classData;
static jclass natives;
static jmethodID linkCallSite, linkMethod, linkConstant, linkHandle, findType;

static int Ready(JNIEnv *env) {
	jclass member, handle, form, type, clazz;

	if(natives) return 1;
	member = (*env)->FindClass(env, "java/lang/invoke/MemberName");
	handle = (*env)->FindClass(env, "java/lang/invoke/MethodHandle");
	form = (*env)->FindClass(env, "java/lang/invoke/LambdaForm");
	type = (*env)->FindClass(env, "java/lang/invoke/MethodType");
	clazz = (*env)->FindClass(env, "java/lang/invoke/MethodHandleNatives");
	if(!member || !handle || !form || !type || !clazz) {
		if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/InternalError", "java.lang.invoke");
		return 0;
	}
	memberClazz = (*env)->GetFieldID(env, member, "clazz", "Ljava/lang/Class;");
	memberName = (*env)->GetFieldID(env, member, "name", "Ljava/lang/String;");
	memberType = (*env)->GetFieldID(env, member, "type", "Ljava/lang/Object;");
	memberFlags = (*env)->GetFieldID(env, member, "flags", "I");
	memberMethod = (*env)->GetFieldID(env, member, "method", "Ljava/lang/invoke/ResolvedMethodName;");
	handleForm = (*env)->GetFieldID(env, handle, "form", "Ljava/lang/invoke/LambdaForm;");
	formEntry = (*env)->GetFieldID(env, form, "vmentry", "Ljava/lang/invoke/MemberName;");
	typeReturn = (*env)->GetFieldID(env, type, "rtype", "Ljava/lang/Class;");
	typeParameters = (*env)->GetFieldID(env, type, "ptypes", "[Ljava/lang/Class;");
	classData = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/lang/Class"), "classData", "Ljava/lang/Object;");
	linkCallSite = (*env)->GetStaticMethodID(env, clazz, "linkCallSite", "(Ljava/lang/Object;ILjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/invoke/MemberName;");
	linkMethod = (*env)->GetStaticMethodID(env, clazz, "linkMethod", "(Ljava/lang/Class;ILjava/lang/Class;Ljava/lang/String;Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/invoke/MemberName;");
	linkConstant = (*env)->GetStaticMethodID(env, clazz, "linkDynamicConstant", "(Ljava/lang/Object;ILjava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;");
	linkHandle = (*env)->GetStaticMethodID(env, clazz, "linkMethodHandleConstant", "(Ljava/lang/Class;ILjava/lang/Class;Ljava/lang/String;Ljava/lang/Object;)Ljava/lang/invoke/MethodHandle;");
	findType = (*env)->GetStaticMethodID(env, clazz, "findMethodHandleType", "(Ljava/lang/Class;[Ljava/lang/Class;)Ljava/lang/invoke/MethodType;");
	natives = clazz;
	return 1;
}

/* What MemberName.method refers to: an int[] with the method, or with the
   place of a field. Java code never looks into it. */
static int SetTarget(JNIEnv *env, HEAPHANDLE member, unsigned long target) {
	jintArray holder = (*env)->NewIntArray(env, 1);

	if(!holder) {
		if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return 0;
	}
	*(unsigned long *)ELEMENTS(holder) = target;
	FIELD(member, memberMethod) = (unsigned long)holder;
	return 1;
}

static __inline__ unsigned long Target(HEAPHANDLE member) {
	unsigned long holder = member ? FIELD(member, memberMethod) : 0;
	return holder ? *(unsigned long *)ELEMENTS(holder) : 0;
}

/* Descriptors: the text for classes, and the MethodType for a text */

struct Text {
	char *text;
	int length, size;
};

static void Append(struct Text *t, const char *text, int length) {
	if(t->length + length + 1 > t->size) {
		int size = t->length + length + 200;
		char *larger = realloc(t->text, size);

		if(!larger) return;
		t->text = larger;
		t->size = size;
	}
	memcpy(t->text + t->length, text, length);
	t->length += length;
	t->text[t->length] = 0;
}

static void AppendClass(struct Text *t, jclass clazz) {
	const char *name;

	if(!clazz) return;
	if(clazz == primitiveVoid) Append(t, "V", 1);
	else if(clazz == primitiveBoolean) Append(t, "Z", 1);
	else if(clazz == primitiveByte) Append(t, "B", 1);
	else if(clazz == primitiveChar) Append(t, "C", 1);
	else if(clazz == primitiveShort) Append(t, "S", 1);
	else if(clazz == primitiveInt) Append(t, "I", 1);
	else if(clazz == primitiveLong) Append(t, "J", 1);
	else if(clazz == primitiveFloat) Append(t, "F", 1);
	else if(clazz == primitiveDouble) Append(t, "D", 1);
	else {
		name = (const char *)CLASS(clazz)->className;
		if(*name != '[') Append(t, "L", 1);
		Append(t, name, strlen(name));
		if(*name != '[') Append(t, ";", 1);
	}
}

/* The text of MemberName.type (a MethodType, a class or a String), free() it */
static char *Descriptor(JNIEnv *env, HEAPHANDLE type) {
	struct Text t = { NULL, 0, 0 };
	const char *name, *text;
	jobjectArray parameters;
	int i;

	if(!type) return NULL;
	if((*(struct JavaHeapEntry **)&type)->status & MEM_STATUS_CLASS) {
		AppendClass(&t, (jclass)type);
		return t.text;
	}
	name = (const char *)CLASS((*env)->GetObjectClass(env, (jobject)type))->className;
	if(!strcmp(name, "java/lang/String")) {
		text = (*env)->GetStringUTFChars(env, (jstring)type, NULL);
		if(text) {
			Append(&t, text, strlen(text));
			(*env)->ReleaseStringUTFChars(env, (jstring)type, text);
		}
		return t.text;
	}
	if(strcmp(name, "java/lang/invoke/MethodType")) return NULL;
	parameters = (jobjectArray)FIELD(type, typeParameters);
	Append(&t, "(", 1);
	for(i = 0; i < LENGTH(parameters); i++) AppendClass(&t, ((jclass *)ELEMENTS(parameters))[i]);
	Append(&t, ")", 1);
	AppendClass(&t, (jclass)FIELD(type, typeReturn));
	return t.text;
}

static jobject MethodTypeOf(JNIEnv *env, struct ClassInfo *cl, const char *descriptor) {
	jvalue args[2];

	if(!Ready(env)) return NULL;
	args[1].l = Java17ParameterTypes(env, cl, descriptor);
	if(!args[1].l) return NULL;
	args[0].l = Java17TypeClass(env, cl->loader, strchr(descriptor, ')') + 1);
	if(!args[0].l) return NULL;
	return (*env)->CallStaticObjectMethodA(env, natives, findType, args);
}

static int Slots(const char *descriptor) {
	const char *p;
	int n = 0;

	for(p = descriptor + 1; *p && *p != ')'; p++) {
		n += *p == 'J' || *p == 'D' ? 2 : 1;
		while(*p == '[') p++;
		if(*p == 'L') while(*p && *p != ';') p++;
	}
	return n;
}

/* MethodHandleNatives */

/* The flags of a method in a MemberName; refKind: how it was looked up */
static unsigned long MethodFlags(struct MethodInfo *m, struct ClassInfo *lookedIn, int refKind) {
	struct ClassInfo *cl = CLASS(m->clazz);
	unsigned long flags = m->flags & METHOD_FLAGS_JAVA;

	if(m->name[0] == '<') return flags | MEMBER_CONSTRUCTOR | MEMBER_KIND(REF_SPECIAL);
	if(m->flags & METHOD_FLAG_STATIC) return flags | MEMBER_METHOD | MEMBER_KIND(REF_STATIC);
	if(refKind == REF_SPECIAL || (m->flags & (METHOD_FLAG_PRIVATE | METHOD_FLAG_FINAL)) || (cl->accessFlags & CLASS_FLAG_FINAL))
		return flags | MEMBER_METHOD | MEMBER_KIND(REF_SPECIAL);
	if((cl->accessFlags & CLASS_FLAG_INTERFACE) && (lookedIn->accessFlags & CLASS_FLAG_INTERFACE))
		return flags | MEMBER_METHOD | MEMBER_KIND(REF_INTERFACE);
	return flags | MEMBER_METHOD | MEMBER_KIND(REF_VIRTUAL);
}

static unsigned long FieldFlags(struct FieldInfo *f, struct ClassInfo *cl) {
	int isStatic = f->flags & FIELD_FLAG_STATIC;
	unsigned long flags = (f->flags & 0xFFFF) | MEMBER_FIELD | MEMBER_KIND(isStatic ? REF_GETSTATIC : REF_GETFIELD);

	if((f->flags & FIELD_FLAG_FINAL) && (isStatic || Java17IsHidden(cl))) flags |= MEMBER_FINAL;
	return flags;
}

/* init(MemberName, Object): for a Field, Method or Constructor */
static NATIVE(Init) {
	jclass refClass;
	const char *name;
	struct ClassInfo *cl;
	HEAPHANDLE clazz;
	long slot;

	if(!Ready(env)) return;
	if(!ARG(0) || !ARG(1)) {
		RaiseException(env, "java/lang/InternalError", "init");
		return;
	}
	refClass = (*env)->GetObjectClass(env, OBJ(1));
	name = (const char *)CLASS(refClass)->className;
	clazz = (HEAPHANDLE)FIELD(ARG(1), (*env)->GetFieldID(env, refClass, "clazz", "Ljava/lang/Class;"));
	slot = FIELD(ARG(1), (*env)->GetFieldID(env, refClass, "slot", "I"));
	cl = CLASS(clazz);
	if(!strcmp(name, "java/lang/reflect/Field")) {
		struct FieldInfo *f = slot >= 0 ? &cl->instanceVars[slot] : &cl->classVars[-slot - 1];

		if(!SetTarget(env, (HEAPHANDLE)ARG(0), (unsigned long)Java17FieldOffset(cl, f))) return;
		FIELD(ARG(0), memberFlags) = FieldFlags(f, cl);
	}
	else {
		struct MethodInfo *m = &cl->methods[slot];

		// (the class stays null for those that every call has to link)
		if(Java17IsPolymorphic(clazz, m->name)) return;
		if(!SetTarget(env, (HEAPHANDLE)ARG(0), (unsigned long)m)) return;
		FIELD(ARG(0), memberFlags) = MethodFlags(m, cl, 0);
	}
	FIELD(ARG(0), memberClazz) = (unsigned long)clazz;
}

unsigned long Java17Target(JNIEnv *env, jobject member) { return Ready(env) ? Target((HEAPHANDLE)member) : 0; }

int Java17SetMember(JNIEnv *env, jobject member, struct MethodInfo *m) {
	if(!Ready(env) || !SetTarget(env, (HEAPHANDLE)member, (unsigned long)m)) return 0;
	FIELD(member, memberFlags) = MethodFlags(m, CLASS(m->clazz), 0);
	FIELD(member, memberClazz) = (unsigned long)m->clazz;
	return 1;
}

/* expand(MemberName): name and type of one from init() */
static NATIVE(Expand) {
	struct MethodInfo *m;

	if(!Ready(env) || !ARG(0)) return;
	if(!(FIELD(ARG(0), memberFlags) & (MEMBER_METHOD | MEMBER_CONSTRUCTOR))) return;
	m = (struct MethodInfo *)Target((HEAPHANDLE)ARG(0));
	if(!m) return;
	if(!FIELD(ARG(0), memberName)) FIELD(ARG(0), memberName) = (unsigned long)InternString(env, m->name, NULL);
	if(!FIELD(ARG(0), memberType)) FIELD(ARG(0), memberType) = (unsigned long)InternString(env, m->type, NULL);
}

/* A field by name and type, also from above */
static struct FieldInfo *FindField(struct ClassInfo *cl, const char *name, const char *type, struct ClassInfo **owner) {
	struct FieldInfo *f;
	int i;

	for(;;) {
		*owner = cl;
		for(i = 0; i < cl->instanceVarCount; i++)
			if(!strcmp(cl->instanceVars[i].name, name) && !strcmp(cl->instanceVars[i].type, type)) return &cl->instanceVars[i];
		for(i = 0; i < cl->classVarCount; i++)
			if(!strcmp(cl->classVars[i].name, name) && !strcmp(cl->classVars[i].type, type)) return &cl->classVars[i];
		for(i = 0; i < cl->interfaceCount; i++) {
			f = cl->interfaces[i] ? FindField(CLASS(cl->interfaces[i]), name, type, owner) : NULL;
			if(f) return f;
		}
		if(!cl->superClass) return NULL;
		cl = CLASS(cl->superClass);
	}
}

/* A method that exists only as a name: invokeBasic() and linkTo...() have
   every type. The byte codes that call them know what to do. */
static NATIVE(CalledDirectly) {
	RaiseException(env, "java/lang/UnsupportedOperationException", "MethodHandle.invokeBasic and linkTo cannot be called like this");
}

static struct MethodInfo *MadeUpMethod(HEAPHANDLE clazz, struct MethodInfo *like, const char *type) {
	static struct Made {
		struct Made *next;
		struct MethodInfo method;
	} *made = NULL;
	struct Made *m;

	for(m = made; m; m = m->next)
		if(m->method.name == like->name && !strcmp(m->method.type, type)) return &m->method;
	m = ClassMemAlloc(sizeof(struct Made) + strlen(type) + 1);
	if(!m) return NULL;
	m->method = *like;
	m->method.type = (char *)(m + 1);
	strcpy(m->method.type, type);
	m->method.parameterCount = Slots(type);
	type = strchr(type, ')') + 1;
	m->method.returnType = *type == 'V' ? 0 : *type == 'J' || *type == 'D' ? 2 : 1;
	m->method.flags = (like->flags & METHOD_FLAGS_JAVA) | METHOD_FLAG_NATIVEJAMIGA;
	m->method.address = (void *)CalledDirectly;
	Forbid();
	m->next = made;
	made = m;
	Permit();
	return &m->method;
}

/* invokeBasic, linkToStatic, ...; -1: another one */
static int DirectKind(const char *name) {
	if(!strcmp(name, "invokeBasic")) return SITE_BASIC;
	if(!strcmp(name, "linkToStatic")) return SITE_STATIC;
	if(!strcmp(name, "linkToSpecial")) return SITE_SPECIAL;
	if(!strcmp(name, "linkToVirtual")) return SITE_VIRTUAL;
	if(!strcmp(name, "linkToInterface")) return SITE_INTERFACE;
	return -1;
}

/* A method of this name in java.lang.invoke.MethodHandle or VarHandle that
   takes any arguments: native, and with "..." */
static struct MethodInfo *PolymorphicMethod(HEAPHANDLE clazz, const char *name) {
	struct ClassInfo *cl = CLASS(clazz);
	int i;

	if(cl->loader || strncmp((char *)cl->className, "java/lang/invoke/", 17) ||
	   (strcmp((char *)cl->className + 17, "MethodHandle") && strcmp((char *)cl->className + 17, "VarHandle"))) return NULL;
	for(i = 0; i < cl->methodCount; i++) {
		struct MethodInfo *m = &cl->methods[i];
		if((m->flags & (METHOD_FLAG_NATIVE | 0x80)) == (METHOD_FLAG_NATIVE | 0x80) && !strcmp(m->name, name)) return m;
	}
	return NULL;
}

int Java17IsPolymorphic(HEAPHANDLE clazz, const char *name) {
	return PolymorphicMethod(clazz, name) != NULL;
}

/* resolve(MemberName, Class caller, int modes, boolean speculative): looks
   for the member; if there is none, null or an error */
static NATIVE(Resolve) {
	HEAPHANDLE member = (HEAPHANDLE)ARG(0), clazz;
	struct ClassInfo *cl, *owner;
	unsigned long flags;
	const char *error = NULL, *name = NULL;
	char *type = NULL, message[200];
	int kind;

	if(!Ready(env)) return;
	if(!member) {
		RaiseException(env, "java/lang/InternalError", "nothing to resolve");
		return;
	}
	if(FIELD(member, memberMethod)) {
		RESULT(member);
		return;
	}
	clazz = (HEAPHANDLE)FIELD(member, memberClazz);
	flags = FIELD(member, memberFlags);
	kind = KIND_OF(flags);
	if(FIELD(member, memberName)) name = (*env)->GetStringUTFChars(env, (jstring)FIELD(member, memberName), NULL);
	type = Descriptor(env, (HEAPHANDLE)FIELD(member, memberType));
	if(!clazz || !name || !type) error = "java/lang/LinkageError";
	else if(flags & MEMBER_FIELD) {
		struct FieldInfo *f;

		cl = CLASS(clazz);
		f = FindField(cl, name, type, &owner);
		// (the Java side looks whether it is static)
		if(!f) error = "java/lang/NoSuchFieldError";
		else if(SetTarget(env, member, (unsigned long)Java17FieldOffset(owner, f))) {
			// (a class is an object: its handle is that of its Class)
			FIELD(member, memberClazz) = (unsigned long)Java17HandleOf(env, clazz, owner);
			FIELD(member, memberFlags) = FieldFlags(f, owner) + (kind >= REF_PUTFIELD ? MEMBER_KIND(REF_PUTFIELD - REF_GETFIELD) : 0);
		}
	}
	else {
		struct MethodInfo *m = PolymorphicMethod(clazz, name);

		cl = CLASS(clazz);
		if(m) {
			// invoke() and the others: the Java side makes its own
			m = DirectKind(name) >= 0 ? MadeUpMethod(clazz, m, type) : NULL;
		}
		else {
			// (an array has the methods of Object)
			jclass where = (jclass)(cl->accessFlags & CLASS_FLAG_ARRAY ? cl->superClass : clazz);

			if(!(CLASS(where)->status & CLASS_STATUS_NUMBERED)) NumberClass(env, CLASS(where));
			m = (struct MethodInfo *)(kind == REF_STATIC ? (*env)->GetStaticMethodID(env, where, name, type) : (*env)->GetMethodID(env, where, name, type));
			if(!m) m = (struct MethodInfo *)(kind == REF_STATIC ? (*env)->GetMethodID(env, where, name, type) : (*env)->GetStaticMethodID(env, where, name, type));
			(*env)->ExceptionClear(env);
			if(m && name[0] == '<' && m->clazz != clazz) m = NULL;
		}
		if(!m) error = "java/lang/NoSuchMethodError";
		else if(!(m->flags & METHOD_FLAG_STATIC) != (kind != REF_STATIC)) error = "java/lang/IncompatibleClassChangeError";
		else if(SetTarget(env, member, (unsigned long)m)) {
			FIELD(member, memberFlags) = MethodFlags(m, cl, kind);
			// a method of an interface that a class did not write itself is called on the class
			if((cl->accessFlags & CLASS_FLAG_INTERFACE) || !(CLASS(m->clazz)->accessFlags & CLASS_FLAG_INTERFACE))
				FIELD(member, memberClazz) = (unsigned long)m->clazz;
		}
	}
	if(error && !ARG(3) && !(*env)->ExceptionOccurred(env)) {
		sprintf(message, "%.80s.%.40s%.70s", clazz ? (char *)CLASS(clazz)->className : "?", name ? name : "?", type ? type : "?");
		RaiseException(env, error, message);
	}
	if(name) (*env)->ReleaseStringUTFChars(env, (jstring)FIELD(member, memberName), name);
	free(type);
	RESULT(error ? NULL : member);
}

static NATIVE(FieldOffset) {
	if(Ready(env)) RESULTLONG((long)Target((HEAPHANDLE)ARG(0)));
}

static NATIVE(FieldBase) {
	if(Ready(env)) RESULT(FIELD(ARG(0), memberClazz));
}

/* setCallSiteTarget...(CallSite, MethodHandle): nothing depends on the old one */
static NATIVE(SetCallSiteTarget) {
	static jfieldID target = 0;

	if(!target) target = (*env)->GetFieldID(env, (*env)->FindClass(env, "java/lang/invoke/CallSite"), "target", "Ljava/lang/invoke/MethodHandle;");
	FIELD(ARG(0), target) = ARG(1);
}

/*
 * defineClass0(ClassLoader, Class lookup, String name, byte[], int, int,
 * ProtectionDomain, boolean initialize, int flags, Object classData): also
 * classes that nobody can find by their name (hidden ones). Theirs gets an
 * end that no other one has.
 */
#define DEFINE_HIDDEN 2

static NATIVE(DefineClass0) {
	static unsigned long number = 0;
	unsigned long mine;
	char name[16];
	jclass clazz;

	if(!Ready(env)) return;
	name[0] = 0;
	if(ARG(8) & DEFINE_HIDDEN) {
		Forbid();
		mine = ++number;
		Permit();
		sprintf(name, "\001+0x%08lx", mine);
	}
	clazz = J_DefineClass(env, name, OBJ(0), (jbyte *)ELEMENTS(ARG(3)) + ARG(4), ARG(5));
	if(!clazz) {
		if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/ClassFormatError", "hidden class");
		return;
	}
	FIELD(clazz, classData) = ARG(9);
	if(ARG(7) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;
	RESULT(clazz);
}

int Java17IsHidden(struct ClassInfo *cl) {
	const char *end = strrchr((char *)cl->className, '+');
	return end && !strncmp(end, "+0x", 3) && strlen(end) == 11 && cl->className[0] != '[';
}

static NATIVE(IsHidden) { RESULT(Java17IsHidden(CLASS(ARG(0)))); }

/* A frame that a stack trace leaves out */
int Java17HiddenFrame(struct MethodInfo *m) {
	struct ClassInfo *cl = CLASS(m->clazz);
	const char *name = (const char *)cl->className;

	if(cl->loader || strncmp(name, "java/lang/invoke/", 17)) return strstr(name, "$$Lambda$") && Java17IsHidden(cl);
	return !strncmp(name + 17, "LambdaForm$", 11) || strstr(name + 17, "$Holder") || Java17IsHidden(cl);
}

/* Constants */

static jobject Box(JNIEnv *env, const char *clazz, const char *type, jvalue value) {
	jclass cl = (*env)->FindClass(env, clazz);
	jmethodID valueOf = cl ? (*env)->GetStaticMethodID(env, cl, "valueOf", type) : NULL;

	return valueOf ? (*env)->CallStaticObjectMethodA(env, cl, valueOf, &value) : NULL;
}

/* A method handle in the constant pool */
static jobject HandleConstant(JNIEnv *env, struct ClassInfo *cl, HEAPHANDLE caller, struct ConstPoolHandleContent *content) {
	struct ConstPoolRefContent *ref;
	struct ConstPoolNameAndTypeContent *nameAndType;
	const char *type;
	jvalue args[5];
	int kind = content->kind;

	if(content->object) return (jobject)content->object;
	if(content->index <= 0 || content->index >= cl->constPoolCount || cl->constPool[content->index].type < CONSTPOOL_TYPE_FIELDREF ||
	   cl->constPool[content->index].type > CONSTPOOL_TYPE_INTERFACEMETHODREF) {
		RaiseException(env, "java/lang/ClassFormatError", "method handle");
		return NULL;
	}
	ref = (struct ConstPoolRefContent *)cl->constPool[content->index].content;
	nameAndType = (struct ConstPoolNameAndTypeContent *)cl->constPool[ref->nameAndTypeIndex].content;
	type = (const char *)cl->constPool[nameAndType->descriptorIndex].content;
	args[0].l = (jobject)caller;
	args[1].i = kind;
	args[2].l = Java17PoolClass(env, cl, ref->classIndex);
	if(!args[2].l) return NULL;
	args[3].l = InternString(env, (char *)cl->constPool[nameAndType->nameIndex].content, NULL);
	args[4].l = *type == '(' ? MethodTypeOf(env, cl, type) : Java17TypeClass(env, cl->loader, type);
	if((*env)->ExceptionOccurred(env)) return NULL;
	args[0].l = (*env)->CallStaticObjectMethodA(env, natives, linkHandle, args);
	if((*env)->ExceptionOccurred(env)) return NULL;
	Java17Keep(args[0].l);
	if(!content->object) content->object = args[0].l;
	return (jobject)content->object;
}

/* The arguments that a bootstrap method gets from the class file. Returns
   the method handle; *result: null, the only argument, or an Object[] */
static jobject Bootstrap(JNIEnv *env, struct ClassInfo *cl, HEAPHANDLE caller, int number, jobject *result) {
	const unsigned char *p = cl->bootstrapMethods;
	int count = p ? (p[0] << 8) | p[1] : 0, i;
	jobjectArray array = NULL;
	jobject handle, argument;

	*result = NULL;
	if(number >= count) {
		RaiseException(env, "java/lang/ClassFormatError", "BootstrapMethods");
		return NULL;
	}
	for(p += 2; number > 0; number--) p += 4 + 2 * ((p[2] << 8) | p[3]);
	i = (p[0] << 8) | p[1];
	if(i <= 0 || i >= cl->constPoolCount || cl->constPool[i].type != CONSTPOOL_TYPE_METHODHANDLE) {
		RaiseException(env, "java/lang/ClassFormatError", "BootstrapMethods");
		return NULL;
	}
	handle = HandleConstant(env, cl, caller, (struct ConstPoolHandleContent *)cl->constPool[i].content);
	if(!handle) return NULL;
	count = (p[2] << 8) | p[3];
	if(count > 1) {
		array = (*env)->NewObjectArray(env, count, (*env)->FindClass(env, "java/lang/Object"), NULL);
		if(!array) return NULL;
		*result = array;
	}
	for(i = 0; i < count; i++) {
		argument = Java17Constant(env, caller, (p[4 + 2 * i] << 8) | p[5 + 2 * i]);
		if((*env)->ExceptionOccurred(env)) return NULL;
		if(array) ((jobject *)ELEMENTS(array))[i] = argument;
		else *result = argument;
	}
	return handle;
}

/* A constant that a bootstrap method makes (dynamic) */
static jobject DynamicConstant(JNIEnv *env, struct ClassInfo *cl, HEAPHANDLE caller, int index) {
	struct ConstPoolRefContent *ref = (struct ConstPoolRefContent *)cl->constPool[index].content;
	struct ConstPoolNameAndTypeContent *nameAndType = (struct ConstPoolNameAndTypeContent *)cl->constPool[ref->nameAndTypeIndex].content;
	jvalue args[6];
	jobject value;

	if(ref->cacheClass) return (jobject)ref->cacheMethod;
	if(!Ready(env)) return NULL;
	args[0].l = (jobject)caller;
	args[1].i = index;
	args[2].l = Bootstrap(env, cl, caller, ref->classIndex, &args[5].l);
	if(!args[2].l) return NULL;
	args[3].l = InternString(env, (char *)cl->constPool[nameAndType->nameIndex].content, NULL);
	args[4].l = Java17TypeClass(env, cl->loader, (char *)cl->constPool[nameAndType->descriptorIndex].content);
	if(!args[4].l) return NULL;
	value = (*env)->CallStaticObjectMethodA(env, natives, linkConstant, args);
	if((*env)->ExceptionOccurred(env)) return NULL;
	if(value) Java17Keep(value);
	Forbid();
	if(!ref->cacheClass) {
		ref->cacheMethod = value;
		ref->cacheClass = ref;		// (there is a value, it may be null)
	}
	Permit();
	return (jobject)ref->cacheMethod;
}

/* A constant as an object. (null is also possible: look for an exception) */
jobject Java17Constant(JNIEnv *env, HEAPHANDLE caller, int index) {
	struct ClassInfo *cl = CLASS(caller);
	void *content;
	jvalue value;
	jobject type;

	if(index <= 0 || index >= cl->constPoolCount) {
		RaiseException(env, "java/lang/ClassFormatError", "constant");
		return NULL;
	}
	content = cl->constPool[index].content;
	switch(cl->constPool[index].type) {
		case CONSTPOOL_TYPE_INTEGER:
			value.i = ((struct ConstPoolIntegerContent *)content)->intValue;
			return Box(env, "java/lang/Integer", "(I)Ljava/lang/Integer;", value);
		case CONSTPOOL_TYPE_FLOAT:
			value.f = ((struct ConstPoolFloatContent *)content)->floatValue;
			return Box(env, "java/lang/Float", "(F)Ljava/lang/Float;", value);
		case CONSTPOOL_TYPE_LONG:
			value.j = ((struct ConstPoolLongContent *)content)->longValue;
			return Box(env, "java/lang/Long", "(J)Ljava/lang/Long;", value);
		case CONSTPOOL_TYPE_DOUBLE:
			value.d = ((struct ConstPoolDoubleContent *)content)->doubleValue;
			return Box(env, "java/lang/Double", "(D)Ljava/lang/Double;", value);
		case CONSTPOOL_TYPE_STRING: {
			struct ConstPoolStringContent *string = (struct ConstPoolStringContent *)content;
			if(!string->string) string->string = InternString(env, (char *)cl->constPool[string->stringIndex].content, NULL);
			return (jobject)string->string;
		}
		case CONSTPOOL_TYPE_CLASS:
			return Java17PoolClass(env, cl, index);
		case CONSTPOOL_TYPE_METHODHANDLE:
			return Ready(env) ? HandleConstant(env, cl, caller, (struct ConstPoolHandleContent *)content) : NULL;
		case CONSTPOOL_TYPE_METHODTYPE: {
			struct ConstPoolHandleContent *mt = (struct ConstPoolHandleContent *)content;
			if(!mt->object) {
				type = MethodTypeOf(env, cl, (char *)cl->constPool[mt->index].content);
				if((*env)->ExceptionOccurred(env)) return NULL;
				Java17Keep(type);
				if(!mt->object) mt->object = type;
			}
			return (jobject)mt->object;
		}
		case CONSTPOOL_TYPE_DYNAMIC:
			return DynamicConstant(env, cl, caller, index);
	}
	RaiseException(env, "java/lang/ClassFormatError", "constant");
	return NULL;
}

/* ldc, ldc_w and ldc2_w of a handle, a type or a dynamic constant */
void Java17LoadConstant(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index) {
	struct ClassInfo *cl = CLASS(method->clazz);
	jobject value = Java17Constant(env, method->clazz, index);
	struct ConstPoolRefContent *ref;
	const char *type = "L";
	unsigned long *place;

	if((*env)->ExceptionOccurred(env)) return;
	if(cl->constPool[index].type == CONSTPOOL_TYPE_DYNAMIC) {
		ref = (struct ConstPoolRefContent *)cl->constPool[index].content;
		type = (char *)cl->constPool[((struct ConstPoolNameAndTypeContent *)cl->constPool[ref->nameAndTypeIndex].content)->descriptorIndex].content;
	}
	if(*type == 'L' || *type == '[') {
		RESULT(value);
		return;
	}
	// a primitive one: out of its object, whose only field it is
	place = &FIELD(value, (*env)->GetFieldID(env, (*env)->GetObjectClass(env, value), "value", type));
	RESULT(place[0]);
	if(*type == 'J' || *type == 'D') RESULT(place[1]);
}

/* Links a call; the first thread that has found something wins */
static struct Site *NewSite(JNIEnv *env, struct ConstPoolRefContent *ref, int kind, int slots, jobject member, jobjectArray appendix) {
	struct Site *site = ClassMemAlloc(sizeof(struct Site));

	if(!site) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return NULL;
	}
	site->kind = kind;
	site->slots = slots;
	if(kind == SITE_LINKED) {
		site->method = (struct MethodInfo *)Target((HEAPHANDLE)member);
		site->appendix = (HEAPHANDLE)*(jobject *)ELEMENTS(appendix);
		if(site->appendix) Java17Keep((jobject)site->appendix);
		if(!site->method || site->method->parameterCount != slots + (site->appendix != NULL)) {
			RaiseException(env, "java/lang/InternalError", site->method ? site->method->type : "no method for this call");
			return NULL;
		}
	}
	Forbid();
	if(!ref->specialMethod) ref->specialMethod = site;
	site = (struct Site *)ref->specialMethod;
	Permit();
	return site;
}

/* The frame for the method that a linked call runs. The arguments are taken
   from the stack. NULL: exception */
static struct MethodFrame *CallSite(JNIEnv *env, struct MethodFrame *frame, struct Site *site) {
	unsigned long *args = &frame->stack[frame->stackPointer - site->slots];
	int slots = site->slots, i;
	struct MethodInfo *m = NULL;
	struct MethodFrame *newFrame;
	unsigned long entry;

	switch(site->kind) {
		case SITE_LINKED:
			m = site->method;
			break;
		case SITE_BASIC:
			if(!args[0]) break;
			entry = FIELD(args[0], handleForm);
			entry = entry ? FIELD(entry, formEntry) : 0;
			m = (struct MethodInfo *)Target((HEAPHANDLE)entry);
			break;
		case SITE_STATIC: case SITE_SPECIAL:
			m = (struct MethodInfo *)Target((HEAPHANDLE)args[--slots]);
			if(site->kind == SITE_SPECIAL && !args[0]) m = NULL;
			break;
		default:
			m = (struct MethodInfo *)Target((HEAPHANDLE)args[--slots]);
			if(!args[0]) m = NULL;
			if(m && !(m->flags & METHOD_FLAG_PRIVATE)) {
				m = Java17VirtualMethod(env, (HEAPHANDLE)args[0], m);
				if(!m) return NULL;
			}
			break;
	}
	if(!m) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return NULL;
	}
	if(m->flags & METHOD_FLAG_ABSTRACT) {
		RaiseException(env, "java/lang/AbstractMethodError", m->name);
		return NULL;
	}
	i = m->parameterCount + !(m->flags & METHOD_FLAG_STATIC);
	if(slots + (site->appendix != NULL) != i) {
		RaiseException(env, "java/lang/InternalError", m->type);
		return NULL;
	}
	newFrame = CreateNewFrame(env, m);
	if(!newFrame) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return NULL;
	}
	newFrame->prev = frame;
	newFrame->caller = frame;
	for(i = 0; i < slots; i++) newFrame->locals[i] = args[i];
	if(site->appendix) newFrame->locals[i] = (unsigned long)site->appendix;
	frame->stackPointer -= site->slots;
	if(m->flags & METHOD_FLAG_SYNCHRONIZED)
		ObjectLock(env, m->flags & METHOD_FLAG_STATIC ? m->clazz : (HEAPHANDLE)newFrame->locals[0]);
	return newFrame;
}

/*
 * A call of invokevirtual or invokestatic that has no method yet: is it one
 * of those of java.lang.invoke? Then the frame for its method is in *result
 * (NULL: exception).
 */
int Java17Invoke(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, struct ConstPoolRefContent *ref, struct MethodFrame **result) {
	struct Site *site = (struct Site *)ref->specialMethod;
	struct ClassInfo *cl;
	struct ConstPoolNameAndTypeContent *nameAndType;
	const char *name, *type;
	jclass clazz;
	jobject member;
	jvalue args[6];
	int kind, slots;

	*result = NULL;
	if(!site) {
		cl = CLASS(method->clazz);
		name = (const char *)cl->constPool[((struct ConstPoolClassContent *)cl->constPool[ref->classIndex].content)->nameIndex].content;
		if(strncmp(name, "java/lang/invoke/", 17) || (strcmp(name + 17, "MethodHandle") && strcmp(name + 17, "VarHandle"))) return 0;
		nameAndType = (struct ConstPoolNameAndTypeContent *)cl->constPool[ref->nameAndTypeIndex].content;
		name = (const char *)cl->constPool[nameAndType->nameIndex].content;
		type = (const char *)cl->constPool[nameAndType->descriptorIndex].content;
		clazz = Java17PoolClass(env, cl, ref->classIndex);
		if(!clazz) return 1;
		if(!Java17IsPolymorphic((HEAPHANDLE)clazz, name)) return 0;
		if(!Ready(env)) return 1;
		kind = DirectKind(name);
		slots = Slots(type) + (kind == SITE_BASIC || kind < 0);
		member = NULL;
		if(kind < 0) {
			kind = SITE_LINKED;
			args[0].l = (jobject)method->clazz;
			args[1].i = REF_VIRTUAL;
			args[2].l = clazz;
			args[3].l = InternString(env, name, NULL);
			args[4].l = MethodTypeOf(env, cl, type);
			if((*env)->ExceptionOccurred(env)) return 1;
			args[5].l = (*env)->NewObjectArray(env, 1, (*env)->FindClass(env, "java/lang/Object"), NULL);
			if(!args[5].l) return 1;
			member = (*env)->CallStaticObjectMethodA(env, natives, linkMethod, args);
			if((*env)->ExceptionOccurred(env)) return 1;
		}
		site = NewSite(env, ref, kind, slots, member, (jobjectArray)args[5].l);
		if(!site) return 1;
	}
	*result = CallSite(env, frame, site);
	return 1;
}

/* invokedynamic. NULL: exception */
struct MethodFrame *Java17InvokeDynamic(JNIEnv *env, struct MethodInfo *method, struct MethodFrame *frame, int index) {
	struct ClassInfo *cl = CLASS(method->clazz);
	struct ConstPoolRefContent *ref;
	struct ConstPoolNameAndTypeContent *nameAndType;
	struct Site *site;
	const char *type;
	jobject member;
	jvalue args[7];

	if(index <= 0 || index >= cl->constPoolCount || cl->constPool[index].type != CONSTPOOL_TYPE_INVOKEDYNAMIC) {
		RaiseException(env, "java/lang/ClassFormatError", "invokedynamic");
		return NULL;
	}
	ref = (struct ConstPoolRefContent *)cl->constPool[index].content;
	site = (struct Site *)ref->specialMethod;
	if(!site) {
		if(!Ready(env)) return NULL;
		nameAndType = (struct ConstPoolNameAndTypeContent *)cl->constPool[ref->nameAndTypeIndex].content;
		type = (const char *)cl->constPool[nameAndType->descriptorIndex].content;
		args[0].l = (jobject)method->clazz;
		args[1].i = index;
		args[2].l = Bootstrap(env, cl, method->clazz, ref->classIndex, &args[5].l);
		if(!args[2].l) return NULL;
		args[3].l = InternString(env, (char *)cl->constPool[nameAndType->nameIndex].content, NULL);
		args[4].l = MethodTypeOf(env, cl, type);
		if((*env)->ExceptionOccurred(env)) return NULL;
		args[6].l = (*env)->NewObjectArray(env, 1, (*env)->FindClass(env, "java/lang/Object"), NULL);
		if(!args[6].l) return NULL;
		member = (*env)->CallStaticObjectMethodA(env, natives, linkCallSite, args);
		if((*env)->ExceptionOccurred(env)) return NULL;
		site = NewSite(env, ref, SITE_LINKED, Slots(type), member, (jobjectArray)args[6].l);
		if(!site) return NULL;
	}
	return CallSite(env, frame, site);
}

#define MHN(name, type, function) { "java/lang/invoke/MethodHandleNatives", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	MHN("registerNatives", "()V", J17_Nothing),
	MHN("init", "(Ljava/lang/invoke/MemberName;Ljava/lang/Object;)V", Init),
	MHN("expand", "(Ljava/lang/invoke/MemberName;)V", Expand),
	MHN("resolve", "(Ljava/lang/invoke/MemberName;Ljava/lang/Class;IZ)Ljava/lang/invoke/MemberName;", Resolve),
	MHN("getMembers", "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/String;ILjava/lang/Class;I[Ljava/lang/invoke/MemberName;)I", J17_Zero),
	MHN("objectFieldOffset", "(Ljava/lang/invoke/MemberName;)J", FieldOffset),
	MHN("staticFieldOffset", "(Ljava/lang/invoke/MemberName;)J", FieldOffset),
	MHN("staticFieldBase", "(Ljava/lang/invoke/MemberName;)Ljava/lang/Object;", FieldBase),
	MHN("setCallSiteTargetNormal", "(Ljava/lang/invoke/CallSite;Ljava/lang/invoke/MethodHandle;)V", SetCallSiteTarget),
	MHN("setCallSiteTargetVolatile", "(Ljava/lang/invoke/CallSite;Ljava/lang/invoke/MethodHandle;)V", SetCallSiteTarget),
	MHN("clearCallSiteContext", "(Ljava/lang/invoke/MethodHandleNatives$CallSiteContext;)V", J17_Nothing),
	MHN("getNamedCon", "(I[Ljava/lang/Object;)I", J17_Zero),
	{ "java/lang/ClassLoader", "defineClass0", "(Ljava/lang/ClassLoader;Ljava/lang/Class;Ljava/lang/String;[BIILjava/security/ProtectionDomain;ZILjava/lang/Object;)Ljava/lang/Class;", DefineClass0, SPECIAL },
	{ "java/lang/Class", "isHidden", "()Z", IsHidden, SPECIAL },
};

struct JNINativeLibrary java17Invoke = { "java17Invoke", 1, COUNT(methods), methods };

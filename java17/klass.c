/*
 * File:    java17/klass.c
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
 * java.lang.Class and what belongs to it: class loaders, modules, reflection
 */

#include "java17.h"
#include "java_lang_VMClass.h"
#include "java_lang_VMClassLoader.h"
#include "java_lang_VMSystem.h"
#include "java_lang_reflect_Const.h"
#include "java_lang_reflect_Meth.h"
#include <proto/exec.h>

jobjectArray GetExceptionTypes(JNIEnv *env, struct ClassInfo *clInfo, struct MethodInfo *method);
extern jclass primitiveVoid, primitiveBoolean, primitiveByte, primitiveChar, primitiveShort, primitiveInt, primitiveLong, primitiveFloat, primitiveDouble;

/* Where these fields are in a class, 0: java.lang.Class is not there yet */
static jfieldID nameID, loaderID, moduleID, componentID, unnamedModuleID;

/*
 * The modules with a name. Most programs have only those of the class
 * library; a class without one belongs to the unnamed module of its loader.
 */
struct Module {
	struct Module *next;
	HEAPHANDLE module, loader;
	int packageCount;
	char *packages[1];		/* with slashes */
};
static struct Module *modules = NULL;
static HEAPHANDLE baseModule = NULL, bootUnnamed = NULL;

char *Java17ClassName(const char *name, int dots) {
	char *copy = strdup(name), *p;

	// (a hidden class has a slash in its name)
	if(dots && copy && (p = strstr(copy, "+0x")) != NULL && strlen(p) == 11) *p = 1;
	for(p = copy; p && *p; p++) {
		if(dots ? *p == '/' : *p == '.') *p = dots ? '.' : '/';
		else if(*p == 1) *p = '/';
	}
	return copy;
}

/* A String with the name of a class for the VM, NULL: exception */
static char *NameArgument(JNIEnv *env, jstring string) {
	const char *text = string ? (*env)->GetStringUTFChars(env, string, NULL) : NULL;
	char *name = text ? Java17ClassName(text, 0) : NULL;

	if(text) (*env)->ReleaseStringUTFChars(env, string, text);
	if(!string) RaiseException(env, "java/lang/NullPointerException", NULL);
	else if(!name) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
	return name;
}

/*
 * Can this be the name of a class that somebody looks for? The VM itself
 * finds int.class under the name "int", but a program must not get it with
 * Class.forName(), and "[int" is no array.
 */
static int IsClassName(const char *name) {
	static const char *const primitives[] = { "boolean", "byte", "char", "short", "int", "long", "float", "double", "void" };
	unsigned int i;

	if(name[0] == '[') {
		while(*name == '[') name++;
		if(*name == 'L') return name[1] && name[strlen(name) - 1] == ';';
		return *name && !name[1] && strchr("ZBCSIJFD", *name);
	}
	for(i = 0; i < sizeof(primitives) / sizeof(primitives[0]); i++) if(!strcmp(name, primitives[i])) return 0;
	return 1;
}

/* The class for one type of a descriptor */
jclass Java17TypeClass(JNIEnv *env, HEAPHANDLE loader, const char *type) {
	switch(*type) {
		case 'V': return primitiveVoid;
		case 'Z': return primitiveBoolean;
		case 'B': return primitiveByte;
		case 'C': return primitiveChar;
		case 'S': return primitiveShort;
		case 'I': return primitiveInt;
		case 'J': return primitiveLong;
		case 'F': return primitiveFloat;
		case 'D': return primitiveDouble;
	}
	return JaRequireType(env, loader, type);
}

static HEAPHANDLE ModuleOf(struct ClassInfo *cl) {
	const char *name = (const char *)cl->className, *end;
	struct Module *m;
	int i, length;

	while(*name == '[') name++;
	if(name != (const char *)cl->className) {
		if(*name != 'L') return baseModule;
		name++;
	}
	if(!cl->loader && !modules) return baseModule;
	end = strrchr(name, '/');
	length = end ? end - name : 0;
	for(m = modules; m && length; m = m->next) {
		if(m->loader != cl->loader) continue;
		for(i = 0; i < m->packageCount; i++)
			if(!strncmp(m->packages[i], name, length) && !m->packages[i][length]) return m->module;
	}
	if(!cl->loader) return length || !bootUnnamed ? baseModule : bootUnnamed;
	return (HEAPHANDLE)FIELD(cl->loader, unnamedModuleID);
}

/* Fills in the fields of java.lang.Class that the VM is responsible for */
void Java17ClassMade(JNIEnv *env, HEAPHANDLE clazz) {
	struct ClassInfo *cl = CLASS(clazz);

	Java17FastMethods(cl);
	if(!loaderID || !cl->className) return;
	FIELD(clazz, loaderID) = (unsigned long)cl->loader;
	FIELD(clazz, moduleID) = (unsigned long)ModuleOf(cl);
	if(cl->className[0] == '[')
		FIELD(clazz, componentID) = (unsigned long)Java17TypeClass(env, cl->loader, (char *)cl->className + 1);
}

static void ClassMade(JNIEnv *env, HEAPHANDLE clazz, void *data) {
	Java17ClassMade(env, clazz);
}

/* A new module, data: only a class from its packages gets another one */
static void ModuleMade(JNIEnv *env, HEAPHANDLE clazz, void *data) {
	struct ClassInfo *cl = CLASS(clazz);

	if(loaderID && cl->className && cl->loader == ((struct Module *)data)->loader)
		FIELD(clazz, moduleID) = (unsigned long)ModuleOf(cl);
}

/* java.lang.Class is there: now for those that were loaded before */
void Java17ClassesReady(JNIEnv *env) {
	jclass clazz = (*env)->FindClass(env, "java/lang/Class");
	jclass loader = (*env)->FindClass(env, "java/lang/ClassLoader");

	unnamedModuleID = (*env)->GetFieldID(env, loader, "unnamedModule", "Ljava/lang/Module;");
	nameID = (*env)->GetFieldID(env, clazz, "name", "Ljava/lang/String;");
	moduleID = (*env)->GetFieldID(env, clazz, "module", "Ljava/lang/Module;");
	componentID = (*env)->GetFieldID(env, clazz, "componentType", "Ljava/lang/Class;");
	loaderID = (*env)->GetFieldID(env, clazz, "classLoader", "Ljava/lang/ClassLoader;");
	ForEachClass(env, ClassMade, NULL);
}

/* Not garbage any more, whoever refers to it */
void Java17Keep(jobject obj) {
	Forbid();
	((struct JavaHeapEntry *)obj)->status |= MEM_STATUS_ALWAYSREACHED;
	Permit();
}

/*
 * A class with a static initializer that has failed cannot be used any more.
 * As in the JDK every later NoClassDefFoundError has as its cause what went
 * wrong the first time: an ExceptionInInitializerError with a text and the
 * stack trace (not the exception itself, it may hold on to a lot).
 */
static struct Failure {
	struct Failure *next;
	HEAPHANDLE clazz;
	jobject error;
} *failures = NULL;

static jobject CallNamed(JNIEnv *env, jobject object, const char *clazz, const char *name, const char *type) {
	jclass c = (*env)->FindClass(env, clazz);
	jmethodID m = c ? (*env)->GetMethodID(env, c, name, type) : NULL;

	return m ? (*env)->CallObjectMethod(env, object, m) : NULL;
}

/* The exception is pending and stays so */
void Java17InitializerFailed(JNIEnv *env, HEAPHANDLE clazz) {
	jthrowable first = (*env)->ExceptionOccurred(env);
	jobject text, message, thread, trace, error = NULL;
	jclass c;
	jmethodID m;
	const char *what = NULL, *why = NULL, *who = NULL;
	char line[400];
	struct Failure *f;

	(*env)->ExceptionClear(env);
	text = CallNamed(env, (jobject)(*env)->GetObjectClass(env, first), "java/lang/Class", "getName", "()Ljava/lang/String;");
	message = CallNamed(env, first, "java/lang/Throwable", "getMessage", "()Ljava/lang/String;");
	c = (*env)->FindClass(env, "java/lang/Thread");
	m = c ? (*env)->GetStaticMethodID(env, c, "currentThread", "()Ljava/lang/Thread;") : NULL;
	thread = m ? (*env)->CallStaticObjectMethod(env, c, m) : NULL;
	if(thread) thread = CallNamed(env, thread, "java/lang/Thread", "getName", "()Ljava/lang/String;");
	if(text) what = (*env)->GetStringUTFChars(env, text, NULL);
	if(message) why = (*env)->GetStringUTFChars(env, message, NULL);
	if(thread) who = (*env)->GetStringUTFChars(env, thread, NULL);
	snprintf(line, sizeof(line), "Exception %s%s%.200s [in thread \"%.80s\"]", what ? what : "?", why ? ": " : "", why ? why : "", who ? who : "?");
	if(what) (*env)->ReleaseStringUTFChars(env, text, what);
	if(why) (*env)->ReleaseStringUTFChars(env, message, why);
	if(who) (*env)->ReleaseStringUTFChars(env, thread, who);
	if(!(*env)->ExceptionOccurred(env)) {
		c = (*env)->FindClass(env, "java/lang/ExceptionInInitializerError");
		m = c ? (*env)->GetMethodID(env, c, "<init>", "(Ljava/lang/String;)V") : NULL;
		if(m) error = (*env)->NewObject(env, c, m, (*env)->NewStringUTF(env, line));
		trace = error ? CallNamed(env, first, "java/lang/Throwable", "getStackTrace", "()[Ljava/lang/StackTraceElement;") : NULL;
		m = trace ? (*env)->GetMethodID(env, c, "setStackTrace", "([Ljava/lang/StackTraceElement;)V") : NULL;
		if(m) (*env)->CallVoidMethod(env, error, m, trace);
	}
	if((*env)->ExceptionOccurred(env)) (*env)->ExceptionClear(env);
	else if(error && (f = malloc(sizeof(*f)))) {
		Java17Keep(error);
		f->clazz = clazz;
		f->error = error;
		Forbid();
		f->next = failures;
		failures = f;
		Permit();
	}
	(*env)->Throw(env, first);
}

/* Gives the pending NoClassDefFoundError its cause */
void Java17WhyFailed(JNIEnv *env, HEAPHANDLE clazz) {
	jthrowable error = (*env)->ExceptionOccurred(env);
	struct Failure *f;
	jclass c;
	jmethodID m;

	Forbid();
	for(f = failures; f && f->clazz != clazz; f = f->next);
	Permit();
	if(!f || !error) return;
	(*env)->ExceptionClear(env);
	c = (*env)->FindClass(env, "java/lang/Throwable");
	m = c ? (*env)->GetMethodID(env, c, "initCause", "(Ljava/lang/Throwable;)Ljava/lang/Throwable;") : NULL;
	if(m) (*env)->CallObjectMethod(env, error, m, f->error);
	if((*env)->ExceptionOccurred(env)) (*env)->ExceptionClear(env);
	(*env)->Throw(env, error);
}

/* defineModule0(Module, boolean isOpen, String version, String location, Object[] packages) */
static NATIVE(DefineModule) {
	jclass moduleClass = (*env)->GetObjectClass(env, OBJ(0));
	jfieldID loaderField = (*env)->GetFieldID(env, moduleClass, "loader", "Ljava/lang/ClassLoader;");
	jfieldID nameField = (*env)->GetFieldID(env, moduleClass, "name", "Ljava/lang/String;");
	int count = ARG(4) ? LENGTH(ARG(4)) : 0, i;
	struct Module *m = calloc(1, sizeof(struct Module) + count * sizeof(char *));
	const char *text;

	if(!m) {
		RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	Java17Keep(OBJ(0));
	m->module = (HEAPHANDLE)ARG(0);
	m->loader = (HEAPHANDLE)FIELD(ARG(0), loaderField);
	text = (*env)->GetStringUTFChars(env, (jstring)FIELD(ARG(0), nameField), NULL);
	if(text && !strcmp(text, "java.base")) {
		// It has the first classes, and all that no other one has
		baseModule = m->module;
		(*env)->ReleaseStringUTFChars(env, (jstring)FIELD(ARG(0), nameField), text);
		free(m);
		ForEachClass(env, ClassMade, NULL);
	}
	else {
		if(text) (*env)->ReleaseStringUTFChars(env, (jstring)FIELD(ARG(0), nameField), text);
		for(i = 0; i < count; i++) {
			char *name = NameArgument(env, ((jstring *)ELEMENTS(ARG(4)))[i]);
			if(!name) break;
			m->packages[m->packageCount++] = name;
		}
		Forbid();
		m->next = modules;
		modules = m;
		Permit();
		if(m->packageCount) ForEachClass(env, ModuleMade, m);
	}
}

static NATIVE(SetBootUnnamedModule) {
	Java17Keep(OBJ(0));
	bootUnnamed = (HEAPHANDLE)ARG(0);
}

/* The name is computed once */
static NATIVE(InitClassName) {
	char *name = Java17ClassName((char *)CLASS(ARG(0))->className, 1);
	jstring result = name ? InternString(env, name, NULL) : NULL;

	free(name);
	if(!result) {
		if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		return;
	}
	FIELD(ARG(0), nameID) = (unsigned long)result;
	RESULT(result);
}

/* forName0(String, boolean initialize, ClassLoader, Class caller) */
static NATIVE(ForName) {
	char *name;
	const char *text;
	unsigned long refused = osMemRefused;
	jclass clazz = NULL;

	name = NameArgument(env, OBJ(0));
	if(!name) return;
	// (a name with slashes, or L...; are no names of classes)
	text = (*env)->GetStringUTFChars(env, OBJ(0), NULL);
	if(text && !strchr(text, '/') && IsClassName(name)) clazz = JaFindClass(env, (HEAPHANDLE)ARG(2), name);
	if(!clazz && !(*env)->ExceptionOccurred(env)) {
		if(refused != osMemRefused) RaiseException(env, "java/lang/OutOfMemoryError", NULL);
		else RaiseException(env, "java/lang/ClassNotFoundException", text);
	}
	if(text) (*env)->ReleaseStringUTFChars(env, OBJ(0), text);
	free(name);
	if(!clazz) return;
	if(ARG(1) && !(CLASS(clazz)->status & CLASS_STATUS_INITIALIZED) && !InitializeClass(env, (HEAPHANDLE)clazz)) return;
	RESULT(clazz);
}

/* static, without the caller's class: null if there is none */
static NATIVE(FindBootstrapClass) {
	char *name = NameArgument(env, OBJ(0));
	jclass clazz = NULL;

	if(!name) return;
	if(IsClassName(name)) clazz = (*env)->FindClass(env, name);
	free(name);
	if(!(*env)->ExceptionOccurred(env)) RESULT(clazz);
}

static NATIVE(FindLoadedClass) {
	JavaVM *vm = (JavaVM *)(*env)->reserved0;
	char *name = NameArgument(env, OBJ(1));
	jclass clazz = NULL;

	if(!name) return;
	if(IsClassName(name)) clazz = (jclass)FindHeapClass(*vm, name, (void *)ARG(0));
	free(name);
	RESULT(clazz && (CLASS(clazz)->status & CLASS_STATUS_NUMBERED) ? clazz : NULL);
}

/* Where a class comes from. There are only a few of these objects, one for each JAR file */
void Java17SetDomain(jclass clazz, jobject domain) {
	if(!clazz || !domain) return;
	Java17Keep(domain);
	CLASS(clazz)->protectionDomain = (HEAPHANDLE)domain;
}

static NATIVE(GetProtectionDomain) { RESULT(CLASS(ARG(0))->protectionDomain); }

/* defineClass1(ClassLoader, String, byte[], int, int, ProtectionDomain, String) */
static NATIVE(DefineClass1) {
	jobject domain = OBJ(5);

	JAmiga_java_lang_VMClassLoader_defineClass(env, frame);
	if(!(*env)->ExceptionOccurred(env)) Java17SetDomain((jclass)frame->stack[frame->stackPointer - 1], domain);
}

/* defineClass2(ClassLoader, String, ByteBuffer, int, int, ...): the buffer is outside of the heap */
static NATIVE(DefineClass2) {
	jfieldID address = (*env)->GetFieldID(env, (*env)->GetObjectClass(env, OBJ(2)), "address", "J");
	char *name = ARG(1) ? NameArgument(env, OBJ(1)) : NULL;
	jclass clazz = J_DefineClass(env, name ? name : "", OBJ(0), (jbyte *)FIELD(ARG(2), address + 4) + ARG(3), ARG(4));

	if(!clazz && !(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/ClassFormatError", name);
	free(name);
	Java17SetDomain(clazz, OBJ(5));
	RESULT(clazz);
}

/* The entry of the attribute InnerClasses about the class itself */
static struct InnerEntry *InnerOf(struct ClassInfo *cl) {
	int i, index;

	for(i = 0; cl->innerInfo && i < cl->innerInfo->count; i++) {
		index = cl->innerInfo->entries[i].inner;
		if(index <= 0 || index >= cl->constPoolCount || cl->constPool[index].type != CONSTPOOL_TYPE_CLASS) continue;
		index = ((struct ConstPoolClassContent *)cl->constPool[index].content)->nameIndex;
		if(!strcmp((char *)cl->constPool[index].content, (char *)cl->className)) return &cl->innerInfo->entries[i];
	}
	return NULL;
}

/* null: not inside of another class */
static NATIVE(GetSimpleBinaryName) {
	struct ClassInfo *cl = CLASS(ARG(0));
	struct InnerEntry *entry = InnerOf(cl);

	RESULT(entry && entry->name ? InternString(env, (char *)cl->constPool[entry->name].content, NULL) : NULL);
}

static int OuterLength(const struct ClassInfo *cl) {
	const char *name = (const char *)cl->className, *end = strchr(name, '$');
	return end ? end - name : (int)strlen(name);
}

/* Classes with the same outermost class are the members of one nest */
static NATIVE(AreNestMates) {
	struct ClassInfo *a = CLASS(ARG(0)), *b = CLASS(ARG(1));
	int length = OuterLength(a);

	RESULT(a == b || (a->loader == b->loader && length == OuterLength(b) && !strncmp((char *)a->className, (char *)b->className, length)));
}

jclass Java17NestHost(JNIEnv *env, jclass clazz) {
	struct ClassInfo *cl = CLASS(clazz);
	int length = OuterLength(cl);
	char *name = strdup((char *)cl->className);
	jclass host = NULL;

	if(name && name[0] != '[') {
		name[length] = 0;
		if(cl->innerInfo || Java17IsHidden(cl)) host = JaFindClass(env, cl->loader, name);
		(*env)->ExceptionClear(env);
	}
	free(name);
	return host ? host : clazz;
}

static NATIVE(GetNestHost) { RESULT(Java17NestHost(env, (jclass)ARG(0))); }

/* " module java.base of loader 'bootstrap'", behind the name of a class */
static void Whereabouts(JNIEnv *env, HEAPHANDLE clazz, char *to) {
	HEAPHANDLE module = (HEAPHANDLE)FIELD(clazz, moduleID), loader = CLASS(clazz)->loader;
	jstring name = NULL;
	const char *text;
	char *type;

	strcpy(to, "unnamed module");
	if(module) name = (jstring)FIELD(module, (*env)->GetFieldID(env, (*env)->GetObjectClass(env, (jobject)module), "name", "Ljava/lang/String;"));
	if(name && (text = (*env)->GetStringUTFChars(env, name, NULL))) {
		sprintf(to, "module %.60s", text);
		(*env)->ReleaseStringUTFChars(env, name, text);
	}
	to += strlen(to);
	if(!loader) {
		strcpy(to, " of loader 'bootstrap'");
		return;
	}
	name = (jstring)FIELD(loader, (*env)->GetFieldID(env, (*env)->FindClass(env, "java/lang/ClassLoader"), "name", "Ljava/lang/String;"));
	if(name && (text = (*env)->GetStringUTFChars(env, name, NULL))) {
		sprintf(to, " of loader '%.60s'", text);
		(*env)->ReleaseStringUTFChars(env, name, text);
	}
	else if((type = Java17ClassName((char *)CLASS((*env)->GetObjectClass(env, (jobject)loader))->className, 1))) {
		sprintf(to, " of loader %.80s @%lx", type, (unsigned long)loader);
		free(type);
	}
}

/* ClassCastException, with the words of the JDK */
void Java17CastError(JNIEnv *env, HEAPHANDLE from, HEAPHANDLE to) {
	char *a = Java17ClassName((char *)CLASS(from)->className, 1), *b = Java17ClassName((char *)CLASS(to)->className, 1);
	char whereA[200], whereB[200], text[1200];

	Whereabouts(env, from, whereA);
	Whereabouts(env, to, whereB);
	if(!strcmp(whereA, whereB))
		sprintf(text, "class %.180s cannot be cast to class %.180s (%.180s and %.180s are in %s)", a ? a : "", b ? b : "", a ? a : "", b ? b : "", whereA);
	else
		sprintf(text, "class %.180s cannot be cast to class %.180s (%.180s is in %s; %.180s is in %s)", a ? a : "", b ? b : "", a ? a : "", whereA, b ? b : "", whereB);
	free(a);
	free(b);
	RaiseException(env, "java/lang/ClassCastException", text);
}

/* The class cl, which is "from" or something above it */
HEAPHANDLE Java17HandleOf(JNIEnv *env, HEAPHANDLE from, struct ClassInfo *cl) {
	HEAPHANDLE found;
	int i;

	for(; from; from = CLASS(from)->superClass) {
		if(CLASS(from) == cl) return from;
		for(i = 0; i < CLASS(from)->interfaceCount; i++) {
			found = Java17HandleOf(env, CLASS(from)->interfaces[i], cl);
			if(found) return found;
		}
	}
	return NULL;
}

/* An array with the classes of all parameters */
jobjectArray Java17ParameterTypes(JNIEnv *env, struct ClassInfo *cl, const char *type) {
	jclass classClass = (*env)->FindClass(env, "java/lang/Class"), clazz;
	const char *p;
	jobjectArray result;
	int count = 0;

	for(p = type + 1; *p && *p != ')'; p++) {
		while(*p == '[') p++;
		if(*p == 'L') while(*p != ';') p++;
		count++;
	}
	result = (*env)->NewObjectArray(env, count, classClass, NULL);
	if(!result) return NULL;
	count = 0;
	for(p = type + 1; *p && *p != ')'; p++) {
		clazz = Java17TypeClass(env, cl->loader, p);
		if(!clazz) return NULL;
		((jobject *)ELEMENTS(result))[count++] = clazz;
		while(*p == '[') p++;
		if(*p == 'L') while(*p != ';') p++;
	}
	return result;
}

#define WANTED(flags) (!publicOnly || ((flags) & FIELD_FLAG_PUBLIC))

/* getDeclaredFields0(boolean publicOnly). The slot: that of an instance
   variable, or -1 - that of a static one */
static NATIVE(GetDeclaredFields) {
	jclass clazz = (jclass)ARG(0), fieldClass = (*env)->FindClass(env, "java/lang/reflect/Field");
	struct ClassInfo *cl = CLASS(clazz);
	jmethodID init = (*env)->GetMethodID(env, fieldClass, "<init>", "(Ljava/lang/Class;Ljava/lang/String;Ljava/lang/Class;IZILjava/lang/String;[B)V");
	int publicOnly = ARG(1) != 0, count = 0, i, n, *places;
	jobjectArray result;

	for(i = 0; i < cl->instanceVarCount; i++) if(WANTED(cl->instanceVars[i].flags)) count++;
	for(i = 0; i < cl->classVarCount; i++) if(WANTED(cl->classVars[i].flags)) count++;
	result = (*env)->NewObjectArray(env, count, fieldClass, NULL);
	if(!result) return;
	RESULT(result);
	// In the order of the class file: programs show or save them that way
	places = calloc(cl->classVarCount + cl->instanceVarCount + 1, sizeof(int));
	if(!places) return;
	for(i = -cl->classVarCount; i < cl->instanceVarCount; i++) {
		int order = i >= 0 ? cl->instanceVars[i].order : cl->classVars[-i - 1].order;
		if(order < cl->classVarCount + cl->instanceVarCount) places[order] = i;
	}
	count = 0;
	for(n = 0; n < cl->classVarCount + cl->instanceVarCount; n++) {
		struct FieldInfo *f = places[n] >= 0 ? &cl->instanceVars[places[n]] : &cl->classVars[-places[n] - 1];
		jclass type;
		jobject field;

		if(!WANTED(f->flags)) continue;
		type = Java17TypeClass(env, cl->loader, f->type);
		if(!type) break;
		field = (*env)->NewObject(env, fieldClass, init, clazz, InternString(env, f->name, NULL), type, (jint)f->flags,
			(jint)((f->flags & (FIELD_FLAG_FINAL | FIELD_FLAG_STATIC)) == (FIELD_FLAG_FINAL | FIELD_FLAG_STATIC)), (jint)places[n], NULL, NULL);
		if((*env)->ExceptionOccurred(env)) break;
		((jobject *)ELEMENTS(result))[count++] = field;
		Java17FieldAttributes(env, field, cl, f);
	}
	free(places);
}

static void DeclaredMethods(JNIEnv *env, struct MethodFrame *frame, int constructors) {
	jclass clazz = (jclass)ARG(0);
	jclass methodClass = (*env)->FindClass(env, constructors ? "java/lang/reflect/Constructor" : "java/lang/reflect/Method");
	struct ClassInfo *cl = CLASS(clazz);
	jmethodID init = (*env)->GetMethodID(env, methodClass, "<init>", constructors ?
		"(Ljava/lang/Class;[Ljava/lang/Class;[Ljava/lang/Class;IILjava/lang/String;[B[B)V" :
		"(Ljava/lang/Class;Ljava/lang/String;[Ljava/lang/Class;Ljava/lang/Class;[Ljava/lang/Class;IILjava/lang/String;[B[B[B)V");
	int publicOnly = ARG(1) != 0, count = 0, i;
	jobjectArray result, parameters, exceptions;
	jobject method;
	jclass type;

#define THIS_KIND(m) (WANTED((m)->flags) && (constructors ? !strcmp((m)->name, "<init>") : (m)->name[0] != '<'))
	for(i = 0; i < cl->methodCount; i++) if(THIS_KIND(&cl->methods[i])) count++;
	result = (*env)->NewObjectArray(env, count, methodClass, NULL);
	if(!result) return;
	RESULT(result);
	count = 0;
	for(i = 0; i < cl->methodCount; i++) {
		struct MethodInfo *m = &cl->methods[i];

		if(!THIS_KIND(m)) continue;
		parameters = Java17ParameterTypes(env, cl, m->type);
		exceptions = parameters ? GetExceptionTypes(env, cl, m) : NULL;
		if(!exceptions) return;
		if(constructors)
			method = (*env)->NewObject(env, methodClass, init, clazz, parameters, exceptions, (jint)(m->flags & METHOD_FLAGS_JAVA), (jint)i, NULL, NULL, NULL);
		else {
			type = Java17TypeClass(env, cl->loader, strchr(m->type, ')') + 1);
			if(!type) return;
			method = (*env)->NewObject(env, methodClass, init, clazz, InternString(env, m->name, NULL), parameters, type, exceptions,
				(jint)(m->flags & METHOD_FLAGS_JAVA), (jint)i, NULL, NULL, NULL, NULL);
		}
		if((*env)->ExceptionOccurred(env)) return;
		((jobject *)ELEMENTS(result))[count++] = method;
		Java17MethodAttributes(env, method, cl, m);
	}
}

static NATIVE(GetDeclaredMethods) { DeclaredMethods(env, frame, 0); }
static NATIVE(GetDeclaredConstructors) { DeclaredMethods(env, frame, 1); }

/* newInstance0(Constructor, Object[]): the one of JAmiga wants the class, too */
static NATIVE(NewInstance) {
	unsigned long locals[4], *old = frame->locals;
	jfieldID field = (*env)->GetFieldID(env, (*env)->GetObjectClass(env, OBJ(0)), "clazz", "Ljava/lang/Class;");

	locals[0] = ARG(0);
	locals[1] = ARG(1);
	locals[2] = FIELD(ARG(0), field);
	locals[3] = 0;
	// (the originals stay in the frame, where the garbage collector looks)
	frame->locals = locals;
	JAmiga_java_lang_reflect_Constructor_constructNative(env, frame);
	frame->locals = old;
}

/*
 * The method that called the one that asks. Reflection does not count.
 */
static NATIVE(GetCallerClass) {
	struct MethodFrame *f;
	struct ClassInfo *cl;
	int n = 0;

	for(f = frame->caller; f; f = f->caller) {
		if(!f->runningMethod || !f->runningMethod->clazz) continue;
		cl = CLASS(f->runningMethod->clazz);
		if(!strcmp(f->runningMethod->name, "invoke") && !strcmp((char *)cl->className, "java/lang/reflect/Method") && n) continue;
		if(!strncmp((char *)cl->className, "jdk/internal/reflect/", 21) && strstr((char *)cl->className, "Accessor")) continue;
		if(Java17HiddenFrame(f->runningMethod)) continue;
		if(n++ == 1) {
			RESULT(f->runningMethod->clazz);
			return;
		}
	}
	RESULT(NULL);
}

static NATIVE(GetClassAccessFlags) { RESULT(CLASS(ARG(0))->accessFlags & CLASS_FLAGS_JAVA); }

/* java.lang.reflect.Array */

static NATIVE(ArrayGetLength) {
	if(!ARG(0)) RaiseException(env, "java/lang/NullPointerException", NULL);
	else if(!(CLASS((*env)->GetObjectClass(env, OBJ(0)))->accessFlags & CLASS_FLAG_ARRAY))
		RaiseException(env, "java/lang/IllegalArgumentException", "Argument is not an array");
	else RESULT(LENGTH(ARG(0)));
}

static jobject NewArray(JNIEnv *env, jclass element, jint length) {
	if(length < 0) {
		RaiseException(env, "java/lang/NegativeArraySizeException", NULL);
		return NULL;
	}
	if(element == primitiveBoolean) return (*env)->NewBooleanArray(env, length);
	if(element == primitiveByte) return (*env)->NewByteArray(env, length);
	if(element == primitiveChar) return (*env)->NewCharArray(env, length);
	if(element == primitiveShort) return (*env)->NewShortArray(env, length);
	if(element == primitiveInt) return (*env)->NewIntArray(env, length);
	if(element == primitiveLong) return (*env)->NewLongArray(env, length);
	if(element == primitiveFloat) return (*env)->NewFloatArray(env, length);
	if(element == primitiveDouble) return (*env)->NewDoubleArray(env, length);
	if(!element || element == primitiveVoid) {
		RaiseException(env, element ? "java/lang/IllegalArgumentException" : "java/lang/NullPointerException", NULL);
		return NULL;
	}
	return (*env)->NewObjectArray(env, length, element, NULL);
}

static NATIVE(ArrayNew) {
	jobject result = NewArray(env, (jclass)ARG(0), (jint)ARG(1));
	if(!(*env)->ExceptionOccurred(env)) RESULT(result);
}

/* multiNewArray(Class, int[]) */
static jobject NewArrays(JNIEnv *env, jclass element, const jint *lengths, int count) {
	static const char letters[] = "ZBCSIJFD";
	struct ClassInfo *cl = CLASS(element);
	const char *base = (const char *)cl->className;
	char *type;
	jobject result;
	jclass clazz = element;
	int i;

	if(count == 1) return NewArray(env, element, lengths[0]);
	// (the class of the elements has one dimension less)
	type = malloc(strlen(base) + count + 3);
	if(!type) return NULL;
	memset(type, '[', count - 1);
	type[count - 1] = 0;
	for(i = 0; i < 8 && Java17TypeClass(env, NULL, letters + i) != element; i++) ;
	if(i < 8) sprintf(type + count - 1, "%.1s", letters + i);
	else sprintf(type + count - 1, base[0] == '[' ? "%s" : "L%s;", base);
	clazz = JaRequireType(env, cl->loader, type);
	free(type);
	if(!clazz) return NULL;
	result = NewArray(env, clazz, lengths[0]);
	for(i = 0; result && i < lengths[0]; i++) {
		jobject part = NewArrays(env, element, lengths + 1, count - 1);
		if(!part) return NULL;
		((jobject *)ELEMENTS(result))[i] = part;
	}
	return result;
}

static NATIVE(ArrayNewMultiple) {
	jint *lengths;
	int i, count;
	jobject result;

	if(!ARG(0) || !ARG(1)) {
		RaiseException(env, "java/lang/NullPointerException", NULL);
		return;
	}
	count = LENGTH(ARG(1));
	lengths = ELEMENTS(ARG(1));
	if(!count || count > 255 || (jclass)ARG(0) == primitiveVoid) {
		RaiseException(env, "java/lang/IllegalArgumentException", NULL);
		return;
	}
	for(i = 0; i < count; i++) if(lengths[i] < 0) {
		char text[16];
		sprintf(text, "%ld", (long)lengths[i]);
		RaiseException(env, "java/lang/NegativeArraySizeException", text);
		return;
	}
	result = NewArrays(env, (jclass)ARG(0), lengths, count);
	if(!(*env)->ExceptionOccurred(env)) RESULT(result);
}

/* getDeclaredClasses0(): the entries of InnerClasses with this class outside */
static int ClassAt(struct ClassInfo *cl, int index, const char *name) {
	if(index <= 0 || index >= cl->constPoolCount || cl->constPool[index].type != CONSTPOOL_TYPE_CLASS) return 0;
	index = ((struct ConstPoolClassContent *)cl->constPool[index].content)->nameIndex;
	return !strcmp((char *)cl->constPool[index].content, name);
}

static NATIVE(GetDeclaredClasses) {
	struct ClassInfo *cl = CLASS(ARG(0));
	jobjectArray result;
	int i, n = 0, count = cl->innerInfo ? cl->innerInfo->count : 0;

	for(i = 0; i < count; i++) if(ClassAt(cl, cl->innerInfo->entries[i].outer, (char *)cl->className)) n++;
	result = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/lang/Class"), NULL);
	if(!result) return;
	for(i = n = 0; i < count; i++) {
		struct InnerEntry *e = &cl->innerInfo->entries[i];
		int index;
		jclass inner;

		if(!ClassAt(cl, e->outer, (char *)cl->className)) continue;
		index = ((struct ConstPoolClassContent *)cl->constPool[e->inner].content)->nameIndex;
		inner = JaFindClass(env, cl->loader, (char *)cl->constPool[index].content);
		if(!inner) {
			if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/NoClassDefFoundError", (char *)cl->constPool[index].content);
			return;
		}
		((jobject *)ELEMENTS(result))[n++] = inner;
	}
	RESULT(result);
}

/* ObjectStreamClass.hasStaticInitializer(Class) */
static NATIVE(HasStaticInitializer) {
	struct ClassInfo *cl = CLASS(ARG(0));
	int i;

	for(i = 0; i < cl->methodCount; i++) if(!strcmp(cl->methods[i].name, "<clinit>")) break;
	RESULT(i < cl->methodCount);
}

#define CLASSM(name, type, function) { "java/lang/Class", name, type, function, SPECIAL }
#define LOADER(name, type, function) { "java/lang/ClassLoader", name, type, function, SPECIAL }
#define MODULE(name, type, function) { "java/lang/Module", name, type, function, SPECIAL }

static struct JNINativeMethod methods[] = {
	CLASSM("registerNatives", "()V", J17_Nothing),
	CLASSM("forName0", "(Ljava/lang/String;ZLjava/lang/ClassLoader;Ljava/lang/Class;)Ljava/lang/Class;", ForName),
	CLASSM("isInstance", "(Ljava/lang/Object;)Z", JAmiga_java_lang_VMClass_isInstance),
	CLASSM("isAssignableFrom", "(Ljava/lang/Class;)Z", JAmiga_java_lang_VMClass_isAssignableFrom),
	CLASSM("isInterface", "()Z", JAmiga_java_lang_VMClass_isInterface),
	CLASSM("isArray", "()Z", JAmiga_java_lang_VMClass_isArray),
	CLASSM("isPrimitive", "()Z", JAmiga_java_lang_VMClass_isPrimitive),
	CLASSM("initClassName", "()Ljava/lang/String;", InitClassName),
	CLASSM("getSuperclass", "()Ljava/lang/Class;", JAmiga_java_lang_VMClass_getSuperclass),
	CLASSM("getInterfaces0", "()[Ljava/lang/Class;", JAmiga_java_lang_VMClass_getInterfaces),
	CLASSM("getModifiers", "()I", JAmiga_java_lang_VMClass_getModifiers),
	CLASSM("getSigners", "()[Ljava/lang/Object;", J17_Zero),
	CLASSM("setSigners", "([Ljava/lang/Object;)V", J17_Nothing),
	CLASSM("getDeclaredClasses0", "()[Ljava/lang/Class;", GetDeclaredClasses),
	CLASSM("getDeclaringClass0", "()Ljava/lang/Class;", JAmiga_java_lang_VMClass_getDeclaringClass),
	CLASSM("getSimpleBinaryName0", "()Ljava/lang/String;", GetSimpleBinaryName),
	CLASSM("getProtectionDomain0", "()Ljava/security/ProtectionDomain;", GetProtectionDomain),
	CLASSM("getPrimitiveClass", "(Ljava/lang/String;)Ljava/lang/Class;", JAmiga_java_lang_VMClassLoader_getPrimitiveClass),
	CLASSM("getDeclaredFields0", "(Z)[Ljava/lang/reflect/Field;", GetDeclaredFields),
	CLASSM("getDeclaredMethods0", "(Z)[Ljava/lang/reflect/Method;", GetDeclaredMethods),
	CLASSM("getDeclaredConstructors0", "(Z)[Ljava/lang/reflect/Constructor;", GetDeclaredConstructors),
	CLASSM("getNestHost0", "()Ljava/lang/Class;", GetNestHost),
	LOADER("registerNatives", "()V", J17_Nothing),
	LOADER("defineClass1", "(Ljava/lang/ClassLoader;Ljava/lang/String;[BIILjava/security/ProtectionDomain;Ljava/lang/String;)Ljava/lang/Class;", DefineClass1),
	LOADER("defineClass2", "(Ljava/lang/ClassLoader;Ljava/lang/String;Ljava/nio/ByteBuffer;IILjava/security/ProtectionDomain;Ljava/lang/String;)Ljava/lang/Class;", DefineClass2),
	LOADER("findBootstrapClass", "(Ljava/lang/String;)Ljava/lang/Class;", FindBootstrapClass),
	LOADER("findLoadedClass0", "(Ljava/lang/String;)Ljava/lang/Class;", FindLoadedClass),
	// (only the Java side checks what a module exports)
	MODULE("defineModule0", "(Ljava/lang/Module;ZLjava/lang/String;Ljava/lang/String;[Ljava/lang/Object;)V", DefineModule),
	MODULE("addReads0", "(Ljava/lang/Module;Ljava/lang/Module;)V", J17_Nothing),
	MODULE("addExports0", "(Ljava/lang/Module;Ljava/lang/String;Ljava/lang/Module;)V", J17_Nothing),
	MODULE("addExportsToAll0", "(Ljava/lang/Module;Ljava/lang/String;)V", J17_Nothing),
	MODULE("addExportsToAllUnnamed0", "(Ljava/lang/Module;Ljava/lang/String;)V", J17_Nothing),
	{ "jdk/internal/loader/BootLoader", "setBootLoaderUnnamedModule0", "(Ljava/lang/Module;)V", SetBootUnnamedModule, SPECIAL },
	{ "jdk/internal/loader/BootLoader", "getSystemPackageLocation", "(Ljava/lang/String;)Ljava/lang/String;", J17_Zero, SPECIAL },
	{ "jdk/internal/reflect/Reflection", "getCallerClass", "()Ljava/lang/Class;", GetCallerClass, SPECIAL },
	{ "jdk/internal/reflect/Reflection", "getClassAccessFlags", "(Ljava/lang/Class;)I", GetClassAccessFlags, SPECIAL },
	{ "jdk/internal/reflect/Reflection", "areNestMates", "(Ljava/lang/Class;Ljava/lang/Class;)Z", AreNestMates, SPECIAL },
	{ "jdk/internal/reflect/NativeMethodAccessorImpl", "invoke0", "(Ljava/lang/reflect/Method;Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/Object;", JAmiga_java_lang_reflect_Method_invokeNative, SPECIAL },
	{ "jdk/internal/reflect/NativeConstructorAccessorImpl", "newInstance0", "(Ljava/lang/reflect/Constructor;[Ljava/lang/Object;)Ljava/lang/Object;", NewInstance, SPECIAL },
	{ "java/lang/reflect/Array", "getLength", "(Ljava/lang/Object;)I", ArrayGetLength, SPECIAL },
	{ "java/lang/reflect/Array", "newArray", "(Ljava/lang/Class;I)Ljava/lang/Object;", ArrayNew, SPECIAL },
	{ "java/lang/reflect/Array", "multiNewArray", "(Ljava/lang/Class;[I)Ljava/lang/Object;", ArrayNewMultiple, SPECIAL },
	{ "java/io/ObjectStreamClass", "initNative", "()V", J17_Nothing, SPECIAL },
	{ "java/io/ObjectStreamClass", "hasStaticInitializer", "(Ljava/lang/Class;)Z", HasStaticInitializer, SPECIAL },
};

struct JNINativeLibrary java17Class = { "java17Class", 1, COUNT(methods), methods };

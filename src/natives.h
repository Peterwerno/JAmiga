/*
 * File:    src/natives.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

/*
 * This file defines the structures that a native library needs.
 */

#ifndef JAMIGA_NATIVES_H
#define JAMIGA_NATIVES_H

#define JAMIGA_NORUNTIMEFUNCS
#include "runtime.h"
#undef JAMIGA_NORUNTIMEFUNCS

#define NATIVE_METHOD_JAMIGASPECIAL 0x4000



struct JNINativeMethod {
	char *className;
	char *methodName;
	char *methodDescriptor;
	void *fnPtr;
	int flags;
};

struct JNINativeLibrary {
	char *name;
	int version;
	int numberOfMethods;
	struct JNINativeMethod *methods;
};


#endif /* JAMIGA_NATIVES_H */




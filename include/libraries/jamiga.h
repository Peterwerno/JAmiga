/*
 * File:    include/libraries/jamiga.h
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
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
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */

#ifndef LIBRARIES_JAMIGA_H
#define LIBRARIES_JAMIGA_H

#ifndef EXEC_LIBRARIES_H
#include <exec/libraries.h>
#endif

/* This is the official part of JAmigaBase. It has private fields as well. */

struct JAmigaBase {
  struct Library         jamiga_LibNode;
  UWORD                  jamiga_Unused;       /* better alignment */
};

#endif /* LIBRARIES_JAMIGA_H */

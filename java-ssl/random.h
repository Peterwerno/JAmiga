/*
 * File:    java-ssl/random.h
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

#ifndef JAMIGA_RANDOM_H
#define JAMIGA_RANDOM_H

#include <stddef.h>

/* Random bytes for a connection, see random.c */
void RandomSeed(unsigned char seed[32]);
/* Something with a time nobody can foresee has happened (data came) */
void RandomEvent(void);

/* When the library is opened for the first time, and before it is closed */
void RandomInit(void);
void RandomExit(void);

#endif /* JAMIGA_RANDOM_H */

/*
 * File:    java17/image.h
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
 * Reading classes from lib/modules (see image.c). ZipOpenIndex() and so on in
 * src/zipfile.c call these.
 */

#ifndef JAMIGA_IMAGE_H
#define JAMIGA_IMAGE_H

struct ModuleImage;

/* NULL if the file is not such a one */
struct ModuleImage *ImageOpen(const char *fileName);
void ImageFree(struct ModuleImage *image);

/* For names like "java/lang/Object.class"; results as in src/zipfile.h */
int ImageEntrySize(struct ModuleImage *image, const char *fileName);
int ImageReadEntry(struct ModuleImage *image, const char *fileName, unsigned char *buf, int length);

#endif

/*
 * File:    src/amigapath.h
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
 * Java paths for AmigaDOS
 */

#ifndef JAMIGA_AMIGAPATH_H
#define JAMIGA_AMIGAPATH_H

/**
 * This method converts the "." and ".." of Java paths in place: AmigaOS
 * knows neither, there "" is the current directory and "/" the parent.
 * "." -> "", "./x" -> "x", "a/../b" -> "b", "../x" -> "/x"
 *
 * @param path (char *) the path, never gets longer
 * @return path
 */
static char *AmigaPath(char *path) {
	char *in = path, *out, *start, *p;
	int len;

	// The volume, and slashes in front (parent directories)
	for(p = path; *p; p++) if(*p == ':') in = p + 1;
	while(*in == '/') in++;
	start = out = in;	// nothing to remove before this

	while(*in) {
		for(len = 0; in[len] && in[len] != '/'; len++);
		if(len == 1 && in[0] == '.') ;
		else if(len == 2 && in[0] == '.' && in[1] == '.') {
			if(out > start) {
				// without the last name
				while(out > start && *--out != '/');
			}
			else if(start == path || start[-1] != ':') {
				*out++ = '/';
				start = out;
			}
		}
		else if(len) {
			if(out > start) *out++ = '/';
			for(p = in; p < in + len; p++) *out++ = *p;
		}
		in += len;
		while(*in == '/') in++;
	}
	*out = 0;
	return path;
}

#endif /* JAMIGA_AMIGAPATH_H */

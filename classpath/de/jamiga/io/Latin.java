/*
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
 */

package de.jamiga.io;

/**
 * For letters that the fonts of the Amiga (ISO 8859-1) do not have: the one
 * that looks most like them, "l" for the Polish l with a stroke. The euro has
 * the place of the currency sign, as in the fonts for ISO 8859-15.
 * jamiga/jamint/jamint.c has the same table for drawing.
 */
public final class Latin
{
  /** From 0x100 to 0x17f */
  private static final String LETTERS =
    "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlL"
    + "lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";

  private static final String OTHERS =
    "\u0218\u0219\u021a\u021b\u2010\u2011\u2012\u2013\u2014\u2015\u2018\u2019\u201a\u201c\u201d\u201e\u2022\u2026\u202f\u2039\u203a\u20ac\u2212\u2248\u2260";

  private static final String LIKE = "SsTt------'',\"\"\"\u00b7. <>\u00a4-~#";

  private Latin()
  {
  }

  /** @return a character below 256, '?' if none is like this one */
  public static char map(char c)
  {
    if (c < 0x100)
      return c;
    if (c < 0x180)
      return LETTERS.charAt(c - 0x100);
    int i = OTHERS.indexOf(c);
    return i < 0 ? '?' : LIKE.charAt(i);
  }
}

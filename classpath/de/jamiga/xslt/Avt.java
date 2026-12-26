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

package de.jamiga.xslt;

import de.jamiga.xpath.Context;
import de.jamiga.xpath.Expr;

/** The value of an attribute, with expressions in braces */
final class Avt extends Expr
{
  /** String or Expr */
  private final Object[] parts;

  Avt(Object[] parts)
  {
    this.parts = parts;
  }

  /** The text if there are no expressions, or null */
  String constant()
  {
    return parts.length == 0 ? "" : parts.length == 1 && parts[0] instanceof String ? (String) parts[0] : null;
  }

  public int type()
  {
    return STRING;
  }

  public Object eval(Context c)
  {
    return string(c);
  }

  public String string(Context c)
  {
    if (parts.length == 0)
      return "";
    if (parts.length == 1)
      return parts[0] instanceof String ? (String) parts[0] : ((Expr) parts[0]).string(c);
    StringBuffer b = new StringBuffer();
    for (int i = 0; i < parts.length; i++)
      b.append(parts[i] instanceof String ? (String) parts[i] : ((Expr) parts[i]).string(c));
    return b.toString();
  }
}

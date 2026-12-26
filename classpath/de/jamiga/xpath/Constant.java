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

package de.jamiga.xpath;

final class Constant extends Expr
{
  private final Object value;
  private final int type;
  final double number;

  Constant(String value)
  {
    this.value = value;
    type = STRING;
    number = Double.NaN;
  }

  Constant(double value)
  {
    this.value = new Double(value);
    type = NUMBER;
    number = value;
  }

  public int type()
  {
    return type;
  }

  public Object eval(Context c)
  {
    return value;
  }
}

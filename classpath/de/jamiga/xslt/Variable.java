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

/** The use of a variable */
final class Variable extends Expr
{
  private final int slot;
  private final Global global;

  Variable(int slot)
  {
    this.slot = slot;
    global = null;
  }

  Variable(Global global)
  {
    slot = 0;
    this.global = global;
  }

  public Object eval(Context c)
  {
    return global != null ? ((Run) c).global(global) : c.variables[slot];
  }
}

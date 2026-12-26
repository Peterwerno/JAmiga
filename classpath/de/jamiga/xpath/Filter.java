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

/** Predicates behind something else than a step, as in (//a)[1] */
final class Filter extends Expr
{
  private final Expr base;
  private final Step step;

  Filter(Expr base, Step step)
  {
    this.base = base;
    this.step = step;
  }

  public int type()
  {
    return NODES;
  }

  public Object eval(Context c)
  {
    return nodes(c);
  }

  public NodeSet nodes(Context c)
  {
    NodeSet set = new NodeSet();
    set.addAll(base.nodes(c));
    step.filter(set, 0, c);
    return set;
  }
}

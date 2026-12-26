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

/** The operators with two sides, and the minus sign */
final class Operator extends Expr
{
  static final int OR = 0;
  static final int AND = 1;
  static final int EQ = 2;
  static final int NE = 3;
  static final int LT = 4;
  static final int LE = 5;
  static final int GT = 6;
  static final int GE = 7;
  static final int PLUS = 8;
  static final int MINUS = 9;
  static final int TIMES = 10;
  static final int DIV = 11;
  static final int MOD = 12;
  static final int NEGATIVE = 13;
  static final int UNION = 14;

  final int op;
  final Expr a;
  final Expr b;

  Operator(int op, Expr a, Expr b)
  {
    this.op = op;
    this.a = a;
    this.b = b;
  }

  public int type()
  {
    return op <= GE ? BOOLEAN : op == UNION ? NODES : NUMBER;
  }

  public Object eval(Context c)
  {
    if (op <= GE)
      return valueOf(bool(c));
    if (op != UNION)
      return new Double(number(c));
    NodeSet all = new NodeSet();
    all.addAll(a.nodes(c));
    all.addAll(b.nodes(c));
    all.order();
    return all;
  }

  public double number(Context c)
  {
    if (op <= GE || op == UNION)
      return toNumber(eval(c));
    double x = a.number(c);
    if (op == NEGATIVE)
      return -x;
    double y = b.number(c);
    switch (op)
      {
      case PLUS:
        return x + y;
      case MINUS:
        return x - y;
      case TIMES:
        return x * y;
      case DIV:
        return x / y;
      default:
        return x % y;
      }
  }

  public boolean bool(Context c)
  {
    switch (op)
      {
      case OR:
        return a.bool(c) || b.bool(c);
      case AND:
        return a.bool(c) && b.bool(c);
      case EQ:
      case NE:
      case LT:
      case LE:
      case GT:
      case GE:
        return compare(c);
      default:
        return toBoolean(eval(c));
      }
  }

  private boolean compare(Context c)
  {
    Object x = a.eval(c), y = b.eval(c);
    boolean nx = x instanceof NodeSet, ny = y instanceof NodeSet;
    if (nx && y instanceof Boolean)
      {
        x = valueOf(toBoolean(x));
        nx = false;
      }
    if (ny && x instanceof Boolean)
      {
        y = valueOf(toBoolean(y));
        ny = false;
      }
    // A set of nodes: if it is true for one of them
    if (nx)
      {
        NodeSet set = (NodeSet) x;
        for (int i = 0; i < set.size(); i++)
          {
            String s = set.string(i);
            if (!ny)
              {
                if (compare(s, y))
                  return true;
                continue;
              }
            NodeSet other = (NodeSet) y;
            for (int j = 0; j < other.size(); j++)
              if (compare(s, other.string(j)))
                return true;
          }
        return false;
      }
    if (ny)
      {
        NodeSet set = (NodeSet) y;
        for (int i = 0; i < set.size(); i++)
          if (compare(x, set.string(i)))
            return true;
        return false;
      }
    return compare(x, y);
  }

  private boolean compare(Object x, Object y)
  {
    if (op <= NE)
      {
        boolean equal;
        if (x instanceof Boolean || y instanceof Boolean)
          equal = toBoolean(x) == toBoolean(y);
        else if (x instanceof Double || y instanceof Double)
          {
            double p = toNumber(x), q = toNumber(y);
            return op == EQ ? p == q : p != q;
          }
        else
          equal = toString(x).equals(toString(y));
        return equal == (op == EQ);
      }
    double p = toNumber(x), q = toNumber(y);
    switch (op)
      {
      case LT:
        return p < q;
      case LE:
        return p <= q;
      case GT:
        return p > q;
      default:
        return p >= q;
      }
  }
}

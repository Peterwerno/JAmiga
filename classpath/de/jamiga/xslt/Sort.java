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

import de.jamiga.xpath.Expr;
import de.jamiga.xpath.NodeSet;

/** An xsl:sort */
final class Sort
{
  Expr select;
  Expr type;
  Expr order;
  Expr caseOrder;

  // While sorting
  private static final class Keys
  {
    String[] texts;
    double[] numbers;
    boolean descending;
    boolean upperFirst;
  }

  /** Letters without their accents, from 0xc0 to 0x17f */
  private static final String BASE =
    "aaaaaaaceeeeiiiidnooooo\u00d7ouuuuytsaaaaaaaceeeeiiiidnooooo\u00f7ouuuuyty"
    + "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrsssssssstttttt"
    + "uuuuuuuuuuuuwwyyyzzzzzzs";

  static NodeSet sort(Sort[] sorts, NodeSet set, Run r)
  {
    int size = set.size();
    if (size < 2)
      return set;
    Keys[] keys = new Keys[sorts.length];
    for (int s = 0; s < sorts.length; s++)
      {
        Keys k = keys[s] = new Keys();
        k.descending = sorts[s].order != null && sorts[s].order.string(r).equals("descending");
        k.upperFirst = sorts[s].caseOrder != null && sorts[s].caseOrder.string(r).equals("upper-first");
        if (sorts[s].type != null && sorts[s].type.string(r).equals("number"))
          k.numbers = new double[size];
        else
          k.texts = new String[size];
      }
    org.w3c.dom.Node node = r.node, current = r.current;
    int position = r.position, count = r.size;
    r.size = size;
    for (int i = 0; i < size; i++)
      {
        r.node = set.item(i);
        r.current = r.node;
        r.position = i + 1;
        for (int s = 0; s < sorts.length; s++)
          if (keys[s].numbers != null)
            keys[s].numbers[i] = sorts[s].select.number(r);
          else
            keys[s].texts[i] = sorts[s].select.string(r);
      }
    r.node = node;
    r.current = current;
    r.position = position;
    r.size = count;
    int[] order = new int[size];
    for (int i = 0; i < size; i++)
      order[i] = i;
    sort(order, new int[size], 0, size, keys);
    NodeSet result = new NodeSet();
    for (int i = 0; i < size; i++)
      result.add(set.item(order[i]));
    return result;
  }

  private static void sort(int[] a, int[] help, int from, int to, Keys[] keys)
  {
    if (to - from < 2)
      return;
    int middle = (from + to) >> 1;
    sort(a, help, from, middle, keys);
    sort(a, help, middle, to, keys);
    if (compare(a[middle - 1], a[middle], keys) <= 0)
      return;
    System.arraycopy(a, from, help, from, middle - from);
    int i = from, j = middle, k = from;
    while (i < middle)
      if (j < to && compare(a[j], help[i], keys) < 0)
        a[k++] = a[j++];
      else
        a[k++] = help[i++];
  }

  private static int compare(int a, int b, Keys[] keys)
  {
    for (int i = 0; i < keys.length; i++)
      {
        Keys k = keys[i];
        int d = k.numbers != null ? compare(k.numbers[a], k.numbers[b])
          : compare(k.texts[a], k.texts[b], k.upperFirst);
        if (d != 0)
          return k.descending ? -d : d;
      }
    return 0;
  }

  /** What is not a number comes first */
  private static int compare(double a, double b)
  {
    return a < b ? -1 : a > b ? 1 : a == b ? 0 : a != a ? (b != b ? 0 : -1) : 1;
  }

  private static char base(char c)
  {
    if (c < 0x80)
      return c >= 'A' && c <= 'Z' ? (char) (c + 32) : c;
    return c >= 0xc0 && c - 0xc0 < BASE.length() ? BASE.charAt(c - 0xc0) : Character.toLowerCase(c);
  }

  /** Marks before digits, digits before letters */
  private static int group(char c)
  {
    return c >= '0' && c <= '9' ? 1 : c < 0x80 ? (c >= 'a' && c <= 'z' ? 2 : 0) : Character.isLetter(c) ? 2 : 0;
  }

  /** As in a dictionary: accents and case count only if all else is equal */
  static int compare(String a, String b, boolean upperFirst)
  {
    int n = Math.min(a.length(), b.length()), accent = 0, letter = 0;
    for (int i = 0; i < n; i++)
      {
        char x = a.charAt(i), y = b.charAt(i);
        if (x == y)
          continue;
        char p = base(x), q = base(y);
        if (p != q)
          {
            int d = group(p) - group(q);
            return d != 0 ? d : p - q;
          }
        if (accent == 0)
          accent = Character.toLowerCase(x) - Character.toLowerCase(y);
        if (letter == 0)
          letter = Character.isUpperCase(x) == Character.isUpperCase(y) ? 0
            : Character.isUpperCase(x) == upperFirst ? -1 : 1;
      }
    return a.length() != b.length() ? a.length() - b.length() : accent != 0 ? accent : letter;
  }
}

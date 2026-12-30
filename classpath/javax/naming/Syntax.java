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

package javax.naming;

import java.util.Properties;
import java.util.Vector;

/**
 * The rules of a kind of names: how a string is taken apart into its
 * components, and put together again
 */
final class Syntax
{
  static final int FLAT = 0;
  static final int LEFT_TO_RIGHT = 1;
  static final int RIGHT_TO_LEFT = 2;

  /** Those of composite names */
  static final Syntax COMPOSITE = new Syntax();

  final int direction;
  private final String separator;
  private final String separator2;
  private final String escape;
  private final String[] open = new String[2];
  private final String[] shut = new String[2];
  private final String typeValue;
  final boolean ignoreCase;
  final boolean trimBlanks;

  private Syntax()
  {
    direction = LEFT_TO_RIGHT;
    separator = "/";
    separator2 = null;
    escape = "\\";
    open[0] = shut[0] = "\"";
    open[1] = shut[1] = "'";
    typeValue = null;
    ignoreCase = trimBlanks = false;
  }

  Syntax(Properties p)
  {
    String s = p.getProperty("jndi.syntax.direction", "flat");
    if (s.equals("left_to_right"))
      direction = LEFT_TO_RIGHT;
    else if (s.equals("right_to_left"))
      direction = RIGHT_TO_LEFT;
    else if (s.equals("flat"))
      direction = FLAT;
    else
      throw new IllegalArgumentException(s + "is not a valid value for the jndi.syntax.direction property");
    if (direction == FLAT)
      separator = separator2 = null;
    else
      {
        separator = p.getProperty("jndi.syntax.separator");
        separator2 = p.getProperty("jndi.syntax.separator2");
        if (separator == null)
          throw new IllegalArgumentException("jndi.syntax.separator property required for non-flat syntax");
      }
    ignoreCase = "true".equalsIgnoreCase(p.getProperty("jndi.syntax.ignorecase"));
    trimBlanks = "true".equalsIgnoreCase(p.getProperty("jndi.syntax.trimblanks"));
    escape = p.getProperty("jndi.syntax.escape");
    quotes(0, p.getProperty("jndi.syntax.beginquote"), p.getProperty("jndi.syntax.endquote"));
    quotes(1, p.getProperty("jndi.syntax.beginquote2"), p.getProperty("jndi.syntax.endquote2"));
    typeValue = p.getProperty("jndi.syntax.separator.typeval");
  }

  /** One of the two is enough */
  private void quotes(int i, String begin, String end)
  {
    open[i] = begin == null ? end : begin;
    shut[i] = end == null ? begin : end;
  }

  private static boolean at(String s, int i, String what)
  {
    return what != null && s.startsWith(what, i);
  }

  /** The length of the separator at this place, or 0 */
  private int separatorAt(String s, int i)
  {
    if (at(s, i, separator))
      return separator.length();
    return at(s, i, separator2) ? separator2.length() : 0;
  }

  /** Which quote begins at this place, or -1 */
  private int quoteAt(String s, int i)
  {
    return at(s, i, open[0]) ? 0 : at(s, i, open[1]) ? 1 : -1;
  }

  private boolean special(String s, int i)
  {
    return at(s, i, escape) || quoteAt(s, i) >= 0 || separatorAt(s, i) > 0;
  }

  /** The components of a name */
  Vector parse(String s) throws InvalidNameException
  {
    Vector parts = new Vector();
    int length = s.length(), i = 0;
    boolean empty = true;
    while (i < length)
      {
        StringBuffer part = new StringBuffer();
        i = part(s, i, part);
        if (part.length() > 0)
          empty = false;
        put(parts, part.toString());
        if (i < length)
          {
            i += separatorAt(s, i);
            // "a/" has an empty component at the end, "/" is one empty one
            if (i == length && ! empty)
              put(parts, "");
          }
      }
    return parts;
  }

  private void put(Vector parts, String part) throws InvalidNameException
  {
    if (direction == RIGHT_TO_LEFT)
      parts.add(0, part);
    else
      parts.add(part);
  }

  /** Reads a component and gives the place behind it */
  private int part(String s, int i, StringBuffer part) throws InvalidNameException
  {
    int length = s.length();
    boolean first = true;
    while (i < length)
      {
        int q = first ? quoteAt(s, i) : -1;
        if (q >= 0)
          {
            i = quoted(s, i + open[q].length(), q, part);
            if (i < length && separatorAt(s, i) == 0)
              throw new InvalidNameException(s + ": close quote appears before end of component");
            return i;
          }
        if (separatorAt(s, i) > 0)
          return i;
        if (at(s, i, escape))
          {
            int next = i + escape.length();
            if (next >= length)
              throw new InvalidNameException(s + ": unescaped " + escape + " at end of component");
            if (special(s, next))
              i = next;
          }
        else if (at(s, i, typeValue) && (q = quoteAt(s, i + typeValue.length())) >= 0)
          {
            // type="value": the quotes stay
            int value = i + typeValue.length() + open[q].length();
            part.append(typeValue).append(open[q]);
            i = quoted(s, value, q, part);
            part.append(shut[q]);
            if (i < length && separatorAt(s, i) == 0)
              throw new InvalidNameException(s + ": typeval close quote appears before end of component");
            return i;
          }
        part.append(s.charAt(i++));
        first = false;
      }
    return i;
  }

  private int quoted(String s, int i, int q, StringBuffer part) throws InvalidNameException
  {
    String end = shut[q];
    for (; i < s.length() && ! s.startsWith(end, i); i++)
      {
        if (at(s, i, escape) && s.startsWith(end, i + escape.length()))
          i += escape.length();
        part.append(s.charAt(i));
      }
    if (i >= s.length())
      throw new InvalidNameException(s + ": no close quote");
    return i + end.length();
  }

  /** The other way round */
  String print(Vector parts)
  {
    StringBuffer b = new StringBuffer();
    int n = parts.size();
    boolean empty = true;
    for (int i = 0; i < n; i++)
      {
        String part = (String) parts.get(direction == RIGHT_TO_LEFT ? n - 1 - i : i);
        if (i > 0 && separator != null)
          b.append(separator);
        if (part.length() > 0)
          empty = false;
        print(b, part);
      }
    if (empty && n > 0 && separator != null)
      b.append(separator);
    return b.toString();
  }

  private void print(StringBuffer b, String part)
  {
    int q = -1;
    if (separator != null && part.indexOf(separator) >= 0 || separator2 != null && part.indexOf(separator2) >= 0)
      q = open[0] != null ? 0 : open[1] != null ? 1 : -1;
    int length = part.length(), i = 0;
    if (q >= 0)
      {
        b.append(open[q]);
        while (i < length)
          if (part.startsWith(shut[q], i))
            {
              if (escape != null)
                b.append(escape);
              b.append(shut[q]);
              i += shut[q].length();
            }
          else
            b.append(part.charAt(i++));
        b.append(shut[q]);
        return;
      }
    while (i < length)
      {
        String all = null;
        boolean protect = false;
        if (i == 0 && quoteAt(part, 0) >= 0)
          {
            all = open[quoteAt(part, 0)];
            protect = true;
          }
        else if (at(part, i, escape))
          {
            all = escape;
            int next = i + escape.length();
            protect = next >= length || special(part, next);
          }
        else if (separatorAt(part, i) > 0)
          {
            all = part.substring(i, i + separatorAt(part, i));
            protect = true;
          }
        if (protect && escape != null)
          b.append(escape);
        if (all == null || all.length() == 0)
          b.append(part.charAt(i++));
        else
          {
            b.append(all);
            i += all.length();
          }
      }
  }

  // --- comparing ---

  private String plain(Object part)
  {
    String s = (String) part;
    if (trimBlanks)
      s = s.trim();
    return ignoreCase ? s.toLowerCase(java.util.Locale.ENGLISH) : s;
  }

  /** The components from "start" on are those of b */
  boolean contains(Vector a, int start, Vector b)
  {
    if (start < 0 || start + b.size() > a.size())
      return false;
    for (int i = 0; i < b.size(); i++)
      if (! plain(a.get(start + i)).equals(plain(b.get(i))))
        return false;
    return true;
  }

  int compare(Vector a, Vector b)
  {
    int n = Math.min(a.size(), b.size());
    for (int i = 0; i < n; i++)
      {
        int c = plain(a.get(i)).compareTo(plain(b.get(i)));
        if (c != 0)
          return c;
      }
    return a.size() - b.size();
  }

  int hash(Vector parts)
  {
    int h = 0;
    for (int i = 0; i < parts.size(); i++)
      h += plain(parts.get(i)).hashCode();
    return h;
  }

  // --- changes ---

  static Vector part(Vector parts, int from, int to)
  {
    if (from < 0 || to > parts.size() || from > to)
      throw new ArrayIndexOutOfBoundsException(from < 0 || from > to ? from : to);
    return new Vector(parts.subList(from, to));
  }

  void add(Vector parts, int at, Name name) throws InvalidNameException
  {
    if (at < 0 || at > parts.size())
      throw new ArrayIndexOutOfBoundsException(at);
    Vector more = new Vector();
    for (int i = 0; i < name.size(); i++)
      more.add(name.get(i));
    checkFlat(parts.size() + more.size());
    parts.addAll(at, more);
  }

  void add(Vector parts, int at, String part) throws InvalidNameException
  {
    if (at < 0 || at > parts.size())
      throw new ArrayIndexOutOfBoundsException(at);
    checkFlat(parts.size() + 1);
    parts.add(at, part);
  }

  private void checkFlat(int size) throws InvalidNameException
  {
    if (direction == FLAT && size > 1)
      throw new InvalidNameException("A flat name can only have a single component");
  }
}

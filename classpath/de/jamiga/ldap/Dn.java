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

package de.jamiga.ldap;

import java.util.Arrays;
import java.util.Enumeration;
import java.util.Vector;
import javax.naming.InvalidNameException;
import javax.naming.Name;
import javax.naming.NameParser;
import javax.naming.NamingException;
import javax.naming.directory.Attributes;
import javax.naming.directory.BasicAttribute;

/**
 * The name of an entry (RFC 2253): "cn=Peter,o=JAmiga". The component 0 is
 * the one at the right, as with all names that go from right to left.
 */
final class Dn implements Name
{
  private static final long serialVersionUID = -7324197136243843923L;

  /** For Context.getNameParser() */
  static final NameParser PARSER = new NameParser()
  {
    public Name parse(String name) throws NamingException
    {
      return new Dn(name);
    }
  };

  /** All written in the same way: see clean() */
  private final Vector parts;
  /** The whole name as it was written, until it is changed */
  private String written;

  private Dn(Vector parts)
  {
    this.parts = parts;
  }

  Dn(String s) throws InvalidNameException
  {
    parts = new Vector();
    written = s;
    int start = 0;
    for (int i = 0; i <= s.length(); i++)
      {
        i = next(s, i, ",;");
        String part = trim(s.substring(start, i));
        if (part.length() == 0 && start == 0 && i == s.length())
          return;
        parts.add(0, clean(part, s));
        start = i + 1;
      }
  }

  /** The place of the next of these characters that is not protected, or the end */
  private static int next(String s, int i, String ends) throws InvalidNameException
  {
    boolean quoted = false;
    for (; i < s.length(); i++)
      {
        char c = s.charAt(i);
        if (c == '\\')
          i++;
        else if (c == '"')
          quoted = ! quoted;
        else if (! quoted && ends.indexOf(c) >= 0)
          return i;
      }
    if (quoted || i > s.length())
      throw new InvalidNameException("Invalid name: " + s);
    return i;
  }

  /** The first component as it is written */
  static String first(String dn) throws InvalidNameException
  {
    return dn.substring(0, next(dn, 0, ",;"));
  }

  /** Without spaces around, but "\ " at the end stays */
  private static String trim(String s)
  {
    int from = 0, to = s.length();
    while (from < to && (s.charAt(from) == ' ' || s.charAt(from) == '\n' || s.charAt(from) == '\r'))
      from++;
    while (to > from && (s.charAt(to - 1) == ' ' || s.charAt(to - 1) == '\n' || s.charAt(to - 1) == '\r'))
      {
        int b = to - 1;
        while (b > from && s.charAt(b - 1) == '\\')
          b--;
        if ((to - 1 - b) % 2 != 0)
          break;
        to--;
      }
    return s.substring(from, to);
  }

  /**
   * Checks a component and writes it in the usual way: no spaces around the
   * "=", "\\," for special characters, several values sorted
   */
  private static String clean(String part, String whole) throws InvalidNameException
  {
    String[] v = values(part);
    for (int i = 0; i < v.length; i += 2)
      {
        boolean ok = v[i] != null && v[i].length() > 0;
        for (int j = 0; ok && j < v[i].length(); j++)
          {
            char c = v[i].charAt(j);
            ok = Character.isLetterOrDigit(c) || c == '-' || c == '.' || c == '_' || c == ' ' || c == ';';
          }
        if (! ok)
          throw new InvalidNameException("Invalid name: " + whole);
      }
    String[] pairs = new String[v.length / 2];
    for (int i = 0; i < v.length; i += 2)
      {
        String value = v[i + 1];
        if (value.indexOf('\\') >= 0 || value.indexOf('"') >= 0)
          {
            Object o = unescape(value);
            if (o instanceof String)
              value = escape((String) o);
          }
        pairs[i / 2] = v[i] + "=" + value;
      }
    if (pairs.length == 1)
      return pairs[0];
    Arrays.sort(pairs, String.CASE_INSENSITIVE_ORDER);
    StringBuffer b = new StringBuffer(pairs[0]);
    for (int i = 1; i < pairs.length; i++)
      b.append('+').append(pairs[i]);
    return b.toString();
  }

  private static String escape(String s)
  {
    StringBuffer b = new StringBuffer();
    int last = s.length() - 1;
    for (int i = 0; i <= last; i++)
      {
        char c = s.charAt(i);
        if (",=+<>#;\"\\".indexOf(c) >= 0 || c == ' ' && (i == 0 || i == last))
          b.append('\\');
        b.append(c);
      }
    return b.toString();
  }

  /** type, value, type, value ... of a component; values as they were written */
  private static String[] values(String part) throws InvalidNameException
  {
    Vector v = new Vector(2);
    int start = 0;
    for (int i = 0; i <= part.length(); i++)
      {
        i = next(part, i, "+");
        String one = part.substring(start, i);
        int equals = one.indexOf('=');
        v.add(equals < 0 ? null : one.substring(0, equals).trim());
        v.add(equals < 0 ? one : trim(one.substring(equals + 1)));
        start = i + 1;
      }
    return (String[]) v.toArray(new String[v.size()]);
  }

  // --- values ---

  /** What a value means: a String, or bytes ("#04...") */
  static Object unescape(String s)
  {
    int end = s.length();
    if (end > 0 && s.charAt(0) == '#')
      {
        byte[] b = hex(s.substring(1));
        try
          {
            Ber ber = new Ber(b, 0, b.length);
            return ber.octets(ber.peek());
          }
        catch (java.io.IOException e)
          {
            return b;
          }
      }
    int i = 0;
    if (end > 1 && s.charAt(0) == '"' && s.charAt(end - 1) == '"')
      {
        i++;
        end--;
      }
    if (s.indexOf('\\') < 0)
      return s.substring(i, end);
    StringBuffer b = new StringBuffer();
    while (i < end)
      {
        char c = s.charAt(i++);
        if (c == '\\' && i < end)
          {
            // Bytes of UTF-8 as "\C3\A4"
            int n = 0;
            while (i + 3 * n + 1 < end && (n == 0 || s.charAt(i + 3 * n - 1) == '\\')
                   && Character.digit(s.charAt(i + 3 * n), 16) >= 0
                   && Character.digit(s.charAt(i + 3 * n + 1), 16) >= 0)
              n++;
            if (n > 0)
              {
                byte[] bytes = new byte[n];
                for (int j = 0; j < n; j++)
                  bytes[j] = (byte) Integer.parseInt(s.substring(i + 3 * j, i + 3 * j + 2), 16);
                b.append(Ber.utf8(bytes, 0, n));
                i += 3 * n - 1;
                continue;
              }
            c = s.charAt(i++);
          }
        b.append(c);
      }
    return b.toString();
  }

  private static byte[] hex(String s)
  {
    byte[] b = new byte[s.length() / 2];
    try
      {
        for (int i = 0; i < b.length; i++)
          b[i] = (byte) Integer.parseInt(s.substring(2 * i, 2 * i + 2), 16);
      }
    catch (NumberFormatException e)
      {
        throw new IllegalArgumentException("Not a valid attribute string value: #" + s);
      }
    return b;
  }

  /** Puts the values of the first component into the attributes, unless they are there */
  static void addTo(Attributes attrs, String name) throws NamingException
  {
    Dn dn = new Dn(name);
    if (dn.isEmpty())
      return;
    String[] v = values(dn.get(dn.size() - 1));
    for (int i = 0; i < v.length; i += 2)
      {
        Object value = unescape(v[i + 1]);
        javax.naming.directory.Attribute a = attrs.get(v[i]);
        for (javax.naming.NamingEnumeration e = attrs.getAll(); a == null && e.hasMore();)
          {
            a = (javax.naming.directory.Attribute) e.next();
            if (! a.getID().equalsIgnoreCase(v[i]))
              a = null;
          }
        if (a == null)
          attrs.put(new BasicAttribute(v[i], value));
        else if (a.size() == 0)
          a.add(value);
        else
          {
            boolean there = false;
            for (int j = 0; j < a.size(); j++)
              there |= value.equals(a.get(j))
                || value instanceof String && a.get(j) instanceof String && ((String) value).equalsIgnoreCase((String) a.get(j));
            if (! there)
              a.add(value);
          }
      }
  }

  // --- comparing ---

  /** The same for all ways to write a component */
  private static String normal(String part)
  {
    try
      {
        String[] v = values(part);
        String[] pairs = new String[v.length / 2];
        for (int i = 0; i < v.length; i += 2)
          {
            Object value = unescape(v[i + 1]);
            if (value instanceof byte[])
              value = Ber.utf8((byte[]) value, 0, ((byte[]) value).length);
            pairs[i / 2] = v[i].toLowerCase(java.util.Locale.ENGLISH) + "=" + ((String) value).trim().toLowerCase(java.util.Locale.ENGLISH);
          }
        if (pairs.length == 1)
          return pairs[0];
        Arrays.sort(pairs);
        StringBuffer b = new StringBuffer(pairs[0]);
        for (int i = 1; i < pairs.length; i++)
          b.append('+').append(pairs[i]);
        return b.toString();
      }
    catch (InvalidNameException e)
      {
        return part;
      }
  }

  private static boolean same(String a, String b)
  {
    return a.equals(b) || normal(a).equals(normal(b));
  }

  private boolean contains(int start, Name n)
  {
    if (! (n instanceof Dn) || start < 0 || start + n.size() > size())
      return false;
    // The first component differs most often
    for (int i = n.size(); --i >= 0;)
      if (! same(get(start + i), n.get(i)))
        return false;
    return true;
  }

  public boolean equals(Object obj)
  {
    return obj instanceof Dn && size() == ((Dn) obj).size() && contains(0, (Dn) obj);
  }

  public int hashCode()
  {
    int h = 0;
    for (int i = 0; i < size(); i++)
      h += normal(get(i)).hashCode();
    return h;
  }

  public int compareTo(Object obj)
  {
    Dn d = (Dn) obj;
    int n = Math.min(size(), d.size());
    for (int i = 0; i < n; i++)
      {
        int c = normal(get(i)).compareTo(normal(d.get(i)));
        if (c != 0)
          return c;
      }
    return size() - d.size();
  }

  public String toString()
  {
    if (written != null)
      return written;
    StringBuffer b = new StringBuffer();
    for (int i = size(); --i >= 0;)
      {
        b.append(get(i));
        if (i > 0)
          b.append(',');
      }
    return b.toString();
  }

  // --- Name ---

  public Object clone()
  {
    Dn d = new Dn((Vector) parts.clone());
    d.written = written;
    return d;
  }

  public int size()
  {
    return parts.size();
  }

  public boolean isEmpty()
  {
    return parts.isEmpty();
  }

  public Enumeration getAll()
  {
    return parts.elements();
  }

  public String get(int posn)
  {
    return (String) parts.elementAt(posn);
  }

  public Name getPrefix(int posn)
  {
    return new Dn(new Vector(parts.subList(0, posn)));
  }

  public Name getSuffix(int posn)
  {
    return new Dn(new Vector(parts.subList(posn, size())));
  }

  public boolean startsWith(Name n)
  {
    return contains(0, n);
  }

  public boolean endsWith(Name n)
  {
    return contains(size() - n.size(), n);
  }

  public Name addAll(Name suffix) throws InvalidNameException
  {
    return addAll(size(), suffix);
  }

  public Name addAll(int posn, Name n) throws InvalidNameException
  {
    Vector more = new Vector();
    for (int i = 0; i < n.size(); i++)
      more.add(clean(n.get(i), n.get(i)));
    parts.addAll(posn, more);
    written = null;
    return this;
  }

  public Name add(String comp) throws InvalidNameException
  {
    return add(size(), comp);
  }

  public Name add(int posn, String comp) throws InvalidNameException
  {
    parts.add(posn, clean(comp, comp));
    written = null;
    return this;
  }

  public Object remove(int posn) throws InvalidNameException
  {
    written = null;
    return parts.remove(posn);
  }
}

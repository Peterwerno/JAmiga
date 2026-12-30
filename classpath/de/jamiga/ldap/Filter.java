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

import java.util.ArrayList;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.directory.Attribute;
import javax.naming.directory.Attributes;
import javax.naming.directory.InvalidSearchFilterException;

/**
 * A search filter (RFC 2254): "(&(objectClass=person)(cn=Pet*))". The outer
 * parentheses may be missing.
 */
final class Filter
{
  private static final int AND = 0xa0, OR = 0xa1, NOT = 0xa2, EQUAL = 0xa3, SUBSTRINGS = 0xa4, GREATER = 0xa5,
    LESS = 0xa6, PRESENT = 0x87, APPROX = 0xa8, EXTENSIBLE = 0xa9;

  private int kind;
  /** AND, OR, NOT: the filters in it */
  private ArrayList parts;
  private String attribute;
  private byte[] value;
  /** SUBSTRINGS: the pieces between the stars, those at the ends may be empty */
  private byte[][] pieces;
  /** EXTENSIBLE */
  private String rule;
  private boolean dn;

  private Filter()
  {
  }

  // --- reading ---

  /** Goes through the text */
  private static final class Parser
  {
    final String s;
    int pos;

    Parser(String s)
    {
      this.s = s;
    }

    InvalidSearchFilterException bad(String why)
    {
      return new InvalidSearchFilterException(why + ": " + s);
    }

    void spaces()
    {
      while (pos < s.length() && s.charAt(pos) <= ' ')
        pos++;
    }

    Filter filter() throws InvalidSearchFilterException
    {
      spaces();
      if (pos >= s.length() || s.charAt(pos) != '(')
        throw bad("Missing '('");
      pos++;
      spaces();
      Filter f = new Filter();
      char c = pos < s.length() ? s.charAt(pos) : ')';
      if (c == '&' || c == '|' || c == '!')
        {
          pos++;
          f.kind = c == '&' ? AND : c == '|' ? OR : NOT;
          f.parts = new ArrayList();
          for (spaces(); pos < s.length() && s.charAt(pos) == '('; spaces())
            f.parts.add(filter());
          if (c == '!' && f.parts.size() != 1)
            throw bad("'!' needs one filter");
        }
      else
        {
          // An "(" in a value should be "\28", but many forget it
          int end = pos, depth = 0;
          for (;; end++)
            {
              if (end >= s.length())
                throw bad("Unbalanced parenthesis");
              char e = s.charAt(end);
              if (e == '\\')
                end++;
              else if (e == '(')
                depth++;
              else if (e == ')' && depth-- == 0)
                break;
            }
          item(f, s.substring(pos, end));
          pos = end;
        }
      if (pos >= s.length() || s.charAt(pos) != ')')
        throw bad("Unbalanced parenthesis");
      pos++;
      return f;
    }

    void item(Filter f, String item) throws InvalidSearchFilterException
    {
      int equals = item.indexOf('=');
      if (equals < 0)
        throw bad("Missing 'equals'");
      String name = item.substring(0, equals), text = item.substring(equals + 1);
      char before = equals > 0 ? item.charAt(equals - 1) : ' ';
      f.kind = before == '~' ? APPROX : before == '>' ? GREATER : before == '<' ? LESS
        : before == ':' ? EXTENSIBLE : EQUAL;
      if (f.kind != EQUAL)
        name = name.substring(0, equals - 1);
      name = name.trim();
      if (f.kind == EXTENSIBLE)
        {
          int colon = name.indexOf(':');
          String rest = colon < 0 ? "" : name.substring(colon + 1);
          if (colon >= 0)
            name = name.substring(0, colon);
          if (rest.equalsIgnoreCase("dn") || rest.regionMatches(true, 0, "dn:", 0, 3))
            {
              f.dn = true;
              rest = rest.length() > 3 ? rest.substring(3) : "";
            }
          f.rule = rest.length() > 0 ? rest : null;
          if (name.length() == 0 && f.rule == null)
            throw bad("Missing attribute");
        }
      else if (name.length() == 0)
        throw bad("Missing attribute");
      f.attribute = name;
      if (f.kind == EQUAL && text.indexOf('*') >= 0)
        {
          if (text.equals("*"))
            {
              f.kind = PRESENT;
              return;
            }
          ArrayList list = new ArrayList();
          int start = 0;
          for (int i = 0; i <= text.length(); i++)
            if (i == text.length() || text.charAt(i) == '*')
              {
                list.add(value(text.substring(start, i)));
                start = i + 1;
              }
            else if (text.charAt(i) == '\\')
              i++;
          if (list.size() > 1)
            {
              f.kind = SUBSTRINGS;
              f.pieces = (byte[][]) list.toArray(new byte[list.size()][]);
              return;
            }
        }
      f.value = value(text);
    }

    /** With "\2a" for a star; "\*" was allowed in LDAP 2 */
    byte[] value(String text) throws InvalidSearchFilterException
    {
      byte[] b = Ber.utf8(text);
      if (text.indexOf('\\') < 0)
        return b;
      int n = 0;
      for (int i = 0; i < b.length; i++)
        {
          if (b[i] == '\\')
            {
              int high = i + 1 < b.length ? Character.digit((char) b[i + 1], 16) : -1;
              int low = i + 2 < b.length ? Character.digit((char) b[i + 2], 16) : -1;
              if (high >= 0 && low >= 0)
                {
                  b[n++] = (byte) (high << 4 | low);
                  i += 2;
                  continue;
                }
              if (++i >= b.length || "*()\\".indexOf((char) b[i]) < 0)
                throw bad("Invalid escape sequence");
            }
          b[n++] = b[i];
        }
      byte[] result = new byte[n];
      System.arraycopy(b, 0, result, 0, n);
      return result;
    }
  }

  static Filter parse(String s) throws InvalidSearchFilterException
  {
    String t = s.trim();
    if (t.length() == 0)
      throw new InvalidSearchFilterException("Empty filter");
    Parser p = new Parser(t.charAt(0) == '(' ? t : "(" + t + ")");
    Filter f = p.filter();
    p.spaces();
    if (p.pos < p.s.length())
      throw p.bad("Unbalanced parenthesis");
    return f;
  }

  // --- making the text ---

  /** Puts the arguments into "(cn={0})" */
  static String format(String s, Object[] args) throws NamingException
  {
    if (args == null || args.length == 0)
      return s;
    StringBuffer b = new StringBuffer();
    int last = 0;
    for (int i = s.indexOf('{'); i >= 0; i = s.indexOf('{', i + 1))
      {
        int end = s.indexOf('}', i), n;
        if (end < 0)
          break;
        try
          {
            n = Integer.parseInt(s.substring(i + 1, end));
          }
        catch (NumberFormatException e)
          {
            throw new InvalidSearchFilterException("integer expected inside {}: " + s);
          }
        if (n < 0 || n >= args.length)
          throw new InvalidSearchFilterException("number exceeds argument list: " + n);
        b.append(s.substring(last, i)).append(escape(args[n]));
        last = end + 1;
      }
    return b.append(s.substring(last)).toString();
  }

  static String escape(Object value)
  {
    if (value == null)
      return "*";
    StringBuffer b = new StringBuffer();
    if (value instanceof byte[])
      {
        byte[] bytes = (byte[]) value;
        for (int i = 0; i < bytes.length; i++)
          b.append('\\').append(Character.forDigit(bytes[i] >> 4 & 15, 16)).append(Character.forDigit(bytes[i] & 15, 16));
        return b.toString();
      }
    String s = value.toString();
    for (int i = 0; i < s.length(); i++)
      {
        char c = s.charAt(i);
        if (c == '*' || c == '(' || c == ')' || c == '\\' || c == 0)
          b.append('\\').append(Character.forDigit(c >> 4, 16)).append(Character.forDigit(c & 15, 16));
        else
          b.append(c);
      }
    return b.toString();
  }

  /** Entries that have all of these */
  static String of(Attributes attrs) throws NamingException
  {
    if (attrs == null || attrs.size() == 0)
      return "(objectClass=*)";
    StringBuffer b = new StringBuffer("(&");
    for (NamingEnumeration e = attrs.getAll(); e.hasMore();)
      {
        Attribute a = (Attribute) e.next();
        if (a.size() == 0)
          b.append('(').append(a.getID()).append("=*)");
        for (int i = 0; i < a.size(); i++)
          b.append('(').append(a.getID()).append('=').append(escape(a.get(i))).append(')');
      }
    return b.append(')').toString();
  }

  // --- for the server ---

  void encode(Ber b)
  {
    if (kind == PRESENT)
      {
        b.string(PRESENT, attribute);
        return;
      }
    int start = b.begin(kind);
    switch (kind)
      {
      case AND:
      case OR:
      case NOT:
        for (int i = 0; i < parts.size(); i++)
          ((Filter) parts.get(i)).encode(b);
        break;
      case SUBSTRINGS:
        b.string(attribute);
        int list = b.begin(Ber.SEQUENCE);
        for (int i = 0; i < pieces.length; i++)
          if (pieces[i].length > 0)
            b.octets(i == 0 ? 0x80 : i < pieces.length - 1 ? 0x81 : 0x82, pieces[i]);
        b.finish(list);
        break;
      case EXTENSIBLE:
        if (rule != null)
          b.string(0x81, rule);
        if (attribute.length() > 0)
          b.string(0x82, attribute);
        b.octets(0x83, value);
        if (dn)
          b.bool(0x84, true);
        break;
      default:
        b.string(attribute);
        b.octets(Ber.OCTETS, value);
      }
    b.finish(start);
  }

  // --- without a server (Schema) ---

  boolean matches(Attributes attrs) throws NamingException
  {
    if (parts != null)
      {
        for (int i = 0; i < parts.size(); i++)
          {
            boolean b = ((Filter) parts.get(i)).matches(attrs);
            if (kind == NOT)
              return ! b;
            if (b == (kind == OR))
              return b;
          }
        return kind == AND;
      }
    Attribute a = attrs.get(attribute);
    if (a == null || kind == PRESENT)
      return a != null;
    for (int i = 0; i < a.size(); i++)
      if (matches(String.valueOf(a.get(i)).toLowerCase(java.util.Locale.ENGLISH)))
        return true;
    return false;
  }

  private static String text(byte[] b)
  {
    return Ber.utf8(b, 0, b.length).toLowerCase(java.util.Locale.ENGLISH);
  }

  private boolean matches(String s)
  {
    if (kind != SUBSTRINGS)
      {
        int c = s.compareTo(text(value));
        return kind == GREATER ? c >= 0 : kind == LESS ? c <= 0 : c == 0;
      }
    int pos = 0, last = pieces.length - 1;
    for (int i = 0; i < last; i++)
      {
        String piece = text(pieces[i]);
        int at = s.indexOf(piece, pos);
        if (at < 0 || i == 0 && at > 0)
          return false;
        pos = at + piece.length();
      }
    String piece = text(pieces[last]);
    return s.length() - pos >= piece.length() && s.endsWith(piece);
  }
}

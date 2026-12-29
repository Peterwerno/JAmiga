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

import java.io.ByteArrayOutputStream;
import java.util.ArrayList;
import java.util.StringTokenizer;
import javax.naming.ConfigurationException;
import javax.naming.NamingException;
import javax.naming.directory.SearchControls;

/** ldap://server:389/o=JAmiga?cn,mail?sub?(cn=P*) (RFC 2255) */
final class LdapUrl
{
  final boolean secure;
  final String host;
  final int port;
  final String dn;
  /** These are null or -1 if they are missing */
  final String[] attributes;
  final int scope;
  final String filter;

  LdapUrl(String url) throws NamingException
  {
    secure = url.regionMatches(true, 0, "ldaps:", 0, 6);
    if (! secure && ! url.regionMatches(true, 0, "ldap:", 0, 5))
      throw bad("Not an LDAP URL", url);
    int pos = secure ? 6 : 5;
    int question = url.indexOf('?', pos);
    if (question < 0)
      question = url.length();
    String h = "";
    int p = -1;
    if (url.startsWith("//", pos))
      {
        pos += 2;
        int end = url.indexOf('/', pos);
        if (end < 0 || end > question)
          end = question;
        h = url.substring(pos, end);
        int colon = h.lastIndexOf(':');
        if (h.startsWith("["))
          colon = h.indexOf(':', Math.max(0, h.indexOf(']')));
        if (colon >= 0)
          {
            try
              {
                p = Integer.parseInt(h.substring(colon + 1));
              }
            catch (NumberFormatException e)
              {
              }
            if (p < 0 || p > 65535)
              throw bad("Invalid port", url);
            h = h.substring(0, colon);
          }
        pos = end;
      }
    host = h.length() == 0 ? "localhost" : h;
    port = p < 0 ? secure ? 636 : 389 : p;
    if (pos < question && url.charAt(pos) == '/')
      pos++;
    dn = decode(url.substring(pos, question), url);

    String[] rest = new String[4];
    for (int i = 0; i < 4 && question < url.length(); i++)
      {
        int end = url.indexOf('?', question + 1);
        if (end < 0)
          end = url.length();
        rest[i] = decode(url.substring(question + 1, end), url);
        question = end;
      }
    String[] list = null;
    if (rest[0] != null && rest[0].length() > 0)
      {
        ArrayList a = new ArrayList();
        for (StringTokenizer t = new StringTokenizer(rest[0], ","); t.hasMoreTokens();)
          a.add(t.nextToken().trim());
        list = (String[]) a.toArray(new String[a.size()]);
      }
    attributes = list;
    scope = "sub".equalsIgnoreCase(rest[1]) ? SearchControls.SUBTREE_SCOPE
      : "one".equalsIgnoreCase(rest[1]) ? SearchControls.ONELEVEL_SCOPE
      : "base".equalsIgnoreCase(rest[1]) ? SearchControls.OBJECT_SCOPE : -1;
    filter = rest[2] == null || rest[2].length() == 0 ? null : rest[2];
  }

  private static NamingException bad(String why, String url)
  {
    return new ConfigurationException(why + ": " + url);
  }

  /** Several may stand in Context.PROVIDER_URL, with spaces between them */
  static LdapUrl[] list(String urls) throws NamingException
  {
    ArrayList a = new ArrayList();
    for (StringTokenizer t = new StringTokenizer(urls == null ? "ldap:" : urls); t.hasMoreTokens();)
      a.add(new LdapUrl(t.nextToken()));
    if (a.isEmpty())
      a.add(new LdapUrl("ldap:"));
    return (LdapUrl[]) a.toArray(new LdapUrl[a.size()]);
  }

  private static String decode(String s, String url) throws NamingException
  {
    if (s.indexOf('%') < 0)
      return s;
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    for (int i = 0; i < s.length(); i++)
      {
        char c = s.charAt(i);
        if (c == '%')
          {
            int high = i + 2 < s.length() ? Character.digit(s.charAt(i + 1), 16) : -1;
            int low = i + 2 < s.length() ? Character.digit(s.charAt(i + 2), 16) : -1;
            if (high < 0 || low < 0)
              throw bad("Invalid '%'", url);
            b.write(high << 4 | low);
            i += 2;
          }
        else
          {
            byte[] utf8 = Ber.utf8(String.valueOf(c));
            b.write(utf8, 0, utf8.length);
          }
      }
    return Ber.utf8(b.toByteArray(), 0, b.size());
  }

  static String encode(String dn)
  {
    byte[] b = Ber.utf8(dn);
    StringBuffer s = new StringBuffer();
    for (int i = 0; i < b.length; i++)
      {
        char c = (char) (b[i] & 0xff);
        if (c > ' ' && c < 127 && "\"%<>?\\^`{|}#/".indexOf(c) < 0)
          s.append(c);
        else
          s.append('%').append(Character.forDigit(c >> 4, 16)).append(Character.forDigit(c & 15, 16));
      }
    return s.toString();
  }

  /** The beginning, without a name */
  String server()
  {
    return server(secure, host, port);
  }

  static String server(boolean secure, String host, int port)
  {
    return (secure ? "ldaps://" : "ldap://") + host + ":" + port + "/";
  }
}

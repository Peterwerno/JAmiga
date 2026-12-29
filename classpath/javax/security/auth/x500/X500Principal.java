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

package javax.security.auth.x500;

import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.security.Principal;
import java.util.ArrayList;
import java.util.Collections;

/**
 * The name of an owner or issuer of a certificate. The one of GNU Classpath
 * 0.12 wrote the parts in the wrong order and could not read any string.
 */
public final class X500Principal implements Principal, Serializable
{
  private static final long serialVersionUID = -500463348111345721L;

  public static final String CANONICAL = "CANONICAL";
  public static final String RFC1779 = "RFC1779";
  public static final String RFC2253 = "RFC2253";

  // Names and numbers of the attributes. The first seven are in both RFCs,
  // the next two only in RFC 2253. When writing, the first one fits.
  private static final String[] KEYS = {
    "CN", "2.5.4.3", "C", "2.5.4.6", "L", "2.5.4.7", "ST", "2.5.4.8", "O", "2.5.4.10", "OU", "2.5.4.11",
    "STREET", "2.5.4.9", "DC", "0.9.2342.19200300.100.1.25", "UID", "0.9.2342.19200300.100.1.1",
    "T", "2.5.4.12", "SERIALNUMBER", "2.5.4.5", "SURNAME", "2.5.4.4", "GIVENNAME", "2.5.4.42",
    "INITIALS", "2.5.4.43", "GENERATION", "2.5.4.44", "DNQ", "2.5.4.46", "DNQUALIFIER", "2.5.4.46",
    "EMAILADDRESS", "1.2.840.113549.1.9.1", "EMAIL", "1.2.840.113549.1.9.1", "S", "2.5.4.8",
    "IP", "1.3.6.1.4.1.42.2.11.2.1" };
  private static final String EMAIL = "1.2.840.113549.1.9.1";
  private static final String DOMAIN = "0.9.2342.19200300.100.1.25";

  private static final int DEFAULT = 0;
  private static final int OLD = 1;
  private static final int NEW = 2;
  private static final int COMPARE = 3;

  private transient byte[] encoded;
  /** Part[], in the order of the encoded name */
  private transient ArrayList parts;
  private transient String canonical;

  /** One "CN=Name" */
  private static final class Part
  {
    String oid;
    int tag;
    /** null if it is not a string */
    String text;
    /** the encoded value */
    byte[] value;
  }

  public X500Principal(String name)
  {
    if (name == null)
      throw new NullPointerException("provided null name");
    try
      {
        parse(name);
      }
    catch (IOException e)
      {
        IllegalArgumentException x = new IllegalArgumentException("improperly specified input name: " + name);
        x.initCause(e);
        throw x;
      }
  }

  public X500Principal(byte[] name)
  {
    try
      {
        decode((byte[]) name.clone());
      }
    catch (IOException e)
      {
        IllegalArgumentException x = new IllegalArgumentException("improperly specified input name");
        x.initCause(e);
        throw x;
      }
  }

  /** Reads no more than the name */
  public X500Principal(InputStream in)
  {
    if (in == null)
      throw new NullPointerException("provided null input stream");
    try
      {
        ByteArrayOutputStream all = new ByteArrayOutputStream();
        copy(in, all);
        int length = copy(in, all);
        if (length > 127)
          {
            int n = length - 128;
            if (n == 0 || n > 3)
              throw new IOException("bad length");
            length = 0;
            while (n-- > 0)
              length = length << 8 | copy(in, all);
          }
        while (length-- > 0)
          copy(in, all);
        decode(all.toByteArray());
      }
    catch (IOException e)
      {
        IllegalArgumentException x = new IllegalArgumentException("improperly specified input stream");
        x.initCause(e);
        throw x;
      }
  }

  private static int copy(InputStream in, ByteArrayOutputStream out) throws IOException
  {
    int b = in.read();
    if (b < 0)
      throw new EOFException();
    out.write(b);
    return b;
  }

  public String getName()
  {
    return write(NEW);
  }

  public String getName(String format)
  {
    if (format != null)
      {
        if (format.equalsIgnoreCase(RFC1779))
          return write(OLD);
        if (format.equalsIgnoreCase(RFC2253))
          return write(NEW);
        if (format.equalsIgnoreCase(CANONICAL))
          return canonical();
      }
    throw new IllegalArgumentException("invalid format specified");
  }

  public byte[] getEncoded()
  {
    return (byte[]) encoded.clone();
  }

  public String toString()
  {
    return write(DEFAULT);
  }

  public boolean equals(Object o)
  {
    return o == this || o instanceof X500Principal && canonical().equals(((X500Principal) o).canonical());
  }

  public int hashCode()
  {
    return canonical().hashCode();
  }

  private void writeObject(ObjectOutputStream out) throws IOException
  {
    out.writeObject(encoded);
  }

  private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException
  {
    decode((byte[]) in.readObject());
  }

  // --- the encoded name ---

  /** Where the content of the element at at[0] begins; at[0] becomes the first byte after it */
  private static int content(byte[] b, int[] at, int end, int tag) throws IOException
  {
    int i = at[0];
    if (i + 2 > end || tag >= 0 && (b[i] & 255) != tag)
      throw new IOException("not a name");
    int length = b[i + 1] & 255;
    i += 2;
    if (length > 127)
      {
        int n = length - 128;
        if (n == 0 || n > 3 || n > end - i)
          throw new IOException("bad length");
        length = 0;
        while (n-- > 0)
          length = length << 8 | b[i++] & 255;
      }
    if (length > end - i)
      throw new IOException("bad length");
    at[0] = i + length;
    return i;
  }

  private static byte[] part(byte[] b, int from, int to)
  {
    byte[] r = new byte[to - from];
    System.arraycopy(b, from, r, 0, r.length);
    return r;
  }

  private void decode(byte[] b) throws IOException
  {
    ArrayList all = new ArrayList();
    int[] at = { 0 };
    int i = content(b, at, b.length, 0x30);
    int end = at[0];
    for (at[0] = i; at[0] < end;)
      {
        i = content(b, at, end, 0x31);
        int end1 = at[0];
        ArrayList one = new ArrayList();
        for (at[0] = i; at[0] < end1;)
          {
            i = content(b, at, end1, 0x30);
            int end2 = at[0];
            Part p = new Part();
            at[0] = i;
            i = content(b, at, end2, 6);
            p.oid = oid(b, i, at[0]);
            int start = at[0];
            i = content(b, at, end2, -1);
            p.tag = b[start] & 255;
            p.value = part(b, start, at[0]);
            p.text = text(p.tag, b, i, at[0]);
            one.add(p);
            at[0] = end2;
          }
        all.add(one.toArray(new Part[one.size()]));
      }
    parts = all;
    encoded = end == b.length ? b : part(b, 0, end);
  }

  private static String text(int tag, byte[] b, int from, int to) throws IOException
  {
    if (tag == 12)
      return new String(b, from, to - from, "UTF-8");
    if (tag == 19 || tag == 22 || tag == 20 || tag == 27)
      return new String(b, from, to - from, "ISO-8859-1");
    if (tag != 30)
      return null;
    StringBuffer s = new StringBuffer();
    for (int i = from; i + 1 < to; i += 2)
      s.append((char) (b[i] << 8 | b[i + 1] & 255));
    return s.toString();
  }

  private static String oid(byte[] b, int from, int to)
  {
    StringBuffer s = new StringBuffer();
    long n = 0;
    for (int i = from; i < to; i++)
      {
        n = n << 7 | b[i] & 127;
        if (b[i] < 0)
          continue;
        if (s.length() == 0)
          {
            int first = (int) Math.min(n / 40, 2);
            s.append(first);
            n -= 40 * first;
          }
        s.append('.').append(n);
        n = 0;
      }
    return s.toString();
  }

  private static byte[] oid(String s) throws IOException
  {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    java.util.StringTokenizer t = new java.util.StringTokenizer(s, ".");
    if (t.countTokens() < 2)
      throw new IOException("bad number " + s);
    try
      {
        long n = 40 * Long.parseLong(t.nextToken());
        n += Long.parseLong(t.nextToken());
        while (true)
          {
            int shift = 0;
            while (n >> shift > 127)
              shift += 7;
            for (; shift >= 0; shift -= 7)
              out.write((int) (n >> shift) & 127 | (shift > 0 ? 128 : 0));
            if (! t.hasMoreTokens())
              return element(6, out.toByteArray());
            n = Long.parseLong(t.nextToken());
          }
      }
    catch (NumberFormatException e)
      {
        throw new IOException("bad number " + s);
      }
  }

  private static byte[] element(int tag, byte[] b)
  {
    ByteArrayOutputStream out = new ByteArrayOutputStream(b.length + 5);
    out.write(tag);
    int n = b.length;
    if (n > 127)
      {
        int bytes = n < 256 ? 1 : n < 65536 ? 2 : 3;
        out.write(128 + bytes);
        while (--bytes > 0)
          out.write(n >> 8 * bytes);
      }
    out.write(n);
    out.write(b, 0, b.length);
    return out.toByteArray();
  }

  // --- names as strings ---

  private static String key(String oid, int format)
  {
    int n = format == DEFAULT ? KEYS.length : format == OLD ? 14 : 18;
    for (int i = 1; i < n; i += 2)
      if (KEYS[i].equals(oid))
        return KEYS[i - 1];
    return null;
  }

  private static void hex(StringBuffer s, byte[] b)
  {
    s.append('#');
    for (int i = 0; i < b.length; i++)
      s.append(Character.forDigit(b[i] >> 4 & 15, 16)).append(Character.forDigit(b[i] & 15, 16));
  }

  private static boolean blank(char c)
  {
    return c == ' ' || c == '\n';
  }

  private static String write(Part p, int format)
  {
    StringBuffer s = new StringBuffer();
    String key = key(p.oid, format);
    if (key == null)
      s.append(format == NEW || format == COMPARE ? "" : "OID.").append(p.oid);
    else
      s.append(format == COMPARE ? key.toLowerCase(java.util.Locale.ENGLISH) : key);
    s.append('=');
    String t = p.text;
    if (t == null || (format == NEW || format == COMPARE) && key == null
        || format == COMPARE && p.tag != 12 && p.tag != 19)
      {
        hex(s, p.value);
        return s.toString();
      }
    int n = t.length();
    if (format == DEFAULT || format == OLD)
      {
        // in quotation marks if necessary
        boolean quote = n == 0 || blank(t.charAt(0)) || blank(t.charAt(n - 1));
        StringBuffer v = new StringBuffer();
        boolean space = false;
        // (somebody may have written the quotation marks into the name)
        boolean quoted = n > 1 && t.charAt(0) == '"' && t.charAt(n - 1) == '"';
        for (int i = 0; i < n; i++)
          {
            char c = t.charAt(i);
            if (",+=\n<>#;\\\"".indexOf(c) >= 0 || c == ' ' && space)
              quote = true;
            space = c == ' ';
            if ((c == '"' || c == '\\') && ! (quoted && c == '"' && (i == 0 || i == n - 1)))
              v.append('\\');
            v.append(c);
          }
        if (n == 0)
          return s.toString();
        if (quote && ! quoted)
          s.append('"').append(v.toString()).append('"');
        else
          s.append(v.toString());
        return s.toString();
      }
    int from = 0;
    int to = n;
    while (from < to && blank(t.charAt(from)))
      from++;
    while (to > from && blank(t.charAt(to - 1)))
      to--;
    if (format == NEW)
      {
        for (int i = 0; i < n; i++)
          {
            char c = t.charAt(i);
            if (",=+<>#;\"\\".indexOf(c) >= 0 || i < from || i >= to)
              s.append('\\');
            s.append(c);
          }
        return s.toString();
      }
    boolean space = false;
    for (int i = from; i < to; i++)
      {
        char c = t.charAt(i);
        if (blank(c))
          {
            if (! space)
              s.append(c);
            space = true;
            continue;
          }
        space = false;
        if (",+<>;\"\\".indexOf(c) >= 0 || c == '#' && i == from)
          s.append('\\');
        s.append(c);
      }
    return s.toString().toUpperCase(java.util.Locale.ENGLISH).toLowerCase(java.util.Locale.ENGLISH);
  }

  private String write(int format)
  {
    String between = format == NEW || format == COMPARE ? "," : ", ";
    String plus = format == NEW || format == COMPARE ? "+" : " + ";
    StringBuffer s = new StringBuffer();
    for (int i = parts.size() - 1; i >= 0; i--)
      {
        Part[] one = (Part[]) parts.get(i);
        ArrayList texts = new ArrayList();
        for (int j = 0; j < one.length; j++)
          {
            String t = write(one[j], format);
            // the ones with a name come first
            texts.add(format != COMPARE ? t : (key(one[j].oid, format) != null ? "0" : "1") + t);
          }
        if (format == COMPARE)
          Collections.sort(texts);
        for (int j = 0; j < one.length; j++)
          {
            if (j > 0)
              s.append(plus);
            s.append(format == COMPARE ? ((String) texts.get(j)).substring(1) : texts.get(j));
          }
        if (i > 0)
          s.append(between);
      }
    return s.toString();
  }

  private String canonical()
  {
    if (canonical == null)
      canonical = write(COMPARE);
    return canonical;
  }

  private static String number(String key) throws IOException
  {
    key = key.trim();
    if (key.regionMatches(true, 0, "OID.", 0, 4))
      key = key.substring(4);
    for (int i = 0; i < KEYS.length; i += 2)
      if (KEYS[i].equalsIgnoreCase(key))
        return KEYS[i + 1];
    if (key.length() == 0 || key.charAt(0) < '0' || key.charAt(0) > '9')
      throw new IOException("unknown keyword: " + key);
    return key;
  }

  private static int hex(String s, int at)
  {
    if (at + 2 > s.length())
      return -1;
    int a = Character.digit(s.charAt(at), 16);
    int b = Character.digit(s.charAt(at + 1), 16);
    return a < 0 || b < 0 ? -1 : a << 4 | b;
  }

  /** Reads the value from at[0] on, up to the separator, into p */
  private static void value(String s, int[] at, Part p) throws IOException
  {
    int n = s.length();
    int i = at[0];
    while (i < n && blank(s.charAt(i)))
      i++;
    if (i < n && s.charAt(i) == '#')
      {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        int h;
        for (i++; (h = hex(s, i)) >= 0; i += 2)
          b.write(h);
        while (i < n && blank(s.charAt(i)))
          i++;
        if (b.size() == 0 || i < n && ",;+".indexOf(s.charAt(i)) < 0)
          throw new IOException("bad hexadecimal digits");
        p.value = b.toByteArray();
        int[] all = { 0 };
        int from = content(p.value, all, p.value.length, -1);
        p.tag = p.value[0] & 255;
        p.text = text(p.tag, p.value, from, all[0]);
        at[0] = i;
        return;
      }
    boolean quoted = i < n && s.charAt(i) == '"';
    if (quoted)
      i++;
    StringBuffer v = new StringBuffer();
    // spaces at the end count only behind a backslash
    int keep = 0;
    boolean closed = ! quoted;
    while (i < n)
      {
        char c = s.charAt(i);
        if (quoted && c == '"')
          {
            closed = true;
            i++;
            while (i < n && blank(s.charAt(i)))
              i++;
            if (i < n && ",;+".indexOf(s.charAt(i)) < 0)
              throw new IOException("something behind the quotation mark");
            break;
          }
        if (! quoted && ",;+".indexOf(c) >= 0)
          break;
        i++;
        if (c == '\\')
          {
            if (i >= n)
              throw new IOException("nothing behind the backslash");
            int h = hex(s, i);
            if (h >= 0)
              {
                // UTF-8
                ByteArrayOutputStream b = new ByteArrayOutputStream();
                while (true)
                  {
                    b.write(h);
                    i += 2;
                    if (i >= n || s.charAt(i) != '\\' || (h = hex(s, i + 1)) < 0)
                      break;
                    i++;
                  }
                v.append(new String(b.toByteArray(), "UTF-8"));
              }
            else
              {
                c = s.charAt(i++);
                if (",=\n+<>#;\\\" ".indexOf(c) < 0)
                  throw new IOException("bad character behind the backslash: " + c);
                v.append(c);
              }
            keep = v.length();
            continue;
          }
        if (! quoted && ("\"<>\n".indexOf(c) >= 0))
          throw new IOException("character needs a backslash: " + c);
        v.append(c);
        if (quoted || ! blank(c))
          keep = v.length();
      }
    if (! closed)
      throw new IOException("quotation mark missing");
    v.setLength(keep);
    at[0] = i;
    p.text = v.toString();
    boolean simple = true;
    for (i = 0; i < keep && simple; i++)
      {
        char c = p.text.charAt(i);
        simple = c >= '0' && c <= '9' || c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z' || " '()+,-./:=?".indexOf(c) >= 0;
      }
    p.tag = keep > 0 && (p.oid.equals(EMAIL) || p.oid.equals(DOMAIN)) ? 22 : simple ? 19 : 12;
    p.value = element(p.tag, p.text.getBytes(p.tag == 12 ? "UTF-8" : "ISO-8859-1"));
  }

  private void parse(String s) throws IOException
  {
    ArrayList all = new ArrayList();
    ArrayList one = new ArrayList();
    int n = s.length();
    int[] at = { 0 };
    while (n > 0)
      {
        int equals = s.indexOf('=', at[0]);
        if (equals < 0)
          throw new IOException("'=' missing");
        Part p = new Part();
        p.oid = number(s.substring(at[0], equals));
        at[0] = equals + 1;
        value(s, at, p);
        one.add(p);
        boolean last = at[0] >= n;
        if (last || s.charAt(at[0]) != '+')
          {
            all.add(0, one);
            one = new ArrayList();
          }
        if (last)
          break;
        at[0]++;
      }
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    for (int i = 0; i < all.size(); i++)
      {
        one = (ArrayList) all.get(i);
        byte[][] b = new byte[one.size()][];
        int length = 0;
        for (int j = 0; j < b.length; j++)
          {
            Part p = (Part) one.get(j);
            byte[] key = oid(p.oid);
            byte[] both = new byte[key.length + p.value.length];
            System.arraycopy(key, 0, both, 0, key.length);
            System.arraycopy(p.value, 0, both, key.length, p.value.length);
            byte[] e = element(0x30, both);
            // a set is in the order of its bytes
            int k = j;
            for (; k > 0 && less(e, b[k - 1]); k--)
              b[k] = b[k - 1];
            b[k] = e;
          }
        ByteArrayOutputStream set = new ByteArrayOutputStream();
        for (int j = 0; j < b.length; j++)
          set.write(b[j], 0, b[j].length);
        byte[] e = element(0x31, set.toByteArray());
        out.write(e, 0, e.length);
      }
    encoded = element(0x30, out.toByteArray());
    // (here they stay in the order of the string)
    for (int i = 0; i < all.size(); i++)
      {
        one = (ArrayList) all.get(i);
        all.set(i, one.toArray(new Part[one.size()]));
      }
    parts = all;
  }

  private static boolean less(byte[] a, byte[] b)
  {
    for (int i = 0; i < a.length && i < b.length; i++)
      if (a[i] != b[i])
        return (a[i] & 255) < (b[i] & 255);
    return a.length < b.length;
  }
}

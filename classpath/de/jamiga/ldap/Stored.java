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

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.ObjectStreamClass;
import java.io.Serializable;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.StringTokenizer;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.RefAddr;
import javax.naming.Reference;
import javax.naming.Referenceable;
import javax.naming.StringRefAddr;
import javax.naming.directory.Attribute;
import javax.naming.directory.Attributes;
import javax.naming.directory.BasicAttribute;
import javax.naming.directory.DirContext;

/**
 * Java objects in a directory (RFC 2713): as a Reference that says how to
 * get them, or serialized. Reading serialized ones can be switched off with
 * -Dcom.sun.jndi.ldap.object.trustSerialData=false; classes are never loaded
 * from the address in javaCodebase.
 */
final class Stored
{
  private static final String[] IDS = {
    "objectClass", "javaSerializedData", "javaClassName", "javaFactory", "javaCodebase", "javaReferenceAddress",
    "javaClassNames"
  };

  private Stored()
  {
  }

  /** The attributes that a program wants, and those for its objects */
  static String[] with(String[] ids)
  {
    ArrayList all = new ArrayList(Arrays.asList(ids));
    all.addAll(Arrays.asList(IDS));
    return (String[]) all.toArray(new String[all.size()]);
  }

  /** Takes them away again, if the program did not want them (null: it wants all) */
  static void remove(Attributes attrs, String[] wanted)
  {
    if (wanted == null)
      return;
    for (int i = 0; i < IDS.length; i++)
      {
        boolean keep = false;
        for (int j = 0; j < wanted.length; j++)
          keep |= wanted[j].equalsIgnoreCase(IDS[i]) || wanted[j].equals("*");
        if (! keep)
          attrs.remove(IDS[i]);
      }
  }

  /** The object is gone, the other attributes stay */
  static void remove(Attributes attrs) throws NamingException
  {
    for (int i = 1; i < IDS.length; i++)
      attrs.remove(IDS[i]);
    Attribute old = attrs.get("objectClass");
    if (old == null)
      return;
    Attribute c = new BasicAttribute(old.getID());
    for (int i = 0; i < old.size(); i++)
      {
        String s = (String) old.get(i);
        if (! s.equalsIgnoreCase("javaObject") && ! s.equalsIgnoreCase("javaNamingReference")
            && ! s.equalsIgnoreCase("javaSerializedObject") && ! s.equalsIgnoreCase("javaMarshalledObject"))
          c.add(s);
      }
    attrs.put(c);
  }

  private static boolean has(Attribute a, String value) throws NamingException
  {
    for (int i = 0; a != null && i < a.size(); i++)
      if (value.equalsIgnoreCase(String.valueOf(a.get(i))))
        return true;
    return false;
  }

  // --- writing ---

  /** Adds an object to the attributes of its entry */
  static void encode(Object o, Attributes attrs, String separator) throws NamingException
  {
    if (o instanceof DirContext)
      {
        for (NamingEnumeration e = ((DirContext) o).getAttributes("").getAll(); e.hasMore();)
          {
            Attribute a = (Attribute) e.next();
            if (attrs.get(a.getID()) == null)
              attrs.put(a);
          }
        return;
      }
    if (o instanceof Referenceable)
      o = ((Referenceable) o).getReference();
    if (o != null && ! (o instanceof Serializable))
      throw new IllegalArgumentException("can only bind Referenceable, Serializable, DirContext");

    Attribute classes = attrs.get("objectClass");
    boolean own = classes == null;
    if (own)
      attrs.put(classes = new BasicAttribute("objectClass", "top"));
    if (o == null)
      return;
    if (own)
      classes.add("javaContainer");
    if (! has(classes, "javaObject"))
      classes.add("javaObject");
    String kind = o instanceof Reference ? "javaNamingReference" : "javaSerializedObject";
    if (! has(classes, kind))
      classes.add(kind);

    if (o instanceof Reference)
      {
        Reference r = (Reference) o;
        put(attrs, "javaClassName", r.getClassName());
        put(attrs, "javaFactory", r.getFactoryClassName());
        put(attrs, "javaCodebase", r.getFactoryClassLocation());
        if (r.size() == 0)
          return;
        char c = separator == null || separator.length() == 0 ? '#' : separator.charAt(0);
        Attribute all = new BasicAttribute("javaReferenceAddress");
        for (int i = 0; i < r.size(); i++)
          {
            RefAddr a = r.get(i);
            String s = "" + c + i + c + a.getType() + c;
            all.add(a instanceof StringRefAddr ? s + a.getContent() : s + c + base64(bytes(a)));
          }
        attrs.put(all);
        return;
      }
    put(attrs, "javaClassName", o.getClass().getName());
    Attribute names = new BasicAttribute("javaClassNames");
    addNames(names, o.getClass());
    attrs.put(names);
    attrs.put("javaSerializedData", bytes(o));
  }

  private static void put(Attributes attrs, String id, String value)
  {
    if (value != null)
      attrs.put(id, value);
  }

  /** The classes and interfaces of an object */
  private static void addNames(Attribute names, Class c)
  {
    if (c == null)
      return;
    names.add(c.getName());
    addNames(names, c.getSuperclass());
    Class[] more = c.getInterfaces();
    for (int i = 0; i < more.length; i++)
      addNames(names, more[i]);
  }

  private static byte[] bytes(Object o) throws NamingException
  {
    try
      {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        ObjectOutputStream out = new ObjectOutputStream(b);
        out.writeObject(o);
        out.close();
        return b.toByteArray();
      }
    catch (IOException e)
      {
        throw Connection.because(new NamingException("problem serializing the object"), e);
      }
  }

  // --- reading ---

  /** The object of an entry, or null */
  static Object decode(Attributes attrs, LdapCtx ctx) throws NamingException
  {
    if (attrs.get("javaClassName") == null)
      return null;
    Attribute data = attrs.get("javaSerializedData");
    if (data != null && data.size() > 0)
      return object((byte[]) data.get());
    if (! has(attrs.get("objectClass"), "javaNamingReference"))
      return null;
    Reference r = new Reference(text(attrs, "javaClassName"), text(attrs, "javaFactory"), text(attrs, "javaCodebase"));
    Attribute all = attrs.get("javaReferenceAddress");
    RefAddr[] sorted = new RefAddr[all == null ? 0 : all.size()];
    for (int i = 0; i < sorted.length; i++)
      {
        // #0#type#text or #0#type##serialized
        String s = (String) all.get(i);
        char c = s.length() == 0 ? '#' : s.charAt(0);
        int second = s.indexOf(c, 1), third = second < 0 ? -1 : s.indexOf(c, second + 1), at = -1;
        try
          {
            at = Integer.parseInt(s.substring(1, Math.max(1, second)));
          }
        catch (NumberFormatException e)
          {
          }
        if (third < 0 || at < 0 || at >= sorted.length)
          throw new NamingException("malformed javaReferenceAddress attribute: " + s);
        String type = s.substring(second + 1, third), rest = s.substring(third + 1);
        if (rest.length() > 1 && rest.charAt(0) == c)
          sorted[at] = (RefAddr) object(base64(rest.substring(1)));
        else
          sorted[at] = new StringRefAddr(type, rest.length() == 0 ? null : rest);
      }
    for (int i = 0; i < sorted.length; i++)
      if (sorted[i] != null)
        r.add(sorted[i]);
    return r;
  }

  private static String text(Attributes attrs, String id) throws NamingException
  {
    Attribute a = attrs.get(id);
    return a == null || a.size() == 0 ? null : (String) a.get();
  }

  /** Finds the classes of the program */
  private static final class Input extends ObjectInputStream
  {
    Input(InputStream in) throws IOException
    {
      super(in);
    }

    protected Class resolveClass(ObjectStreamClass c) throws IOException, ClassNotFoundException
    {
      try
        {
          return Class.forName(c.getName(), false, Thread.currentThread().getContextClassLoader());
        }
      catch (ClassNotFoundException e)
        {
          return super.resolveClass(c);
        }
    }
  }

  private static Object object(byte[] data) throws NamingException
  {
    if ("false".equalsIgnoreCase(System.getProperty("com.sun.jndi.ldap.object.trustSerialData")))
      throw new NamingException("Object deserialization is not allowed");
    try
      {
        ObjectInputStream in = new Input(new ByteArrayInputStream(data));
        return in.readObject();
      }
    catch (Exception e)
      {
        throw Connection.because(new NamingException("problem reading the serialized object"), e);
      }
  }

  // --- base 64 ---

  private static final String DIGITS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

  private static String base64(byte[] b)
  {
    StringBuffer s = new StringBuffer();
    for (int i = 0; i < b.length; i += 3)
      {
        int n = (b[i] & 0xff) << 16 | (i + 1 < b.length ? (b[i + 1] & 0xff) << 8 : 0) | (i + 2 < b.length ? b[i + 2] & 0xff : 0);
        s.append(DIGITS.charAt(n >> 18)).append(DIGITS.charAt(n >> 12 & 63));
        s.append(i + 1 < b.length ? DIGITS.charAt(n >> 6 & 63) : '=');
        s.append(i + 2 < b.length ? DIGITS.charAt(n & 63) : '=');
      }
    return s.toString();
  }

  private static byte[] base64(String s)
  {
    ByteArrayOutputStream b = new ByteArrayOutputStream();
    int n = 0, bits = 0;
    for (int i = 0; i < s.length(); i++)
      {
        int d = DIGITS.indexOf(s.charAt(i));
        if (d < 0)
          continue;
        n = n << 6 | d;
        bits += 6;
        if (bits >= 8)
          b.write(n >> (bits -= 8));
      }
    return b.toByteArray();
  }
}

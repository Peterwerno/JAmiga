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

package javax.naming.directory;

import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.lang.reflect.Array;
import java.util.Arrays;
import java.util.NoSuchElementException;
import java.util.Vector;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.OperationNotSupportedException;

/** An attribute with its values */
public class BasicAttribute implements Attribute
{
  private static final long serialVersionUID = 6743528196119291326L;

  protected String attrID;
  protected transient Vector values;
  protected boolean ordered;

  public BasicAttribute(String id)
  {
    this(id, false);
  }

  public BasicAttribute(String id, Object value)
  {
    this(id, value, false);
  }

  public BasicAttribute(String id, boolean ordered)
  {
    attrID = id;
    values = new Vector();
    this.ordered = ordered;
  }

  public BasicAttribute(String id, Object value, boolean ordered)
  {
    this(id, ordered);
    values.add(value);
  }

  public Object clone()
  {
    try
      {
        BasicAttribute a = (BasicAttribute) super.clone();
        a.values = (Vector) values.clone();
        return a;
      }
    catch (CloneNotSupportedException e)
      {
        BasicAttribute a = new BasicAttribute(attrID, ordered);
        a.values = (Vector) values.clone();
        return a;
      }
  }

  /** Arrays (passwords, pictures) are equal if their elements are */
  private static boolean same(Object a, Object b)
  {
    if (a == b)
      return true;
    if (a == null || b == null)
      return false;
    if (a instanceof byte[] && b instanceof byte[])
      return Arrays.equals((byte[]) a, (byte[]) b);
    if (! a.getClass().isArray())
      return a.equals(b);
    if (a.getClass() != b.getClass() || Array.getLength(a) != Array.getLength(b))
      return false;
    for (int i = Array.getLength(a); --i >= 0;)
      {
        Object x = Array.get(a, i), y = Array.get(b, i);
        if (x == null ? y != null : ! x.equals(y))
          return false;
      }
    return true;
  }

  private static int find(Vector values, Object value)
  {
    for (int i = 0; i < values.size(); i++)
      if (same(value, values.get(i)))
        return i;
    return -1;
  }

  public boolean equals(Object obj)
  {
    if (! (obj instanceof Attribute))
      return false;
    Attribute a = (Attribute) obj;
    if (isOrdered() != a.isOrdered() || ! attrID.equals(a.getID()) || size() != a.size())
      return false;
    try
      {
        for (int i = 0; i < size(); i++)
          if (ordered ? ! same(get(i), a.get(i)) : find(values, a.get(i)) < 0)
            return false;
        return true;
      }
    catch (NamingException e)
      {
        return false;
      }
  }

  public int hashCode()
  {
    int h = attrID.hashCode();
    for (int i = 0; i < values.size(); i++)
      {
        Object v = values.get(i);
        if (v == null)
          continue;
        if (v.getClass().isArray())
          {
            for (int j = Array.getLength(v); --j >= 0;)
              {
                Object e = Array.get(v, j);
                if (e != null)
                  h += e.hashCode();
              }
          }
        else
          h += v.hashCode();
      }
    return h;
  }

  public String toString()
  {
    StringBuffer b = new StringBuffer(attrID).append(": ");
    if (values.isEmpty())
      b.append("No values");
    for (int i = 0; i < values.size(); i++)
      {
        if (i > 0)
          b.append(", ");
        b.append(values.get(i));
      }
    return b.toString();
  }

  public NamingEnumeration getAll() throws NamingException
  {
    return new Values(values.elements());
  }

  /** Any Enumeration as a NamingEnumeration */
  static final class Values implements NamingEnumeration
  {
    private final java.util.Enumeration all;

    Values(java.util.Enumeration all)
    {
      this.all = all;
    }

    public boolean hasMoreElements()
    {
      return all.hasMoreElements();
    }

    public Object nextElement()
    {
      return all.nextElement();
    }

    public boolean hasMore()
    {
      return all.hasMoreElements();
    }

    public Object next()
    {
      return all.nextElement();
    }

    public void close()
    {
    }
  }

  public Object get() throws NamingException
  {
    if (values.isEmpty())
      throw new NoSuchElementException("Attribute " + getID() + " has no value");
    return values.get(0);
  }

  public int size()
  {
    return values.size();
  }

  public String getID()
  {
    return attrID;
  }

  public boolean contains(Object val)
  {
    return find(values, val) >= 0;
  }

  public boolean add(Object val)
  {
    if (! ordered && contains(val))
      return false;
    values.add(val);
    return true;
  }

  public boolean remove(Object val)
  {
    int i = find(values, val);
    if (i < 0)
      return false;
    values.remove(i);
    return true;
  }

  public void clear()
  {
    values.clear();
  }

  public boolean isOrdered()
  {
    return ordered;
  }

  public Object get(int ix) throws NamingException
  {
    return values.get(ix);
  }

  public Object remove(int ix)
  {
    return values.remove(ix);
  }

  public void add(int ix, Object val)
  {
    checkNew(val);
    values.add(ix, val);
  }

  public Object set(int ix, Object val)
  {
    checkNew(val);
    return values.set(ix, val);
  }

  private void checkNew(Object val)
  {
    if (! ordered && contains(val))
      throw new IllegalStateException("Cannot add duplicate to unordered attribute");
  }

  public DirContext getAttributeSyntaxDefinition() throws NamingException
  {
    throw new OperationNotSupportedException("attribute syntax");
  }

  public DirContext getAttributeDefinition() throws NamingException
  {
    throw new OperationNotSupportedException("attribute definition");
  }

  private void writeObject(ObjectOutputStream s) throws IOException
  {
    s.defaultWriteObject();
    s.writeInt(values.size());
    for (int i = 0; i < values.size(); i++)
      s.writeObject(values.get(i));
  }

  private void readObject(ObjectInputStream s) throws IOException, ClassNotFoundException
  {
    s.defaultReadObject();
    values = new Vector();
    for (int n = s.readInt(); n > 0; n--)
      values.add(s.readObject());
  }
}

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
import java.util.Vector;
import javax.naming.NamingEnumeration;

/** A set of attributes. They stay in the order in which they came. */
public class BasicAttributes implements Attributes
{
  private static final long serialVersionUID = 4980164073184639448L;

  private boolean ignoreCase;
  private transient Vector all = new Vector();

  public BasicAttributes()
  {
  }

  public BasicAttributes(boolean ignoreCase)
  {
    this.ignoreCase = ignoreCase;
  }

  public BasicAttributes(String attrID, Object val)
  {
    put(attrID, val);
  }

  public BasicAttributes(String attrID, Object val, boolean ignoreCase)
  {
    this.ignoreCase = ignoreCase;
    put(attrID, val);
  }

  public Object clone()
  {
    BasicAttributes a;
    try
      {
        a = (BasicAttributes) super.clone();
      }
    catch (CloneNotSupportedException e)
      {
        a = new BasicAttributes(ignoreCase);
      }
    a.all = (Vector) all.clone();
    return a;
  }

  public boolean isCaseIgnored()
  {
    return ignoreCase;
  }

  public int size()
  {
    return all.size();
  }

  private int find(String id)
  {
    for (int i = 0; i < all.size(); i++)
      {
        String other = ((Attribute) all.get(i)).getID();
        if (ignoreCase ? id.equalsIgnoreCase(other) : id.equals(other))
          return i;
      }
    return -1;
  }

  public Attribute get(String attrID)
  {
    int i = find(attrID);
    return i < 0 ? null : (Attribute) all.get(i);
  }

  public NamingEnumeration getAll()
  {
    return new BasicAttribute.Values(all.elements());
  }

  public NamingEnumeration getIDs()
  {
    Vector ids = new Vector();
    for (int i = 0; i < all.size(); i++)
      ids.add(((Attribute) all.get(i)).getID());
    return new BasicAttribute.Values(ids.elements());
  }

  public Attribute put(String attrID, Object val)
  {
    return put(new BasicAttribute(attrID, val));
  }

  public Attribute put(Attribute attr)
  {
    int i = find(attr.getID());
    if (i >= 0)
      return (Attribute) all.set(i, attr);
    all.add(attr);
    return null;
  }

  public Attribute remove(String attrID)
  {
    int i = find(attrID);
    return i < 0 ? null : (Attribute) all.remove(i);
  }

  public String toString()
  {
    if (all.isEmpty())
      return "No attributes";
    StringBuffer b = new StringBuffer("{");
    for (int i = 0; i < all.size(); i++)
      {
        Attribute a = (Attribute) all.get(i);
        if (i > 0)
          b.append(", ");
        b.append(ignoreCase ? a.getID().toLowerCase(java.util.Locale.ENGLISH) : a.getID()).append('=').append(a);
      }
    return b.append('}').toString();
  }

  public boolean equals(Object obj)
  {
    if (! (obj instanceof Attributes))
      return false;
    Attributes other = (Attributes) obj;
    if (ignoreCase != other.isCaseIgnored() || size() != other.size())
      return false;
    for (int i = 0; i < all.size(); i++)
      {
        Attribute a = (Attribute) all.get(i);
        if (! a.equals(other.get(a.getID())))
          return false;
      }
    return true;
  }

  public int hashCode()
  {
    int h = ignoreCase ? 1 : 0;
    for (int i = 0; i < all.size(); i++)
      h += all.get(i).hashCode();
    return h;
  }

  private void writeObject(ObjectOutputStream s) throws IOException
  {
    s.defaultWriteObject();
    s.writeInt(all.size());
    for (int i = 0; i < all.size(); i++)
      s.writeObject(all.get(i));
  }

  private void readObject(ObjectInputStream s) throws IOException, ClassNotFoundException
  {
    s.defaultReadObject();
    all = new Vector();
    for (int n = s.readInt(); n > 0; n--)
      put((Attribute) s.readObject());
  }
}

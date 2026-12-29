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

import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.util.Enumeration;
import java.util.Vector;

/** A name that may lead through several naming systems: components with "/" between them */
public class CompositeName implements Name
{
  private static final long serialVersionUID = 1667768148915813118L;

  private transient Vector parts;

  public CompositeName()
  {
    parts = new Vector();
  }

  public CompositeName(String n) throws InvalidNameException
  {
    parts = Syntax.COMPOSITE.parse(n);
  }

  protected CompositeName(Enumeration comps)
  {
    parts = new Vector();
    while (comps.hasMoreElements())
      parts.add((String) comps.nextElement());
  }

  private CompositeName(Vector parts)
  {
    this.parts = parts;
  }

  public String toString()
  {
    return Syntax.COMPOSITE.print(parts);
  }

  public boolean equals(Object obj)
  {
    return obj instanceof CompositeName && parts.equals(((CompositeName) obj).parts);
  }

  public int hashCode()
  {
    return Syntax.COMPOSITE.hash(parts);
  }

  public int compareTo(Object obj)
  {
    if (! (obj instanceof CompositeName))
      throw new ClassCastException("Not a CompositeName");
    return Syntax.COMPOSITE.compare(parts, ((CompositeName) obj).parts);
  }

  public Object clone()
  {
    return new CompositeName((Vector) parts.clone());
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
    return new CompositeName(Syntax.part(parts, 0, posn));
  }

  public Name getSuffix(int posn)
  {
    return new CompositeName(Syntax.part(parts, posn, parts.size()));
  }

  public boolean startsWith(Name n)
  {
    return n instanceof CompositeName && Syntax.COMPOSITE.contains(parts, 0, ((CompositeName) n).parts);
  }

  public boolean endsWith(Name n)
  {
    return n instanceof CompositeName && Syntax.COMPOSITE.contains(parts, size() - n.size(), ((CompositeName) n).parts);
  }

  public Name addAll(Name suffix) throws InvalidNameException
  {
    return addAll(size(), suffix);
  }

  public Name addAll(int posn, Name n) throws InvalidNameException
  {
    if (! (n instanceof CompositeName))
      throw new InvalidNameException("Not a composite name: " + n);
    Syntax.COMPOSITE.add(parts, posn, n);
    return this;
  }

  public Name add(String comp) throws InvalidNameException
  {
    return add(size(), comp);
  }

  public Name add(int posn, String comp) throws InvalidNameException
  {
    Syntax.COMPOSITE.add(parts, posn, comp);
    return this;
  }

  public Object remove(int posn) throws InvalidNameException
  {
    return parts.remove(posn);
  }

  private void writeObject(ObjectOutputStream s) throws IOException
  {
    s.writeInt(size());
    for (int i = 0; i < size(); i++)
      s.writeObject(get(i));
  }

  private void readObject(ObjectInputStream s) throws IOException, ClassNotFoundException
  {
    parts = new Vector();
    for (int n = s.readInt(); n > 0; n--)
      parts.add((String) s.readObject());
  }
}

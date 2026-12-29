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
import java.util.Properties;
import java.util.Vector;

/** A name of one naming system, whose rules are in properties */
public class CompoundName implements Name
{
  private static final long serialVersionUID = 3513100557083972036L;

  protected transient Properties mySyntax;
  private transient Syntax syntax;
  private transient Vector parts;

  protected CompoundName(Enumeration comps, Properties syntax)
  {
    this(new Vector(), new Syntax(syntax), syntax);
    while (comps.hasMoreElements())
      parts.add((String) comps.nextElement());
  }

  public CompoundName(String n, Properties syntax) throws InvalidNameException
  {
    this(null, new Syntax(syntax), syntax);
    parts = this.syntax.parse(n);
  }

  private CompoundName(Vector parts, Syntax syntax, Properties mySyntax)
  {
    this.parts = parts;
    this.syntax = syntax;
    this.mySyntax = mySyntax;
  }

  public String toString()
  {
    return syntax.print(parts);
  }

  public boolean equals(Object obj)
  {
    if (! (obj instanceof CompoundName))
      return false;
    CompoundName n = (CompoundName) obj;
    return size() == n.size() && syntax.contains(parts, 0, n.parts);
  }

  public int hashCode()
  {
    return syntax.hash(parts);
  }

  public Object clone()
  {
    return new CompoundName((Vector) parts.clone(), syntax, mySyntax);
  }

  public int compareTo(Object obj)
  {
    if (! (obj instanceof CompoundName))
      throw new ClassCastException("Not a CompoundName");
    return syntax.compare(parts, ((CompoundName) obj).parts);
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
    return new CompoundName(Syntax.part(parts, 0, posn), syntax, mySyntax);
  }

  public Name getSuffix(int posn)
  {
    return new CompoundName(Syntax.part(parts, posn, parts.size()), syntax, mySyntax);
  }

  public boolean startsWith(Name n)
  {
    return n instanceof CompoundName && syntax.contains(parts, 0, ((CompoundName) n).parts);
  }

  public boolean endsWith(Name n)
  {
    return n instanceof CompoundName && syntax.contains(parts, size() - n.size(), ((CompoundName) n).parts);
  }

  public Name addAll(Name suffix) throws InvalidNameException
  {
    return addAll(size(), suffix);
  }

  public Name addAll(int posn, Name n) throws InvalidNameException
  {
    if (! (n instanceof CompoundName))
      throw new InvalidNameException("Not a compound name: " + n);
    syntax.add(parts, posn, n);
    return this;
  }

  public Name add(String comp) throws InvalidNameException
  {
    return add(size(), comp);
  }

  public Name add(int posn, String comp) throws InvalidNameException
  {
    syntax.add(parts, posn, comp);
    return this;
  }

  public Object remove(int posn) throws InvalidNameException
  {
    return parts.remove(posn);
  }

  private void writeObject(ObjectOutputStream s) throws IOException
  {
    s.writeObject(mySyntax);
    s.writeInt(size());
    for (int i = 0; i < size(); i++)
      s.writeObject(get(i));
  }

  private void readObject(ObjectInputStream s) throws IOException, ClassNotFoundException
  {
    mySyntax = (Properties) s.readObject();
    syntax = new Syntax(mySyntax);
    parts = new Vector();
    for (int n = s.readInt(); n > 0; n--)
      parts.add((String) s.readObject());
  }
}

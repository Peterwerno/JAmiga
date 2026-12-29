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

/** What goes wrong with names; it knows how far the search for a name came */
public class NamingException extends Exception
{
  private static final long serialVersionUID = -1299181962103167177L;

  protected Name resolvedName;
  protected Object resolvedObj;
  protected Name remainingName;
  protected Throwable rootException;

  public NamingException()
  {
  }

  public NamingException(String explanation)
  {
    super(explanation);
  }

  public Name getResolvedName()
  {
    return resolvedName;
  }

  public Name getRemainingName()
  {
    return remainingName;
  }

  public Object getResolvedObj()
  {
    return resolvedObj;
  }

  public String getExplanation()
  {
    return getMessage();
  }

  public void setResolvedName(Name name)
  {
    resolvedName = name == null ? null : (Name) name.clone();
  }

  public void setRemainingName(Name name)
  {
    remainingName = name == null ? null : (Name) name.clone();
  }

  public void setResolvedObj(Object obj)
  {
    resolvedObj = obj;
  }

  public void appendRemainingComponent(String name)
  {
    if (name == null)
      return;
    try
      {
        if (remainingName == null)
          remainingName = new CompositeName();
        remainingName.add(name);
      }
    catch (NamingException e)
      {
        throw new IllegalArgumentException(e.toString());
      }
  }

  public void appendRemainingName(Name name)
  {
    if (name == null)
      return;
    if (remainingName == null)
      {
        setRemainingName(name);
        return;
      }
    try
      {
        remainingName.addAll(name);
      }
    catch (NamingException e)
      {
        throw new IllegalArgumentException(e.toString());
      }
  }

  public Throwable getRootCause()
  {
    return rootException;
  }

  public void setRootCause(Throwable e)
  {
    if (e != this)
      rootException = e;
  }

  public Throwable getCause()
  {
    return rootException;
  }

  public Throwable initCause(Throwable cause)
  {
    super.initCause(cause);
    setRootCause(cause);
    return this;
  }

  public String toString()
  {
    String s = super.toString();
    if (rootException != null)
      s += " [Root exception is " + rootException + "]";
    if (remainingName != null)
      s += "; remaining name '" + remainingName + "'";
    return s;
  }

  public String toString(boolean detail)
  {
    if (! detail || resolvedObj == null)
      return toString();
    return toString() + "; resolved object " + resolvedObj;
  }
}

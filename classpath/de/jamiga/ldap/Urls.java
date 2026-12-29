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

import java.util.Hashtable;
import javax.naming.CompositeName;
import javax.naming.Name;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.OperationNotSupportedException;
import javax.naming.directory.Attributes;
import javax.naming.directory.DirContext;
import javax.naming.directory.ModificationItem;
import javax.naming.directory.SearchControls;
import javax.naming.ldap.Control;
import javax.naming.ldap.LdapContext;

/**
 * A context whose names are URLs: each call opens a connection, does the
 * same with the entry of the URL, and closes it
 */
final class Urls extends LdapCtx
{
  private static final Name SELF = new CompositeName();

  Urls(Hashtable env)
  {
    super(env);
  }

  /** A URL has "/" in it */
  Name name(String s) throws NamingException
  {
    return new CompositeName().add(s);
  }

  Connection connection() throws NamingException
  {
    throw new OperationNotSupportedException("This needs an LDAP URL");
  }

  public LdapContext newInstance(Control[] reqCtls) throws NamingException
  {
    throw new OperationNotSupportedException("newInstance");
  }

  private static LdapUrl url(Name name) throws NamingException
  {
    // As a Name the URL is one component, or it was cut at each "/"
    return new LdapUrl(name.size() == 1 ? name.get(0) : name.toString());
  }

  /** The context for a URL (which can also say the attributes, how deep, and the filter) */
  private LdapCtx open(Name name) throws NamingException
  {
    LdapUrl url = url(name);
    LdapCtx c = new LdapCtx(environment(), new LdapUrl[] { url });
    c.useUrl(url);
    return c;
  }

  private static NamingException at(Name name, NamingException e) throws NamingException
  {
    e.setRemainingName(new CompositeName().add(url(name).dn));
    return e;
  }

  public void rename(Name oldName, Name newName) throws NamingException
  {
    LdapUrl from = url(oldName), to = url(newName);
    if (! from.server().equals(to.server()))
      throw new OperationNotSupportedException("The new name is on another server");
    LdapCtx c = new LdapCtx(environment(), new LdapUrl[] { new LdapUrl(from.server()) });
    try
      {
        // Both from the root of the server
        c.rename(new CompositeName().add(from.dn), new CompositeName().add(to.dn));
      }
    finally
      {
        c.close();
      }
  }

  public Object lookup(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.lookup(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public Object lookupLink(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.lookupLink(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public NamingEnumeration list(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.list(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public NamingEnumeration listBindings(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.listBindings(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public Attributes getAttributes(Name name, String[] attrIds) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.getAttributes(SELF, attrIds);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public NamingEnumeration search(Name name, Attributes matching, String[] attrs) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.search(SELF, matching, attrs);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public NamingEnumeration search(Name name, String filter, SearchControls cons) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.search(SELF, filter, cons);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public NamingEnumeration search(Name name, String filter, Object[] args, SearchControls cons) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.search(SELF, filter, args, cons);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public void bind(Name name, Object obj, Attributes attrs) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        c.bind(SELF, obj, attrs);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public void rebind(Name name, Object obj, Attributes attrs) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        c.rebind(SELF, obj, attrs);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public void unbind(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        c.unbind(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public void destroySubcontext(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        c.destroySubcontext(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public DirContext createSubcontext(Name name, Attributes attrs) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.createSubcontext(SELF, attrs);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public void modifyAttributes(Name name, ModificationItem[] mods) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        c.modifyAttributes(SELF, mods);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public DirContext getSchema(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.getSchema(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }

  public DirContext getSchemaClassDefinition(Name name) throws NamingException
  {
    LdapCtx c = open(name);
    try
      {
        return c.getSchemaClassDefinition(SELF);
      }
    catch (NamingException e)
      {
        throw at(name, e);
      }
    finally
      {
        c.close();
      }
  }
}

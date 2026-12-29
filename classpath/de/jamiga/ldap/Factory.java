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
import javax.naming.ConfigurationException;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NamingException;
import javax.naming.spi.InitialContextFactory;
import javax.naming.spi.ObjectFactory;

/**
 * Behind com.sun.jndi.ldap.LdapCtxFactory, the name that programs use, and
 * behind names that are LDAP URLs
 */
public class Factory implements InitialContextFactory, ObjectFactory
{
  public Context getInitialContext(Hashtable env) throws NamingException
  {
    return new LdapCtx(env, LdapUrl.list(env == null ? null : (String) env.get(Context.PROVIDER_URL)));
  }

  /** The entry for a URL, or the first of several that can be reached; null: a context for URLs */
  public Object getObjectInstance(Object info, Name name, Context nameCtx, Hashtable env) throws Exception
  {
    if (info == null)
      return new Urls(env);
    String[] urls = info instanceof String[] ? (String[]) info : new String[] { info.toString() };
    NamingException problem = new ConfigurationException("No LDAP URL");
    for (int i = 0; i < urls.length; i++)
      {
        try
          {
            return new Urls(env).lookup(urls[i]);
          }
        catch (NamingException e)
          {
            problem = e;
          }
      }
    throw problem;
  }
}

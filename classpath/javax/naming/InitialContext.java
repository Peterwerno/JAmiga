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
import java.io.InputStream;
import java.lang.ref.WeakReference;
import java.net.URL;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Iterator;
import java.util.Map;
import java.util.Properties;
import javax.naming.spi.NamingManager;

/**
 * Where a program begins to look for names. The environment says which
 * provider answers; names that are URLs go to the one for their scheme.
 */
public class InitialContext implements Context
{
  /** These can also come from an applet or the system properties */
  private static final String[] PROPERTIES = {
    INITIAL_CONTEXT_FACTORY, OBJECT_FACTORIES, URL_PKG_PREFIXES, STATE_FACTORIES,
    PROVIDER_URL, DNS_URL, "java.naming.factory.control"
  };

  protected Hashtable myProps;
  protected Context defaultInitCtx;
  protected boolean gotDefault;

  /** The files jndi.properties of the class loader that asked last */
  private static WeakReference loaderOfFiles;
  private static Hashtable files;

  protected InitialContext(boolean lazy) throws NamingException
  {
    if (! lazy)
      init(null);
  }

  public InitialContext() throws NamingException
  {
    init(null);
  }

  public InitialContext(Hashtable environment) throws NamingException
  {
    init(environment);
  }

  protected void init(Hashtable environment) throws NamingException
  {
    myProps = environment == null ? new Hashtable() : (Hashtable) environment.clone();
    Object applet = myProps.get(APPLET);
    for (int i = 0; i < PROPERTIES.length; i++)
      {
        if (myProps.get(PROPERTIES[i]) != null)
          continue;
        String value = applet == null ? null : parameter(applet, PROPERTIES[i]);
        if (value == null)
          {
            try
              {
                value = System.getProperty(PROPERTIES[i]);
              }
            catch (SecurityException e)
              {
              }
          }
        if (value != null)
          myProps.put(PROPERTIES[i], value);
      }
    merge(myProps, files());
    // Only so a program learns at once that there is no server or that the
    // password is wrong
    if (myProps.get(INITIAL_CONTEXT_FACTORY) != null)
      getDefaultInitCtx();
  }

  /** Applet.getParameter(), without a need for java.applet and AWT */
  private static String parameter(Object applet, String name)
  {
    try
      {
        return (String) applet.getClass().getMethod("getParameter", new Class[] { String.class })
          .invoke(applet, new Object[] { name });
      }
    catch (Exception e)
      {
        return null;
      }
  }

  /** What is there already stays; lists get longer */
  private static void merge(Hashtable all, Hashtable more)
  {
    for (Iterator i = more.entrySet().iterator(); i.hasNext();)
      {
        Map.Entry e = (Map.Entry) i.next();
        String name = (String) e.getKey();
        Object old = all.get(name);
        if (old == null)
          all.put(name, e.getValue());
        else if (old instanceof String
                 && (name.equals(OBJECT_FACTORIES) || name.equals(STATE_FACTORIES) || name.equals(URL_PKG_PREFIXES)
                     || name.equals("java.naming.factory.control")))
          all.put(name, old + ":" + e.getValue());
      }
  }

  private static synchronized Hashtable files() throws NamingException
  {
    ClassLoader loader = Thread.currentThread().getContextClassLoader();
    if (loader == null)
      loader = ClassLoader.getSystemClassLoader();
    if (loaderOfFiles != null && loaderOfFiles.get() == loader)
      return files;
    Hashtable all = new Hashtable();
    try
      {
        for (Enumeration e = loader.getResources("jndi.properties"); e.hasMoreElements();)
          {
            Properties p = new Properties();
            InputStream in = ((URL) e.nextElement()).openStream();
            try
              {
                p.load(in);
              }
            finally
              {
                in.close();
              }
            merge(all, p);
          }
      }
    catch (IOException e)
      {
        NamingException x = new ConfigurationException("Error reading application resource file");
        x.setRootCause(e);
        throw x;
      }
    loaderOfFiles = new WeakReference(loader);
    return files = all;
  }

  protected Context getDefaultInitCtx() throws NamingException
  {
    if (! gotDefault)
      {
        defaultInitCtx = NamingManager.getInitialContext(myProps);
        gotDefault = true;
      }
    if (defaultInitCtx == null)
      throw new NoInitialContextException();
    return defaultInitCtx;
  }

  protected Context getURLOrDefaultInitCtx(String name) throws NamingException
  {
    if (! NamingManager.hasInitialContextFactoryBuilder())
      {
        int colon = name.indexOf(':'), slash = name.indexOf('/');
        if (colon > 0 && (slash < 0 || colon < slash))
          {
            Context c = NamingManager.getURLContext(name.substring(0, colon), myProps);
            if (c != null)
              return c;
          }
      }
    return getDefaultInitCtx();
  }

  protected Context getURLOrDefaultInitCtx(Name name) throws NamingException
  {
    return name.size() == 0 ? getDefaultInitCtx() : getURLOrDefaultInitCtx(name.get(0));
  }

  public Object lookup(String name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).lookup(name);
  }

  public Object lookup(Name name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).lookup(name);
  }

  public void bind(String name, Object obj) throws NamingException
  {
    getURLOrDefaultInitCtx(name).bind(name, obj);
  }

  public void bind(Name name, Object obj) throws NamingException
  {
    getURLOrDefaultInitCtx(name).bind(name, obj);
  }

  public void rebind(String name, Object obj) throws NamingException
  {
    getURLOrDefaultInitCtx(name).rebind(name, obj);
  }

  public void rebind(Name name, Object obj) throws NamingException
  {
    getURLOrDefaultInitCtx(name).rebind(name, obj);
  }

  public void unbind(String name) throws NamingException
  {
    getURLOrDefaultInitCtx(name).unbind(name);
  }

  public void unbind(Name name) throws NamingException
  {
    getURLOrDefaultInitCtx(name).unbind(name);
  }

  public void rename(String oldName, String newName) throws NamingException
  {
    getURLOrDefaultInitCtx(oldName).rename(oldName, newName);
  }

  public void rename(Name oldName, Name newName) throws NamingException
  {
    getURLOrDefaultInitCtx(oldName).rename(oldName, newName);
  }

  public NamingEnumeration list(String name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).list(name);
  }

  public NamingEnumeration list(Name name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).list(name);
  }

  public NamingEnumeration listBindings(String name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).listBindings(name);
  }

  public NamingEnumeration listBindings(Name name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).listBindings(name);
  }

  public void destroySubcontext(String name) throws NamingException
  {
    getURLOrDefaultInitCtx(name).destroySubcontext(name);
  }

  public void destroySubcontext(Name name) throws NamingException
  {
    getURLOrDefaultInitCtx(name).destroySubcontext(name);
  }

  public Context createSubcontext(String name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).createSubcontext(name);
  }

  public Context createSubcontext(Name name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).createSubcontext(name);
  }

  public Object lookupLink(String name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).lookupLink(name);
  }

  public Object lookupLink(Name name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).lookupLink(name);
  }

  public NameParser getNameParser(String name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).getNameParser(name);
  }

  public NameParser getNameParser(Name name) throws NamingException
  {
    return getURLOrDefaultInitCtx(name).getNameParser(name);
  }

  /** The initial context has no name itself */
  public String composeName(String name, String prefix) throws NamingException
  {
    return name;
  }

  public Name composeName(Name name, Name prefix) throws NamingException
  {
    return (Name) name.clone();
  }

  public Object addToEnvironment(String propName, Object propVal) throws NamingException
  {
    myProps.put(propName, propVal);
    return getDefaultInitCtx().addToEnvironment(propName, propVal);
  }

  public Object removeFromEnvironment(String propName) throws NamingException
  {
    myProps.remove(propName);
    return getDefaultInitCtx().removeFromEnvironment(propName);
  }

  public Hashtable getEnvironment() throws NamingException
  {
    return getDefaultInitCtx().getEnvironment();
  }

  public void close() throws NamingException
  {
    myProps = null;
    if (defaultInitCtx != null)
      {
        defaultInitCtx.close();
        defaultInitCtx = null;
      }
    gotDefault = false;
  }

  public String getNameInNamespace() throws NamingException
  {
    return getDefaultInitCtx().getNameInNamespace();
  }
}

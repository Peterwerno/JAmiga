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

package javax.naming.spi;

import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.Hashtable;
import java.util.Properties;
import java.util.StringTokenizer;
import javax.naming.CannotProceedException;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NamingException;
import javax.naming.NoInitialContextException;
import javax.naming.RefAddr;
import javax.naming.Reference;
import javax.naming.Referenceable;
import javax.naming.StringRefAddr;
import javax.naming.directory.Attributes;

/**
 * Finds the classes of the providers. A Reference that names a factory only
 * works if that is in the class path: nothing is loaded from other computers.
 */
public class NamingManager
{
  public static final String CPE = "java.naming.spi.CannotProceedException";

  private static InitialContextFactoryBuilder contextBuilder;
  private static ObjectFactoryBuilder objectBuilder;

  NamingManager()
  {
  }

  private static void checkSetFactory()
  {
    SecurityManager s = System.getSecurityManager();
    if (s != null)
      s.checkSetFactory();
  }

  public static synchronized void setObjectFactoryBuilder(ObjectFactoryBuilder builder) throws NamingException
  {
    if (objectBuilder != null)
      throw new IllegalStateException("ObjectFactoryBuilder already set");
    checkSetFactory();
    objectBuilder = builder;
  }

  public static boolean hasInitialContextFactoryBuilder()
  {
    return contextBuilder != null;
  }

  public static synchronized void setInitialContextFactoryBuilder(InitialContextFactoryBuilder builder)
    throws NamingException
  {
    if (contextBuilder != null)
      throw new IllegalStateException("InitialContextFactoryBuilder already set");
    checkSetFactory();
    contextBuilder = builder;
  }

  // --- finding classes ---

  /** Gives the class loaders of those that called */
  private static final class Callers extends SecurityManager
  {
    Class[] all()
    {
      return getClassContext();
    }
  }

  static Class load(String name) throws ClassNotFoundException
  {
    try
      {
        return Class.forName(name, true, Thread.currentThread().getContextClassLoader());
      }
    catch (ClassNotFoundException e)
      {
        // Programs with class loaders of their own (NetBeans)
        Class[] callers = new Callers().all();
        ClassLoader last = null;
        for (int i = 0; callers != null && i < callers.length; i++)
          {
            ClassLoader loader = callers[i].getClassLoader();
            if (loader == null || loader == last)
              continue;
            last = loader;
            try
              {
                return Class.forName(name, true, loader);
              }
            catch (ClassNotFoundException x)
              {
              }
          }
        throw e;
      }
  }

  private static final Object make(String name)
  {
    try
      {
        return load(name).newInstance();
      }
    catch (ClassNotFoundException e)
      {
      }
    catch (InstantiationException e)
      {
      }
    catch (IllegalAccessException e)
      {
      }
    return null;
  }

  /**
   * The names in a property with a list of them: those of the environment and
   * of the file jndiprovider.properties of the provider
   */
  private static StringTokenizer names(String property, Hashtable env, Context ctx, String last)
  {
    Object given = env == null ? null : env.get(property);
    StringBuffer all = new StringBuffer(given instanceof String ? (String) given : "");
    if (ctx != null)
      {
        String name = ctx.getClass().getName();
        InputStream in = null;
        // (JAmiga's own have none)
        if (! name.startsWith("de.jamiga."))
          in = ctx.getClass().getResourceAsStream("jndiprovider.properties");
        if (in != null)
          try
            {
              Properties p = new Properties();
              p.load(in);
              in.close();
              all.append(':').append(p.getProperty(property, ""));
            }
          catch (IOException e)
            {
            }
      }
    if (last != null)
      all.append(':').append(last);
    return new StringTokenizer(all.toString(), ":");
  }

  // --- contexts ---

  public static Context getInitialContext(Hashtable env) throws NamingException
  {
    InitialContextFactory factory;
    InitialContextFactoryBuilder builder = contextBuilder;
    if (builder != null)
      factory = builder.createInitialContextFactory(env);
    else
      {
        String name = env == null ? null : (String) env.get(Context.INITIAL_CONTEXT_FACTORY);
        if (name == null)
          throw new NoInitialContextException("Need to specify class name in environment or system property, "
                                              + "or as an applet parameter, or in an application resource file:  "
                                              + Context.INITIAL_CONTEXT_FACTORY);
        try
          {
            factory = (InitialContextFactory) load(name).newInstance();
          }
        catch (Exception e)
          {
            NoInitialContextException x = new NoInitialContextException("Cannot instantiate class: " + name);
            x.setRootCause(e);
            throw x;
          }
      }
    return factory.getInitialContext(env);
  }

  public static Context getURLContext(String scheme, Hashtable environment) throws NamingException
  {
    Object o = urlObject(scheme, null, null, null, environment);
    return o instanceof Context ? (Context) o : null;
  }

  /** What the provider for the scheme of a URL makes of it (null: its context) */
  private static Object urlObject(String scheme, Object info, Name name, Context ctx, Hashtable env)
    throws NamingException
  {
    String end = "." + scheme + "." + scheme + "URLContextFactory";
    StringTokenizer t = names(Context.URL_PKG_PREFIXES, env, ctx, "com.sun.jndi.url");
    while (t.hasMoreTokens())
      {
        Object factory = make(t.nextToken() + end);
        if (! (factory instanceof ObjectFactory))
          continue;
        try
          {
            return ((ObjectFactory) factory).getObjectInstance(info, name, ctx, env);
          }
        catch (NamingException e)
          {
            throw e;
          }
        catch (Exception e)
          {
            NamingException x = new NamingException();
            x.setRootCause(e);
            throw x;
          }
      }
    return null;
  }

  public static Context getContinuationContext(CannotProceedException cpe) throws NamingException
  {
    Hashtable env = cpe.getEnvironment();
    env = env == null ? new Hashtable(7) : (Hashtable) env.clone();
    env.put(CPE, cpe);
    Object o;
    try
      {
        o = getObjectInstance(cpe.getResolvedObj(), cpe.getAltName(), cpe.getAltNameCtx(), env);
      }
    catch (NamingException e)
      {
        throw e;
      }
    catch (Exception e)
      {
        NamingException x = new NamingException();
        x.setRootCause(e);
        throw x;
      }
    if (o instanceof Context)
      return (Context) o;
    cpe.fillInStackTrace();
    throw cpe;
  }

  // --- objects ---

  public static Object getObjectInstance(Object refInfo, Name name, Context nameCtx, Hashtable environment)
    throws Exception
  {
    return object(refInfo, name, nameCtx, environment, null, false);
  }

  /** Also for DirectoryManager, whose factories get the attributes, too */
  static Object object(Object info, Name name, Context ctx, Hashtable env, Attributes attrs, boolean directory)
    throws Exception
  {
    ObjectFactoryBuilder builder = objectBuilder;
    if (builder != null)
      return ask(builder.createObjectFactory(info, env), info, name, ctx, env, attrs, directory);

    Reference ref = info instanceof Reference ? (Reference) info
      : info instanceof Referenceable ? ((Referenceable) info).getReference() : null;
    if (ref != null)
      {
        if (ref.getFactoryClassName() != null)
          {
            Object factory;
            try
              {
                factory = load(ref.getFactoryClassName()).newInstance();
              }
            catch (ClassNotFoundException e)
              {
                return info;
              }
            return ask((ObjectFactory) factory, ref, name, ctx, env, attrs, directory);
          }
        for (Enumeration e = ref.getAll(); e.hasMoreElements();)
          {
            RefAddr a = (RefAddr) e.nextElement();
            if (! (a instanceof StringRefAddr) || ! "URL".equalsIgnoreCase(a.getType()))
              continue;
            String url = (String) a.getContent();
            int colon = url == null ? -1 : url.indexOf(':'), slash = url == null ? -1 : url.indexOf('/');
            if (colon <= 0 || slash >= 0 && slash < colon)
              continue;
            Object o = urlObject(url.substring(0, colon), url, name, ctx, env);
            if (o != null)
              return o;
          }
      }
    StringTokenizer t = names(Context.OBJECT_FACTORIES, env, ctx, null);
    while (t.hasMoreTokens())
      {
        Object factory = make(t.nextToken());
        Object o = null;
        if (directory && factory instanceof DirObjectFactory)
          o = ((DirObjectFactory) factory).getObjectInstance(info, name, ctx, env, attrs);
        else if (factory instanceof ObjectFactory)
          o = ((ObjectFactory) factory).getObjectInstance(info, name, ctx, env);
        if (o != null)
          return o;
      }
    return info;
  }

  private static Object ask(ObjectFactory factory, Object info, Name name, Context ctx, Hashtable env,
                            Attributes attrs, boolean directory) throws Exception
  {
    if (directory && factory instanceof DirObjectFactory)
      return ((DirObjectFactory) factory).getObjectInstance(info, name, ctx, env, attrs);
    return factory.getObjectInstance(info, name, ctx, env);
  }

  public static Object getStateToBind(Object obj, Name name, Context nameCtx, Hashtable environment)
    throws NamingException
  {
    StringTokenizer t = names(Context.STATE_FACTORIES, environment, nameCtx, null);
    while (t.hasMoreTokens())
      {
        Object factory = make(t.nextToken());
        Object o = factory instanceof StateFactory
          ? ((StateFactory) factory).getStateToBind(obj, name, nameCtx, environment) : null;
        if (o != null)
          return o;
      }
    return obj;
  }

  /** For DirectoryManager */
  static DirStateFactory.Result state(Object obj, Name name, Context ctx, Hashtable env, Attributes attrs)
    throws NamingException
  {
    StringTokenizer t = names(Context.STATE_FACTORIES, env, ctx, null);
    while (t.hasMoreTokens())
      {
        Object factory = make(t.nextToken());
        if (factory instanceof DirStateFactory)
          {
            DirStateFactory.Result r = ((DirStateFactory) factory).getStateToBind(obj, name, ctx, env, attrs);
            if (r != null)
              return r;
          }
        else if (factory instanceof StateFactory)
          {
            Object o = ((StateFactory) factory).getStateToBind(obj, name, ctx, env);
            if (o != null)
              return new DirStateFactory.Result(o, attrs);
          }
      }
    return new DirStateFactory.Result(obj, attrs);
  }
}

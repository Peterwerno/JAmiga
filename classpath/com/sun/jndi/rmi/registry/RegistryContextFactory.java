/*
 * RegistryContextFactory.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package com.sun.jndi.rmi.registry;

import java.util.Hashtable;
import javax.naming.ConfigurationException;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NamingException;
import javax.naming.RefAddr;
import javax.naming.Reference;
import javax.naming.spi.InitialContextFactory;
import javax.naming.spi.ObjectFactory;

/** javax.naming for the names in an RMI registry. */
public class RegistryContextFactory implements ObjectFactory, InitialContextFactory {
    public static final String ADDRESS_TYPE = "URL";

    public Context getInitialContext(Hashtable env) throws NamingException {
        String url = env == null ? null : (String)env.get(Context.PROVIDER_URL);
        return RegistryContext.context(url == null ? "rmi:" : url, env);
    }

    public Object getObjectInstance(Object ref, Name name, Context context, Hashtable env) throws NamingException {
        if(!(ref instanceof Reference) || !getClass().getName().equals(((Reference)ref).getFactoryClassName())) return null;
        RefAddr a = ((Reference)ref).get(ADDRESS_TYPE);
        if(a == null) throw new ConfigurationException("Reference contains no valid addresses");
        return new RmiUrls(env).lookup((String)a.getContent());
    }
}

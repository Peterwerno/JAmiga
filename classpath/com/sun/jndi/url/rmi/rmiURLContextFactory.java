/*
 * rmiURLContextFactory.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package com.sun.jndi.url.rmi;

import com.sun.jndi.rmi.registry.RmiUrls;
import java.util.Hashtable;
import javax.naming.ConfigurationException;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NamingException;
import javax.naming.spi.ObjectFactory;

/** For names such as rmi://host/name in an InitialContext. */
public class rmiURLContextFactory implements ObjectFactory {
    public Object getObjectInstance(Object url, Name name, Context context, Hashtable env) throws NamingException {
        Context c = new RmiUrls(env);
        if(url == null) return c;
        if(url instanceof String) return c.lookup((String)url);
        if(!(url instanceof String[])) throw new IllegalArgumentException("rmiURLContextFactory.getObjectInstance: argument must be an RMI URL String or an array of them");
        String[] urls = (String[])url;
        if(urls.length == 0) throw new ConfigurationException("rmiURLContextFactory: empty URL array");
        for(int i = 0; ; i++) {
            try {
                return c.lookup(urls[i]);
            }
            catch(NamingException e) {
                if(i == urls.length - 1) throw e;
            }
        }
    }
}

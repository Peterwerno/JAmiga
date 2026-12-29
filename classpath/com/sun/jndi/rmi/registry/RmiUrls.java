/*
 * RmiUrls.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package com.sun.jndi.rmi.registry;

import java.util.Hashtable;
import javax.naming.CompositeName;
import javax.naming.Context;
import javax.naming.InvalidNameException;
import javax.naming.Name;
import javax.naming.NameParser;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.OperationNotSupportedException;

/** Names that are URLs: rmi://host:port/name. */
public class RmiUrls implements Context {
    static final class Url {
        String host;
        int port = -1;
        String name = "";

        Url(String url) throws NamingException {
            if(!url.startsWith("rmi:")) throw new IllegalArgumentException("rmiURLContext: name is not an RMI URL: " + url);
            int i = 4, end = url.length();
            if(url.startsWith("//", i)) {
                i += 2;
                int slash = url.indexOf('/', i);
                if(slash < 0) slash = end;
                String place = url.substring(i, slash);
                int colon = place.indexOf(':', place.startsWith("[") ? place.indexOf(']') + 1 : 0);
                if(colon >= 0) {
                    try {
                        if(colon + 1 < place.length()) port = Integer.parseInt(place.substring(colon + 1));
                    }
                    catch(NumberFormatException e) {
                        throw new InvalidNameException("invalid port: " + url);
                    }
                    place = place.substring(0, colon);
                }
                if(place.length() > 0) host = place;
                i = slash;
            }
            if(i < end && url.charAt(i) == '/') i++;
            if(i < end) name = url.substring(i);
        }
    }

    private final Hashtable env;

    public RmiUrls(Hashtable env) {
        this.env = env == null ? new Hashtable(5) : (Hashtable)env.clone();
    }

    private RegistryContext context(Url u) throws NamingException {
        return new RegistryContext(u.host, u.port, env);
    }

    /** The name in the registry */
    private static Name name(Url u) throws NamingException {
        return u.name.length() == 0 ? new CompositeName() : new CompositeName().add(u.name);
    }

    /** A name of several parts starts with the URL */
    private static Name name(Url u, Name name) throws NamingException {
        return name(u).addAll(name.getSuffix(1));
    }

    public Object lookup(String name) throws NamingException {
        Url u = new Url(name);
        return context(u).lookup(name(u));
    }

    public Object lookup(Name name) throws NamingException {
        if(name.size() == 1) return lookup(name.get(0));
        Url u = new Url(name.get(0));
        return context(u).lookup(name(u, name));
    }

    public void bind(String name, Object obj) throws NamingException {
        Url u = new Url(name);
        context(u).bind(name(u), obj);
    }

    public void bind(Name name, Object obj) throws NamingException {
        Url u = new Url(name.get(0));
        context(u).bind(name(u, name), obj);
    }

    public void rebind(String name, Object obj) throws NamingException {
        Url u = new Url(name);
        context(u).rebind(name(u), obj);
    }

    public void rebind(Name name, Object obj) throws NamingException {
        Url u = new Url(name.get(0));
        context(u).rebind(name(u, name), obj);
    }

    public void unbind(String name) throws NamingException {
        Url u = new Url(name);
        context(u).unbind(name(u));
    }

    public void unbind(Name name) throws NamingException {
        Url u = new Url(name.get(0));
        context(u).unbind(name(u, name));
    }

    public void rename(String old, String name) throws NamingException {
        Url a = new Url(old), b = new Url(name);
        if(a.port != b.port || !(a.host == null ? b.host == null : a.host.equalsIgnoreCase(b.host)))
            throw new OperationNotSupportedException("Renaming using different URL prefixes not supported : " + old + " " + name);
        context(a).rename(name(a), name(b));
    }

    public void rename(Name old, Name name) throws NamingException {
        rename(old.get(0), name.get(0));
    }

    public NamingEnumeration list(String name) throws NamingException {
        Url u = new Url(name);
        return context(u).list(name(u));
    }

    public NamingEnumeration list(Name name) throws NamingException {
        Url u = new Url(name.get(0));
        return context(u).list(name(u, name));
    }

    public NamingEnumeration listBindings(String name) throws NamingException {
        Url u = new Url(name);
        return context(u).listBindings(name(u));
    }

    public NamingEnumeration listBindings(Name name) throws NamingException {
        Url u = new Url(name.get(0));
        return context(u).listBindings(name(u, name));
    }

    public void destroySubcontext(String name) throws NamingException {
        throw new OperationNotSupportedException();
    }

    public void destroySubcontext(Name name) throws NamingException {
        throw new OperationNotSupportedException();
    }

    public Context createSubcontext(String name) throws NamingException {
        throw new OperationNotSupportedException();
    }

    public Context createSubcontext(Name name) throws NamingException {
        throw new OperationNotSupportedException();
    }

    public Object lookupLink(String name) throws NamingException {
        return lookup(name);
    }

    public Object lookupLink(Name name) throws NamingException {
        return lookup(name);
    }

    public NameParser getNameParser(String name) throws NamingException {
        return context(new Url(name)).getNameParser("");
    }

    public NameParser getNameParser(Name name) throws NamingException {
        return getNameParser(name.get(0));
    }

    public String composeName(String name, String prefix) throws NamingException {
        if(prefix.length() == 0) return name;
        if(name.length() == 0) return prefix;
        return prefix + "/" + name;
    }

    public Name composeName(Name name, Name prefix) throws NamingException {
        return ((Name)prefix.clone()).addAll(name);
    }

    public Object addToEnvironment(String name, Object value) throws NamingException {
        return env.put(name, value);
    }

    public Object removeFromEnvironment(String name) throws NamingException {
        return env.remove(name);
    }

    public Hashtable getEnvironment() throws NamingException {
        return (Hashtable)env.clone();
    }

    public String getNameInNamespace() {
        return "";
    }

    public void close() {
    }
}

/*
 * RegistryContext.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package com.sun.jndi.rmi.registry;

import java.rmi.AccessException;
import java.rmi.AlreadyBoundException;
import java.rmi.ConnectException;
import java.rmi.NoSuchObjectException;
import java.rmi.NotBoundException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.registry.LocateRegistry;
import java.rmi.registry.Registry;
import java.util.Hashtable;
import java.util.NoSuchElementException;
import java.util.Properties;
import javax.naming.Binding;
import javax.naming.CommunicationException;
import javax.naming.CompositeName;
import javax.naming.CompoundName;
import javax.naming.ConfigurationException;
import javax.naming.Context;
import javax.naming.InvalidNameException;
import javax.naming.Name;
import javax.naming.NameAlreadyBoundException;
import javax.naming.NameClassPair;
import javax.naming.NameNotFoundException;
import javax.naming.NameParser;
import javax.naming.NamingEnumeration;
import javax.naming.NamingException;
import javax.naming.NoPermissionException;
import javax.naming.OperationNotSupportedException;
import javax.naming.Reference;
import javax.naming.Referenceable;
import javax.naming.ServiceUnavailableException;
import javax.naming.StringRefAddr;
import javax.naming.spi.NamingManager;

/** The names of an RMI registry. There are no contexts below it. */
public class RegistryContext implements Context, Referenceable {
    private final String host;
    private final int port;
    private final Registry registry;
    private final Hashtable env;

    RegistryContext(String host, int port, Hashtable env) throws NamingException {
        this.host = host;
        this.port = port > 0 ? port : -1;
        this.env = env == null ? new Hashtable(5) : (Hashtable)env.clone();
        try {
            registry = LocateRegistry.getRegistry(host, port);
        }
        catch(RemoteException e) {
            throw wrapped(e, null);
        }
    }

    /** The context of a URL without a name */
    static RegistryContext context(String url, Hashtable env) throws NamingException {
        RmiUrls.Url u = new RmiUrls.Url(url);
        if(u.name.length() > 0) throw new ConfigurationException("Invalid RMI URL: " + url);
        return new RegistryContext(u.host, u.port, env);
    }

    private static NamingException wrapped(Exception e, Name name) {
        NamingException n;
        if(e instanceof NotBoundException) n = new NameNotFoundException(name.get(0));
        else if(e instanceof AlreadyBoundException) n = new NameAlreadyBoundException(name.get(0));
        else if(e instanceof ConnectException) n = new ServiceUnavailableException();
        else if(e instanceof AccessException) n = new NoPermissionException();
        else if(e instanceof NoSuchObjectException) n = new CommunicationException();
        else if(e instanceof java.rmi.UnknownHostException) n = new ConfigurationException();
        else n = new CommunicationException();
        n.setRootCause(e);
        return n;
    }

    /** The first part of a name is that in the registry */
    private String first(Name name) throws NamingException {
        if(name.isEmpty()) throw new InvalidNameException("RegistryContext: Cannot bind empty name");
        return name.get(0);
    }

    private Object decode(Remote r, Name name) throws NamingException {
        try {
            Object obj = r instanceof RemoteReference ? (Object)((RemoteReference)r).getReference() : r;
            Reference ref = obj instanceof Reference ? (Reference)obj : obj instanceof Referenceable ? ((Referenceable)obj).getReference() : null;
            // A registry must not be able to start programs from anywhere
            if(ref != null && ref.getFactoryClassLocation() != null && !Boolean.getBoolean("com.sun.jndi.rmi.object.trustURLCodebase"))
                throw new ConfigurationException("The object factory is untrusted. Set the system property 'com.sun.jndi.rmi.object.trustURLCodebase' to 'true'.");
            return NamingManager.getObjectInstance(obj, name, this, env);
        }
        catch(NamingException e) {
            throw e;
        }
        catch(RemoteException e) {
            throw wrapped(e, name);
        }
        catch(Exception e) {
            NamingException n = new NamingException();
            n.setRootCause(e);
            throw n;
        }
    }

    private Remote encode(Object obj, Name name) throws NamingException, RemoteException {
        obj = NamingManager.getStateToBind(obj, name, this, env);
        if(obj instanceof Remote) return (Remote)obj;
        if(obj instanceof Reference) return new ReferenceWrapper((Reference)obj);
        if(obj instanceof Referenceable) return new ReferenceWrapper(((Referenceable)obj).getReference());
        throw new IllegalArgumentException("RegistryContext: object to bind must be Remote, Reference, or Referenceable");
    }

    public Object lookup(Name name) throws NamingException {
        if(name.isEmpty()) return new RegistryContext(host, port, env);
        Remote obj;
        try {
            obj = registry.lookup(name.get(0));
        }
        catch(NotBoundException e) {
            throw new NameNotFoundException(name.get(0));
        }
        catch(RemoteException e) {
            throw wrapped(e, name);
        }
        return decode(obj, name.getPrefix(1));
    }

    public void bind(Name name, Object obj) throws NamingException {
        try {
            registry.bind(first(name), encode(obj, name));
        }
        catch(AlreadyBoundException e) {
            throw wrapped(e, name);
        }
        catch(RemoteException e) {
            throw wrapped(e, name);
        }
    }

    public void rebind(Name name, Object obj) throws NamingException {
        try {
            registry.rebind(first(name), encode(obj, name));
        }
        catch(RemoteException e) {
            throw wrapped(e, name);
        }
    }

    public void unbind(Name name) throws NamingException {
        try {
            registry.unbind(first(name));
        }
        catch(NotBoundException e) {
            // As javax.naming wants it
        }
        catch(RemoteException e) {
            throw wrapped(e, name);
        }
    }

    /** The registry cannot do it in one step */
    public void rename(Name old, Name name) throws NamingException {
        bind(name, lookup(old));
        unbind(old);
    }

    private final class Names implements NamingEnumeration {
        private final String[] names;
        private final boolean objects;
        private int next;

        Names(String[] names, boolean objects) {
            this.names = names;
            this.objects = objects;
        }

        public boolean hasMore() {
            return next < names.length;
        }

        public Object next() throws NamingException {
            if(!hasMore()) throw new NoSuchElementException();
            String s = names[next++];
            String quoted = new CompositeName().add(s).toString();
            if(!objects) return new NameClassPair(quoted, "java.lang.Object");
            return new Binding(quoted, lookup(new CompositeName().add(s)));
        }

        public boolean hasMoreElements() {
            return hasMore();
        }

        public Object nextElement() {
            try {
                return next();
            }
            catch(NamingException e) {
                throw new NoSuchElementException("javax.naming.NamingException was thrown");
            }
        }

        public void close() {
            next = names.length;
        }
    }

    private NamingEnumeration names(Name name, boolean objects) throws NamingException {
        if(!name.isEmpty()) throw new InvalidNameException("RegistryContext: can only list \"\"");
        try {
            return new Names(registry.list(), objects);
        }
        catch(RemoteException e) {
            throw wrapped(e, name);
        }
    }

    public NamingEnumeration list(Name name) throws NamingException {
        return names(name, false);
    }

    public NamingEnumeration listBindings(Name name) throws NamingException {
        return names(name, true);
    }

    public void destroySubcontext(Name name) throws NamingException {
        throw new OperationNotSupportedException();
    }

    public Context createSubcontext(Name name) throws NamingException {
        throw new OperationNotSupportedException();
    }

    public Object lookupLink(Name name) throws NamingException {
        return lookup(name);
    }

    public NameParser getNameParser(Name name) throws NamingException {
        return new NameParser() {
            /** One part, whatever is in it */
            public Name parse(String name) throws NamingException {
                return new CompoundName(name, new Properties());
            }
        };
    }

    public Name composeName(Name name, Name prefix) throws NamingException {
        return ((Name)prefix.clone()).addAll(name);
    }

    public String composeName(String name, String prefix) throws NamingException {
        return composeName(new CompositeName(name), new CompositeName(prefix)).toString();
    }

    public Object lookup(String name) throws NamingException {
        return lookup(new CompositeName(name));
    }

    public void bind(String name, Object obj) throws NamingException {
        bind(new CompositeName(name), obj);
    }

    public void rebind(String name, Object obj) throws NamingException {
        rebind(new CompositeName(name), obj);
    }

    public void unbind(String name) throws NamingException {
        unbind(new CompositeName(name));
    }

    public void rename(String old, String name) throws NamingException {
        rename(new CompositeName(old), new CompositeName(name));
    }

    public NamingEnumeration list(String name) throws NamingException {
        return list(new CompositeName(name));
    }

    public NamingEnumeration listBindings(String name) throws NamingException {
        return listBindings(new CompositeName(name));
    }

    public void destroySubcontext(String name) throws NamingException {
        destroySubcontext(new CompositeName(name));
    }

    public Context createSubcontext(String name) throws NamingException {
        return createSubcontext(new CompositeName(name));
    }

    public Object lookupLink(String name) throws NamingException {
        return lookup(name);
    }

    public NameParser getNameParser(String name) throws NamingException {
        return getNameParser(new CompositeName(name));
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

    public void close() {
    }

    public String getNameInNamespace() {
        return "";
    }

    public Reference getReference() throws NamingException {
        StringBuffer url = new StringBuffer("rmi://");
        if(host != null) url.append(host);
        if(port > 0) url.append(':').append(port);
        return new Reference(getClass().getName(), new StringRefAddr(RegistryContextFactory.ADDRESS_TYPE, url.toString()),
            RegistryContextFactory.class.getName(), null);
    }
}

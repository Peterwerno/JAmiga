/*
 * Loader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.lang.ref.WeakReference;
import java.lang.reflect.Modifier;
import java.lang.reflect.Proxy;
import java.net.MalformedURLException;
import java.net.URL;
import java.net.URLClassLoader;
import java.rmi.server.RMIClassLoaderSpi;
import java.util.StringTokenizer;
import java.util.WeakHashMap;
import java.util.HashMap;

/**
 * Finds the classes of objects that come from another VM: with the loader of
 * the program, and if there is a security manager also at the place that the
 * other VM tells (its property java.rmi.server.codebase).
 */
public class Loader extends RMIClassLoaderSpi {
    /** Loader of the thread -> HashMap of places -> WeakReference of the loader */
    private static final WeakHashMap loaders = new WeakHashMap();

    private static String codebase() {
        String s = System.getProperty("java.rmi.server.codebase");
        return s == null || s.trim().length() == 0 ? null : s.trim();
    }

    public Class loadClass(String codebase, String name, ClassLoader defaultLoader) throws MalformedURLException, ClassNotFoundException {
        if(defaultLoader != null) {
            try {
                return Class.forName(name, false, defaultLoader);
            }
            catch(ClassNotFoundException e) {
            }
        }
        ClassLoader thread = Thread.currentThread().getContextClassLoader();
        try {
            return Class.forName(name, false, thread);
        }
        catch(ClassNotFoundException e) {
            if(System.getSecurityManager() == null)
                throw new ClassNotFoundException(name + " (no security manager: RMI class loader disabled)", e.getException());
        }
        return Class.forName(name, false, getClassLoader(codebase));
    }

    public Class loadProxyClass(String codebase, String[] interfaces, ClassLoader defaultLoader) throws MalformedURLException, ClassNotFoundException {
        Class[] c = new Class[interfaces.length];
        ClassLoader loader = null;
        boolean hidden = false;
        for(int i = 0; i < c.length; i++) {
            c[i] = loadClass(codebase, interfaces[i], defaultLoader);
            // The proxy goes to the loader of an interface that is not public,
            // or to one that knows the classes of the program
            ClassLoader l = c[i].getClassLoader();
            if(!Modifier.isPublic(c[i].getModifiers())) {
                loader = l;
                hidden = true;
            }
            else if(!hidden && l != null && (loader == null || isParent(loader, l))) loader = l;
        }
        try {
            return Proxy.getProxyClass(loader, c);
        }
        catch(IllegalArgumentException e) {
            throw new ClassNotFoundException("error creating dynamic proxy class", e);
        }
    }

    private static boolean isParent(ClassLoader parent, ClassLoader l) {
        for(; l != null; l = l.getParent()) if(l == parent) return true;
        return false;
    }

    public ClassLoader getClassLoader(String codebase) throws MalformedURLException {
        ClassLoader thread = Thread.currentThread().getContextClassLoader();
        if(System.getSecurityManager() == null) return thread;
        if(codebase == null || "true".equals(System.getProperty("java.rmi.server.useCodebaseOnly"))) codebase = codebase();
        if(codebase == null) return thread;
        StringTokenizer t = new StringTokenizer(codebase);
        URL[] urls = new URL[t.countTokens()];
        for(int i = 0; i < urls.length; i++) urls[i] = new URL(t.nextToken());
        synchronized(loaders) {
            HashMap map = (HashMap)loaders.get(thread);
            if(map == null) loaders.put(thread, map = new HashMap());
            WeakReference r = (WeakReference)map.get(codebase);
            ClassLoader l = r == null ? null : (ClassLoader)r.get();
            if(l == null) map.put(codebase, new WeakReference(l = new URLClassLoader(urls, thread)));
            return l;
        }
    }

    public String getClassAnnotation(Class c) {
        while(c.isArray()) c = c.getComponentType();
        if(c.isPrimitive()) return null;
        ClassLoader l = c.getClassLoader();
        if(l instanceof URLClassLoader && !isParent(l, ClassLoader.getSystemClassLoader())) {
            URL[] urls = ((URLClassLoader)l).getURLs();
            StringBuffer s = new StringBuffer();
            for(int i = 0; i < urls.length; i++) s.append(i == 0 ? "" : " ").append(urls[i].toExternalForm());
            if(s.length() > 0) return s.toString();
        }
        return codebase();
    }
}

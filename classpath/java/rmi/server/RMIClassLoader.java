/*
 * RMIClassLoader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import java.net.MalformedURLException;
import java.net.URL;

/** Finds classes for objects from other VMs, see de.jamiga.rmi.Loader. */
public class RMIClassLoader {
    private static final RMIClassLoaderSpi defaultProvider = new de.jamiga.rmi.Loader();
    private static final RMIClassLoaderSpi provider = findProvider();

    private RMIClassLoader() {
    }

    private static RMIClassLoaderSpi findProvider() {
        String name = System.getProperty("java.rmi.server.RMIClassLoaderSpi");
        if(name == null || name.equals("default")) return defaultProvider;
        try {
            return (RMIClassLoaderSpi)Class.forName(name, false, ClassLoader.getSystemClassLoader()).newInstance();
        }
        catch(ClassNotFoundException e) {
            throw new NoClassDefFoundError(name);
        }
        catch(IllegalAccessException e) {
            throw new IllegalAccessError(name);
        }
        catch(InstantiationException e) {
            throw new InstantiationError(name);
        }
        catch(ClassCastException e) {
            throw (Error)new LinkageError("provider class not assignable to RMIClassLoaderSpi").initCause(e);
        }
    }

    /** @deprecated */
    public static Class loadClass(String name) throws MalformedURLException, ClassNotFoundException {
        return loadClass((String)null, name);
    }

    public static Class loadClass(URL codebase, String name) throws MalformedURLException, ClassNotFoundException {
        return provider.loadClass(codebase == null ? null : codebase.toString(), name, null);
    }

    public static Class loadClass(String codebase, String name) throws MalformedURLException, ClassNotFoundException {
        return provider.loadClass(codebase, name, null);
    }

    public static Class loadClass(String codebase, String name, ClassLoader defaultLoader) throws MalformedURLException, ClassNotFoundException {
        return provider.loadClass(codebase, name, defaultLoader);
    }

    public static Class loadProxyClass(String codebase, String[] interfaces, ClassLoader defaultLoader) throws ClassNotFoundException, MalformedURLException {
        return provider.loadProxyClass(codebase, interfaces, defaultLoader);
    }

    public static ClassLoader getClassLoader(String codebase) throws MalformedURLException, SecurityException {
        return provider.getClassLoader(codebase);
    }

    public static String getClassAnnotation(Class cl) {
        return provider.getClassAnnotation(cl);
    }

    public static RMIClassLoaderSpi getDefaultProviderInstance() {
        SecurityManager sm = System.getSecurityManager();
        if(sm != null) sm.checkPermission(new RuntimePermission("setFactory"));
        return defaultProvider;
    }

    /** @deprecated of no use since Java 1.2 */
    public static Object getSecurityContext(ClassLoader loader) {
        return null;
    }
}

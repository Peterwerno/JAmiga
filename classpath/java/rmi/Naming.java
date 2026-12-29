/*
 * Naming.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi;

import java.net.MalformedURLException;
import java.net.URI;
import java.net.URISyntaxException;
import java.rmi.registry.LocateRegistry;
import java.rmi.registry.Registry;

/** Finds remote objects by names like rmi://host:port/name or //host/name. */
public final class Naming {
    private final String host;
    private final int port;
    private final String name;

    private Naming(String url) throws MalformedURLException {
        URI u;
        try {
            // "//:port/name": no host, which URI does not like
            int i = url.indexOf("//:");
            u = new URI(i < 0 ? url : url.substring(0, i + 2) + "localhost" + url.substring(i + 2));
        }
        catch(URISyntaxException e) {
            MalformedURLException m = new MalformedURLException("invalid URL String: " + url);
            m.initCause(e);
            throw m;
        }
        if(u.isOpaque()) throw new MalformedURLException("not a hierarchical URL: " + url);
        if(u.getFragment() != null) throw new MalformedURLException("invalid character, '#', in URL name: " + url);
        if(u.getQuery() != null) throw new MalformedURLException("invalid character, '?', in URL name: " + url);
        if(u.getUserInfo() != null) throw new MalformedURLException("invalid character, '@', in URL host: " + url);
        String scheme = u.getScheme();
        if(scheme != null && !scheme.equals("rmi")) throw new MalformedURLException("invalid URL scheme: " + url);
        if(u.getHost() == null && u.getAuthority() != null) throw new MalformedURLException("invalid URL String: " + url);
        String path = u.getPath();
        if(path != null) {
            if(path.startsWith("/")) path = path.substring(1);
            if(path.length() == 0) path = null;
        }
        name = path;
        host = u.getHost();
        port = u.getPort() == -1 ? Registry.REGISTRY_PORT : u.getPort();
    }

    private Registry registry() throws RemoteException {
        return LocateRegistry.getRegistry(host, port);
    }

    public static Remote lookup(String url) throws NotBoundException, MalformedURLException, RemoteException {
        Naming n = new Naming(url);
        if(n.name == null) return n.registry();
        return n.registry().lookup(n.name);
    }

    public static void bind(String url, Remote obj) throws AlreadyBoundException, MalformedURLException, RemoteException {
        Naming n = new Naming(url);
        if(obj == null) throw new NullPointerException("cannot bind to null");
        n.registry().bind(n.name, obj);
    }

    public static void unbind(String url) throws RemoteException, NotBoundException, MalformedURLException {
        Naming n = new Naming(url);
        n.registry().unbind(n.name);
    }

    public static void rebind(String url, Remote obj) throws RemoteException, MalformedURLException {
        Naming n = new Naming(url);
        if(obj == null) throw new NullPointerException("cannot bind to null");
        n.registry().rebind(n.name, obj);
    }

    /** All names of a registry, as //host:port/name */
    public static String[] list(String url) throws RemoteException, MalformedURLException {
        Naming n = new Naming(url);
        String start = "";
        if(n.port > 0 || n.host != null) start += "//" + (n.host == null ? "" : n.host);
        if(n.port > 0) start += ":" + n.port;
        String[] names = n.registry().list();
        for(int i = 0; i < names.length; i++) names[i] = start + "/" + names[i];
        return names;
    }
}

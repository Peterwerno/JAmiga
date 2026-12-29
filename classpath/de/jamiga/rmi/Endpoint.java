/*
 * Endpoint.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMISocketFactory;

/** Where a remote object is: host, port and the factory for the sockets, if there is one. */
final class Endpoint {
    /** null: this computer (see localHost()) */
    private final String host;
    final int port;
    final RMIClientSocketFactory factory;

    Endpoint(String host, int port, RMIClientSocketFactory factory) {
        this.host = host;
        this.port = port;
        this.factory = factory;
    }

    String host() {
        return host == null ? localHost() : host;
    }

    boolean isLocal() {
        return host == null;
    }

    /** The host for a reference that goes through this connection to somebody else */
    String hostFor(Connection connection) {
        if(host != null) return host;
        String name = localHost();
        if(!name.startsWith("127.") || connection == null || hostProperty() != null) return name;
        String here = connection.localAddress();
        return here == null || here.startsWith("127.") || here.equals("0.0.0.0") ? name : here;
    }

    Socket connect() throws IOException {
        RMIClientSocketFactory f = factory;
        if(f == null) f = RMISocketFactory.getSocketFactory();
        if(f == null) f = RMISocketFactory.getDefaultSocketFactory();
        return f.createSocket(host(), port);
    }

    public boolean equals(Object obj) {
        if(!(obj instanceof Endpoint)) return false;
        Endpoint e = (Endpoint)obj;
        return port == e.port && host().equals(e.host()) && (factory == null ? e.factory == null : factory.equals(e.factory));
    }

    public int hashCode() {
        return port;
    }

    public String toString() {
        return "[" + host() + ":" + port + (factory == null ? "" : "," + factory) + "]";
    }

    // ----- this computer -----

    private static String localHost;
    private static long asked;

    /**
     * What the stack says need not be true: AROSTCP without a network card has
     * an address in its list of hosts that nobody can reach. A socket can be
     * bound only to one of the computer's own.
     */
    private static boolean isMine(InetAddress a) {
        if(a.isLoopbackAddress() || a.isAnyLocalAddress()) return false;
        try {
            new ServerSocket(0, 1, a).close();
            return true;
        }
        catch(IOException e) {
            return false;
        }
    }

    private static String hostProperty() {
        String name = System.getProperty("java.rmi.server.hostname");
        return name == null || name.length() == 0 ? null : name;
    }

    /**
     * The name that others find this computer by. The program can set it with
     * the property java.rmi.server.hostname. An Amiga often does not know its
     * own name, then it is the address of its network interface.
     */
    static synchronized String localHost() {
        String name = hostProperty();
        if(name != null) return name;
        long now = System.currentTimeMillis();
        // (127.0.0.1: the network may come up later)
        if(localHost == null || localHost.startsWith("127.") && Math.abs(now - asked) > 30000) {
            asked = now;
            localHost = "127.0.0.1";
            try {
                InetAddress a = InetAddress.getLocalHost();
                if(!isMine(a)) {
                    int i = de.jamiga.io.Net.getLocalAddress();
                    a = InetAddress.getByAddress(new byte[] {(byte)(i >> 24), (byte)(i >> 16), (byte)(i >> 8), (byte)i});
                }
                if(isMine(a)) localHost = a.getHostAddress();
            }
            catch(IOException e) {
            }
        }
        return localHost;
    }
}

/*
 * RMISocketFactory.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import java.io.IOException;
import java.net.ServerSocket;
import java.net.Socket;

/** Makes the sockets for all objects that have no factories of their own. */
public abstract class RMISocketFactory implements RMIClientSocketFactory, RMIServerSocketFactory {
    private static RMISocketFactory factory;
    private static RMISocketFactory defaultFactory;
    private static RMIFailureHandler handler;

    public RMISocketFactory() {
    }

    public abstract Socket createSocket(String host, int port) throws IOException;

    public abstract ServerSocket createServerSocket(int port) throws IOException;

    /** Only once */
    public static synchronized void setSocketFactory(RMISocketFactory fac) throws IOException {
        if(factory != null) throw new IOException("factory already defined");
        SecurityManager sm = System.getSecurityManager();
        if(sm != null) sm.checkSetFactory();
        factory = fac;
    }

    /** null if setSocketFactory() was not called */
    public static synchronized RMISocketFactory getSocketFactory() {
        return factory;
    }

    public static synchronized RMISocketFactory getDefaultSocketFactory() {
        if(defaultFactory == null) defaultFactory = new Plain();
        return defaultFactory;
    }

    public static synchronized void setFailureHandler(RMIFailureHandler fh) {
        SecurityManager sm = System.getSecurityManager();
        if(sm != null) sm.checkSetFactory();
        handler = fh;
    }

    public static synchronized RMIFailureHandler getFailureHandler() {
        return handler;
    }

    private static final class Plain extends RMISocketFactory {
        Plain() {
        }

        public Socket createSocket(String host, int port) throws IOException {
            return new Socket(host, port);
        }

        public ServerSocket createServerSocket(int port) throws IOException {
            return new ServerSocket(port);
        }
    }
}

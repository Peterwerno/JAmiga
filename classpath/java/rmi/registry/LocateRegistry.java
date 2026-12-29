/*
 * LocateRegistry.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.registry;

import de.jamiga.rmi.RegistryImpl;
import java.rmi.RemoteException;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMIServerSocketFactory;

/** Finds a registry, or makes one in this VM. */
public final class LocateRegistry {
    private LocateRegistry() {
    }

    public static Registry getRegistry() throws RemoteException {
        return getRegistry(null, Registry.REGISTRY_PORT);
    }

    public static Registry getRegistry(int port) throws RemoteException {
        return getRegistry(null, port);
    }

    public static Registry getRegistry(String host) throws RemoteException {
        return getRegistry(host, Registry.REGISTRY_PORT);
    }

    public static Registry getRegistry(String host, int port) throws RemoteException {
        return getRegistry(host, port, null);
    }

    public static Registry getRegistry(String host, int port, RMIClientSocketFactory csf) throws RemoteException {
        return RegistryImpl.stub(host, port, csf);
    }

    public static Registry createRegistry(int port) throws RemoteException {
        return new RegistryImpl(port, null, null);
    }

    public static Registry createRegistry(int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf) throws RemoteException {
        return new RegistryImpl(port, csf, ssf);
    }
}

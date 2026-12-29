/*
 * PortableRemoteObject.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.rmi;

import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.server.RemoteObject;
import java.rmi.server.UnicastRemoteObject;

/** Remote objects without a word about the protocol. In JAmiga it is always that of RMI: there is no CORBA. */
public class PortableRemoteObject {
    protected PortableRemoteObject() throws RemoteException {
        exportObject((Remote)this);
    }

    public static void exportObject(Remote obj) throws RemoteException {
        if(obj == null) throw new NullPointerException("invalid argument");
        UnicastRemoteObject.exportObject(obj, 0);
    }

    public static Remote toStub(Remote obj) throws NoSuchObjectException {
        if(obj == null) throw new NullPointerException("invalid argument");
        return RemoteObject.toStub(obj);
    }

    public static void unexportObject(Remote obj) throws NoSuchObjectException {
        if(obj == null) throw new NullPointerException("invalid argument");
        UnicastRemoteObject.unexportObject(obj, true);
    }

    public static Object narrow(Object from, Class to) throws ClassCastException {
        if(from == null) return null;
        if(to == null) throw new NullPointerException("invalid argument");
        if(to.isInstance(from)) return from;
        throw new ClassCastException(from.getClass().getName());
    }

    /** With CORBA it says how the stub is to be connected; a stub of RMI always is */
    public static void connect(Remote target, Remote source) throws RemoteException {
        if(target == null || source == null) throw new NullPointerException("invalid argument");
    }
}

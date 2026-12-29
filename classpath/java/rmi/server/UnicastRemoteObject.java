/*
 * UnicastRemoteObject.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import de.jamiga.rmi.Exports;
import de.jamiga.rmi.UnicastServerRef;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;

/** A remote object that can be called as soon as it is there. */
public class UnicastRemoteObject extends RemoteServer {
    private static final long serialVersionUID = 4974527148936298033L;

    private int port;
    private RMIClientSocketFactory csf;
    private RMIServerSocketFactory ssf;

    protected UnicastRemoteObject() throws RemoteException {
        this(0);
    }

    protected UnicastRemoteObject(int port) throws RemoteException {
        this(port, null, null);
    }

    protected UnicastRemoteObject(int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf) throws RemoteException {
        this.port = port;
        this.csf = csf;
        this.ssf = ssf;
        exportAgain();
    }

    private void exportAgain() throws RemoteException {
        UnicastServerRef.export(this, port, csf, ssf, false);
        ref = UnicastServerRef.of(this);
    }

    private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
        in.defaultReadObject();
        exportAgain();
    }

    public Object clone() throws CloneNotSupportedException {
        try {
            UnicastRemoteObject copy = (UnicastRemoteObject)super.clone();
            copy.exportAgain();
            return copy;
        }
        catch(RemoteException e) {
            throw new ServerCloneException("Clone failed", e);
        }
    }

    /** Needs a stub made by rmic; the others do without */
    public static RemoteStub exportObject(Remote obj) throws RemoteException {
        return (RemoteStub)export(obj, 0, null, null, true);
    }

    public static Remote exportObject(Remote obj, int port) throws RemoteException {
        return export(obj, port, null, null, false);
    }

    public static Remote exportObject(Remote obj, int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf) throws RemoteException {
        return export(obj, port, csf, ssf, false);
    }

    private static Remote export(Remote obj, int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf, boolean stubClass) throws RemoteException {
        Remote stub = UnicastServerRef.export(obj, port, csf, ssf, stubClass);
        if(obj instanceof UnicastRemoteObject) ((UnicastRemoteObject)obj).ref = UnicastServerRef.of(obj);
        return stub;
    }

    /** With force also while it is being called */
    public static boolean unexportObject(Remote obj, boolean force) throws NoSuchObjectException {
        return Exports.unexport(obj, force);
    }
}

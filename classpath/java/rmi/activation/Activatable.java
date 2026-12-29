/*
 * Activatable.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.activation;

import de.jamiga.rmi.ActivatableRef;
import de.jamiga.rmi.Exports;
import de.jamiga.rmi.UnicastServerRef;
import java.rmi.MarshalledObject;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMIServerSocketFactory;
import java.rmi.server.RemoteServer;

/** A remote object that is made when somebody calls it (see the command rmid). */
public abstract class Activatable extends RemoteServer {
    private static final long serialVersionUID = -3120617863591563455L;

    private ActivationID id;

    protected Activatable(String location, MarshalledObject data, boolean restart, int port) throws ActivationException, RemoteException {
        id = exportObject(this, location, data, restart, port);
    }

    protected Activatable(String location, MarshalledObject data, boolean restart, int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf)
            throws ActivationException, RemoteException {
        id = exportObject(this, location, data, restart, port, csf, ssf);
    }

    protected Activatable(ActivationID id, int port) throws RemoteException {
        this.id = id;
        exportObject(this, id, port);
    }

    protected Activatable(ActivationID id, int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf) throws RemoteException {
        this.id = id;
        exportObject(this, id, port, csf, ssf);
    }

    protected ActivationID getID() {
        return id;
    }

    /** Tells rmid about an object that need not be there yet */
    public static Remote register(ActivationDesc desc) throws UnknownGroupException, ActivationException, RemoteException {
        return ActivatableRef.stub(desc, ActivationGroup.getSystem().registerObject(desc));
    }

    public static boolean inactive(ActivationID id) throws UnknownObjectException, ActivationException, RemoteException {
        return ActivationGroup.currentGroup().inactiveObject(id);
    }

    public static void unregister(ActivationID id) throws UnknownObjectException, ActivationException, RemoteException {
        ActivationGroup.getSystem().unregisterObject(id);
    }

    public static ActivationID exportObject(Remote obj, String location, MarshalledObject data, boolean restart, int port)
            throws ActivationException, RemoteException {
        return exportObject(obj, location, data, restart, port, null, null);
    }

    public static ActivationID exportObject(Remote obj, String location, MarshalledObject data, boolean restart, int port,
            RMIClientSocketFactory csf, RMIServerSocketFactory ssf) throws ActivationException, RemoteException {
        ActivationDesc desc = new ActivationDesc(obj.getClass().getName(), location, data, restart);
        ActivationSystem system = ActivationGroup.getSystem();
        ActivationID id = system.registerObject(desc);
        try {
            exportObject(obj, id, port, csf, ssf);
        }
        catch(RemoteException e) {
            try {
                system.unregisterObject(id);
            }
            catch(Exception x) {
            }
            throw e;
        }
        ActivationGroup.currentGroup().activeObject(id, obj);
        return id;
    }

    public static Remote exportObject(Remote obj, ActivationID id, int port) throws RemoteException {
        return exportObject(obj, id, port, null, null);
    }

    public static Remote exportObject(Remote obj, ActivationID id, int port, RMIClientSocketFactory csf, RMIServerSocketFactory ssf) throws RemoteException {
        Remote stub = ActivatableRef.export(obj, id, port, csf, ssf);
        if(obj instanceof Activatable) ((Activatable)obj).ref = UnicastServerRef.of(obj);
        return stub;
    }

    public static boolean unexportObject(Remote obj, boolean force) throws NoSuchObjectException {
        return Exports.unexport(obj, force);
    }
}

/*
 * UnicastServerRef.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.server.ObjID;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMIServerSocketFactory;
import java.rmi.server.RemoteStub;
import java.rmi.server.ServerNotActiveException;
import java.rmi.server.ServerRef;

/** The reference in the remote object itself. */
public class UnicastServerRef extends UnicastRef implements ServerRef {
    private static final long serialVersionUID = 1;

    public UnicastServerRef() {
    }

    UnicastServerRef(Endpoint endpoint, ObjID id) {
        super(endpoint, id);
    }

    /**
     * Makes an object callable from other VMs.
     *
     * @param port 0 = any
     * @param stubClass the stub must be a RemoteStub, which rmic has made
     * @return the stub
     */
    public static Remote export(Remote obj, int port, RMIClientSocketFactory client, RMIServerSocketFactory server, boolean stubClass) throws RemoteException {
        return Target.export(obj, new ObjID(), port, client, server, stubClass, false, null).stub;
    }

    /** The reference for the field "ref" of an object that was exported */
    public static UnicastServerRef of(Remote obj) {
        Target t = Target.find(obj);
        return t == null ? null : new UnicastServerRef(t.endpoint, t.id);
    }

    public RemoteStub exportObject(Remote obj, Object data) throws RemoteException {
        return (RemoteStub)export(obj, 0, null, null, true);
    }

    public String getClientHost() throws ServerNotActiveException {
        return Listener.clientHost();
    }

    /** An object that is written as it is gets exported again when it is read */
    public String getRefClass(ObjectOutput out) {
        return endpoint != null && endpoint.factory != null ? "UnicastServerRef2" : "UnicastServerRef";
    }

    public void writeExternal(ObjectOutput out) throws IOException {
    }

    public void readExternal(ObjectInput in) throws IOException, ClassNotFoundException {
        endpoint = new Endpoint(null, 0, null);
        id = new ObjID();
    }
}

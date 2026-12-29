/*
 * ActivationID.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.activation;

import java.io.IOException;
import java.io.InvalidObjectException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.lang.reflect.Proxy;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.UnmarshalException;
import java.rmi.server.RemoteObject;
import java.rmi.server.RemoteObjectInvocationHandler;
import java.rmi.server.RemoteRef;
import java.rmi.server.UID;

/** The name of an activatable object: it knows who can activate it. */
public class ActivationID implements Serializable {
    private static final long serialVersionUID = -4608673054848209235L;

    private transient Activator activator;
    private transient UID uid = new UID();

    public ActivationID(Activator activator) {
        this.activator = activator;
    }

    public Remote activate(boolean force) throws ActivationException, UnknownObjectException, RemoteException {
        try {
            return (Remote)activator.activate(this, force).get();
        }
        catch(RemoteException e) {
            throw e;
        }
        catch(IOException e) {
            throw new UnmarshalException("activation failed", e);
        }
        catch(ClassNotFoundException e) {
            throw new UnmarshalException("activation failed", e);
        }
    }

    public int hashCode() {
        return uid.hashCode();
    }

    public boolean equals(Object obj) {
        if(!(obj instanceof ActivationID)) return false;
        ActivationID id = (ActivationID)obj;
        return uid.equals(id.uid) && activator.equals(id.activator);
    }

    private void writeObject(ObjectOutputStream out) throws IOException, ClassNotFoundException {
        out.writeObject(uid);
        Object a = activator;
        if(a != null && Proxy.isProxyClass(a.getClass())) a = Proxy.getInvocationHandler(a);
        if(!(a instanceof RemoteObject)) throw new InvalidObjectException("unexpected activator type");
        RemoteRef ref = ((RemoteObject)a).getRef();
        out.writeUTF(ref.getRefClass(out));
        ref.writeExternal(out);
    }

    private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
        uid = (UID)in.readObject();
        RemoteRef ref = de.jamiga.rmi.ActivatableRef.newRef(in.readUTF());
        ref.readExternal(in);
        activator = (Activator)Proxy.newProxyInstance(null, new Class[] {Activator.class}, new RemoteObjectInvocationHandler(ref));
    }
}

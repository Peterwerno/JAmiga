/*
 * RemoteObject.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Proxy;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;

/** The base of stubs and of remote objects: two are equal if they mean the same object. */
public abstract class RemoteObject implements Remote, Serializable {
    private static final long serialVersionUID = -3215090123894869218L;

    protected transient RemoteRef ref;

    protected RemoteObject() {
    }

    protected RemoteObject(RemoteRef newref) {
        ref = newref;
    }

    public RemoteRef getRef() {
        return ref;
    }

    public static Remote toStub(Remote obj) throws NoSuchObjectException {
        if(obj instanceof RemoteStub) return obj;
        if(obj != null && Proxy.isProxyClass(obj.getClass())) {
            InvocationHandler h = Proxy.getInvocationHandler(obj);
            if(h instanceof RemoteObjectInvocationHandler) return obj;
        }
        return de.jamiga.rmi.Exports.stub(obj);
    }

    public int hashCode() {
        return ref == null ? super.hashCode() : ref.remoteHashCode();
    }

    public boolean equals(Object obj) {
        if(obj instanceof RemoteObject) {
            if(ref == null) return obj == this;
            return ref.remoteEquals(((RemoteObject)obj).ref);
        }
        return obj != null && obj.equals(this);
    }

    public String toString() {
        String name = getClass().getName();
        name = name.substring(name.lastIndexOf('.') + 1);
        return ref == null ? name : name + "[" + ref.remoteToString() + "]";
    }

    private void writeObject(ObjectOutputStream out) throws IOException, ClassNotFoundException {
        if(ref == null) throw new java.rmi.MarshalException("Invalid remote object");
        String name = ref.getRefClass(out);
        if(name == null || name.length() == 0) {
            out.writeUTF("");
            out.writeObject(ref);
        }
        else {
            out.writeUTF(name);
            ref.writeExternal(out);
        }
    }

    private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
        String name = in.readUTF();
        if(name.length() == 0) {
            ref = (RemoteRef)in.readObject();
            return;
        }
        // All Javas write only the last part of the name
        try {
            ref = (RemoteRef)Class.forName("de.jamiga.rmi." + name).newInstance();
        }
        catch(InstantiationException e) {
            throw new ClassNotFoundException(name, e);
        }
        catch(IllegalAccessException e) {
            throw new ClassNotFoundException(name, e);
        }
        ref.readExternal(in);
    }
}

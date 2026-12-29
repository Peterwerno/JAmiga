/*
 * ActivatableRef.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;
import java.rmi.ConnectException;
import java.rmi.ConnectIOException;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.StubNotFoundException;
import java.rmi.UnknownHostException;
import java.rmi.activation.ActivateFailedException;
import java.rmi.activation.ActivationDesc;
import java.rmi.activation.ActivationException;
import java.rmi.activation.ActivationID;
import java.rmi.activation.UnknownObjectException;
import java.rmi.server.Operation;
import java.rmi.server.RMIClassLoader;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMIServerSocketFactory;
import java.rmi.server.RemoteCall;
import java.rmi.server.RemoteObject;
import java.rmi.server.RemoteRef;

/** The reference in the stub of an activatable object: if the object is not there, rmid has to make it. */
public class ActivatableRef implements RemoteRef {
    private static final long serialVersionUID = 1;

    private ActivationID id;
    /** null: not known yet */
    private RemoteRef ref;

    /** (for readExternal()) */
    public ActivatableRef() {
    }

    ActivatableRef(ActivationID id, RemoteRef ref) {
        this.id = id;
        this.ref = ref;
    }

    /** The reference class of this name; all Javas write only the last part */
    public static RemoteRef newRef(String name) throws ClassNotFoundException {
        try {
            return (RemoteRef)Class.forName("de.jamiga.rmi." + name).newInstance();
        }
        catch(InstantiationException e) {
            throw new ClassNotFoundException(name, e);
        }
        catch(IllegalAccessException e) {
            throw new ClassNotFoundException(name, e);
        }
    }

    /** A stub for an object that is not there yet */
    public static Remote stub(ActivationDesc desc, ActivationID id) throws StubNotFoundException {
        try {
            return Target.stub(RMIClassLoader.loadClass(desc.getLocation(), desc.getClassName()), new ActivatableRef(id, null), false);
        }
        catch(ClassNotFoundException e) {
            throw new StubNotFoundException("class implements no remote interfaces", e);
        }
        catch(java.net.MalformedURLException e) {
            throw new StubNotFoundException("bad URL", e);
        }
    }

    public static Remote export(Remote obj, ActivationID id, int port, RMIClientSocketFactory client, RMIServerSocketFactory server) throws RemoteException {
        return Target.export(obj, new java.rmi.server.ObjID(), port, client, server, false, false, id).stub;
    }

    private static RemoteRef refOf(Object stub) {
        if(Proxy.isProxyClass(stub.getClass())) stub = Proxy.getInvocationHandler(stub);
        return ((RemoteObject)stub).getRef();
    }

    private RemoteRef activate(boolean force) throws RemoteException {
        try {
            RemoteRef r = refOf(id.activate(force));
            if(!(r instanceof ActivatableRef)) throw new ActivateFailedException("unexpected remote stub type: " + r.getClass().getName());
            ref = ((ActivatableRef)r).ref;
            return ref;
        }
        catch(ConnectException e) {
            throw new ConnectException("activation failed", e);
        }
        catch(RemoteException e) {
            throw new ConnectIOException("activation failed", e);
        }
        catch(UnknownObjectException e) {
            throw new NoSuchObjectException("object not registered");
        }
        catch(ActivationException e) {
            throw new ActivateFailedException("activation failed", e);
        }
    }

    public Object invoke(Remote obj, Method method, Object[] args, long hash) throws Exception {
        boolean force = false;
        RemoteRef r;
        synchronized(this) {
            r = ref;
            if(r == null) {
                r = activate(false);
                force = true;
            }
        }
        for(int tries = 3; ; tries--) {
            Exception failed;
            // What says that the call did not get to the object
            try {
                return r.invoke(obj, method, args, hash);
            }
            catch(NoSuchObjectException e) {
                failed = e;
            }
            catch(ConnectException e) {
                failed = e;
            }
            catch(UnknownHostException e) {
                failed = e;
            }
            catch(ConnectIOException e) {
                failed = e;
            }
            if(tries == 1) throw failed;
            synchronized(this) {
                if(ref != null && !r.remoteEquals(ref)) {
                    // Another thread has activated it
                    r = ref;
                    force = false;
                    continue;
                }
                RemoteRef old = r;
                r = activate(force);
                if(!force && failed instanceof NoSuchObjectException && r.remoteEquals(old)) r = activate(true);
                force = true;
            }
        }
    }

    public RemoteCall newCall(RemoteObject obj, Operation[] operations, int number, long hash) throws RemoteException {
        throw new UnsupportedOperationException("use rmic -v1.2");
    }

    public void invoke(RemoteCall call) throws Exception {
        throw new UnsupportedOperationException("use rmic -v1.2");
    }

    public void done(RemoteCall call) throws RemoteException {
        throw new UnsupportedOperationException("use rmic -v1.2");
    }

    public String getRefClass(ObjectOutput out) {
        return "ActivatableRef";
    }

    public void writeExternal(ObjectOutput out) throws IOException {
        RemoteRef r;
        synchronized(this) {
            r = ref;
        }
        out.writeObject(id);
        if(r == null) out.writeUTF("");
        else {
            out.writeUTF(r.getRefClass(out));
            r.writeExternal(out);
        }
    }

    public void readExternal(ObjectInput in) throws IOException, ClassNotFoundException {
        id = (ActivationID)in.readObject();
        ref = null;
        String name = in.readUTF();
        if(name.length() == 0) return;
        RemoteRef r = newRef(name);
        r.readExternal(in);
        ref = r;
    }

    public boolean remoteEquals(RemoteRef r) {
        return r instanceof ActivatableRef && id.equals(((ActivatableRef)r).id);
    }

    public int remoteHashCode() {
        return id.hashCode();
    }

    public String remoteToString() {
        RemoteRef r = ref;
        return "ActivatableRef [remoteRef: " + (r == null ? "null" : r.remoteToString()) + "]";
    }
}

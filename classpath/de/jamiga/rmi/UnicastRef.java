/*
 * UnicastRef.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.lang.reflect.Method;
import java.rmi.MarshalException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.UnmarshalException;
import java.rmi.server.ObjID;
import java.rmi.server.Operation;
import java.rmi.server.RemoteCall;
import java.rmi.server.RemoteObject;
import java.rmi.server.RemoteRef;

/** The reference in a stub: calls the methods of an object in another VM. */
public class UnicastRef implements RemoteRef {
    private static final long serialVersionUID = 1;

    Endpoint endpoint;
    ObjID id;

    /** (for readExternal()) */
    public UnicastRef() {
    }

    UnicastRef(Endpoint endpoint, ObjID id) {
        this.endpoint = endpoint;
        this.id = id;
    }

    /** The one for this endpoint: with a socket factory it is written in another way */
    static UnicastRef create(Endpoint endpoint, ObjID id) {
        return endpoint.factory == null ? new UnicastRef(endpoint, id) : new UnicastRef2(endpoint, id);
    }

    public Object invoke(Remote obj, Method method, Object[] args, long hash) throws Exception {
        Call call = new Call(Channel.get(endpoint).open(), id, -1, hash);
        try {
            Class[] types = method.getParameterTypes();
            try {
                ObjectOutput out = call.getOutputStream();
                for(int i = 0; i < types.length; i++) Marshal.write(out, types[i], args[i]);
            }
            catch(IOException e) {
                throw new MarshalException("error marshalling arguments", e);
            }
            call.loader = method.getDeclaringClass().getClassLoader();
            call.executeCall();
            Class type = method.getReturnType();
            if(type == Void.TYPE) return null;
            try {
                return Marshal.read(call.getInputStream(), type);
            }
            catch(IOException e) {
                throw new UnmarshalException("error unmarshalling return", e);
            }
            catch(ClassNotFoundException e) {
                throw new UnmarshalException("error unmarshalling return", e);
            }
            finally {
                call.releaseInputStream();
            }
        }
        catch(Exception e) {
            call.failed(e);
            throw e;
        }
        catch(Error e) {
            call.failed(e);
            throw e;
        }
        finally {
            call.done();
        }
    }

    // For the stubs of Java 1.1

    public RemoteCall newCall(RemoteObject obj, Operation[] operations, int number, long hash) throws RemoteException {
        return new Call(Channel.get(endpoint).open(), id, number, hash);
    }

    public void invoke(RemoteCall call) throws Exception {
        try {
            call.executeCall();
        }
        catch(Exception e) {
            ((Call)call).failed(e);
            ((Call)call).done();
            throw e;
        }
    }

    public void done(RemoteCall call) throws RemoteException {
        ((Call)call).done();
    }

    public String getRefClass(ObjectOutput out) {
        return "UnicastRef";
    }

    public void writeExternal(ObjectOutput out) throws IOException {
        write(out, false);
    }

    final void write(ObjectOutput out, boolean factory) throws IOException {
        MarshalOutput m = out instanceof MarshalOutput ? (MarshalOutput)out : null;
        if(factory) out.writeByte(endpoint.factory == null ? 0 : 1);
        out.writeUTF(endpoint.hostFor(m == null ? null : m.connection));
        out.writeInt(endpoint.port);
        if(factory && endpoint.factory != null) out.writeObject(endpoint.factory);
        id.write(out);
        // In a result: it stays alive here until the client has answered
        boolean result = m != null && m.kept != null;
        if(result) m.kept.add(this);
        out.writeBoolean(result);
    }

    public void readExternal(ObjectInput in) throws IOException, ClassNotFoundException {
        read(in, false);
    }

    final void read(ObjectInput in, boolean factory) throws IOException, ClassNotFoundException {
        factory = factory && in.readByte() != 0;
        String host = in.readUTF();
        int port = in.readInt();
        endpoint = new Endpoint(host, port, factory ? (java.rmi.server.RMIClientSocketFactory)in.readObject() : null);
        id = ObjID.read(in);
        boolean ack = in.readBoolean();
        if(in instanceof MarshalInput) ((MarshalInput)in).arrived(this, ack);
        else {
            java.util.ArrayList list = new java.util.ArrayList(1);
            list.add(this);
            References.arrived(list);
        }
    }

    public boolean remoteEquals(RemoteRef ref) {
        return ref instanceof UnicastRef && id.equals(((UnicastRef)ref).id) && endpoint.equals(((UnicastRef)ref).endpoint);
    }

    public int remoteHashCode() {
        return id.hashCode();
    }

    public String remoteToString() {
        String name = getClass().getName();
        return name.substring(name.lastIndexOf('.') + 1) + " [liveRef: [endpoint:" + endpoint
            + (Target.find(id) != null ? "(local)" : "(remote)") + ",objID:" + id + "]]";
    }
}

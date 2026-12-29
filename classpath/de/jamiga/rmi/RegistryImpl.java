/*
 * RegistryImpl.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.rmi.AccessException;
import java.rmi.AlreadyBoundException;
import java.rmi.NotBoundException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.registry.Registry;
import java.rmi.server.ObjID;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMIServerSocketFactory;
import java.rmi.server.RemoteServer;
import java.util.Hashtable;

/** The registry: remote objects by name. Changes are possible only from the same computer. */
public class RegistryImpl extends RemoteServer implements Registry {
    /** Of the calls: all Javas use the ones of Java 1.1 for the registry */
    static final long HASH = 4905912898345647071L;
    static final int BIND = 0, LIST = 1, LOOKUP = 2, REBIND = 3, UNBIND = 4;

    private final Hashtable names = new Hashtable();

    public RegistryImpl(int port, RMIClientSocketFactory client, RMIServerSocketFactory server) throws RemoteException {
        Target t = Target.export(this, new ObjID(ObjID.REGISTRY_ID), port, client, server, false, true, null);
        ref = new UnicastServerRef(t.endpoint, t.id);
    }

    /** A registry that knows one object from the start */
    RegistryImpl(int port, String name, Remote obj) throws RemoteException {
        names.put(name, obj);
        ref = new UnicastServerRef(Target.export(this, new ObjID(ObjID.REGISTRY_ID), port, null, null, false, true, null).endpoint, new ObjID(ObjID.REGISTRY_ID));
    }

    /** The stub for a registry somewhere else */
    public static Registry stub(String host, int port, RMIClientSocketFactory client) {
        Endpoint e = new Endpoint(host == null || host.length() == 0 ? Endpoint.localHost() : host, port > 0 ? port : REGISTRY_PORT, client);
        return new RegistryImpl_Stub(UnicastRef.create(e, new ObjID(ObjID.REGISTRY_ID)));
    }

    private static void check(String name) throws AccessException {
        if(name == null) throw new NullPointerException();
    }

    static void checkAccess(String method) throws AccessException {
        if(!Listener.clientIsLocal()) {
            String host = "?";
            try {
                host = getClientHost();
            }
            catch(java.rmi.server.ServerNotActiveException e) {
            }
            throw new AccessException(method + " disallowed; origin " + host + " is non-local host");
        }
    }

    public Remote lookup(String name) throws RemoteException, NotBoundException {
        check(name);
        Remote obj = (Remote)names.get(name);
        if(obj == null) throw new NotBoundException(name);
        return obj;
    }

    public void bind(String name, Remote obj) throws RemoteException, AlreadyBoundException {
        checkAccess("Registry.bind");
        check(name);
        synchronized(names) {
            if(names.containsKey(name)) throw new AlreadyBoundException(name);
            names.put(name, obj);
        }
    }

    public void rebind(String name, Remote obj) throws RemoteException {
        checkAccess("Registry.rebind");
        check(name);
        names.put(name, obj);
    }

    public void unbind(String name) throws RemoteException, NotBoundException {
        checkAccess("Registry.unbind");
        check(name);
        if(names.remove(name) == null) throw new NotBoundException(name);
    }

    public String[] list() throws RemoteException {
        synchronized(names) {
            return (String[])names.keySet().toArray(new String[names.size()]);
        }
    }

    /** Answers a call */
    void dispatch(Call call, int number, long hash) throws Exception {
        if(hash != HASH) throw new java.rmi.server.SkeletonMismatchException("interface hash mismatch");
        String name = null;
        Remote obj = null;
        try {
            ObjectInput in = call.getInputStream();
            if(number != LIST) name = (String)in.readObject();
            if(number == BIND || number == REBIND) obj = (Remote)in.readObject();
            call.complete = true;
        }
        catch(Exception e) {
            throw new java.rmi.UnmarshalException("error unmarshalling arguments", e);
        }
        finally {
            call.releaseInputStream();
        }
        Object result = null;
        switch(number) {
            case BIND: bind(name, obj); break;
            case LIST: result = list(); break;
            case LOOKUP: result = lookup(name); break;
            case REBIND: rebind(name, obj); break;
            case UNBIND: unbind(name); break;
            default: throw new java.rmi.UnmarshalException("invalid method number");
        }
        ObjectOutput out = call.getResultStream(true);
        if(result != null) out.writeObject(result);
    }

    /** The command rmiregistry: java de.jamiga.rmi.RegistryImpl [port] */
    public static void main(String[] args) {
        int port = REGISTRY_PORT;
        try {
            if(args.length > 0) port = Integer.parseInt(args[0]);
        }
        catch(NumberFormatException e) {
            port = -1;
        }
        if(args.length > 1 || port <= 0 || port > 65535) {
            System.err.println("Usage: rmiregistry [port]");
            System.exit(10);
        }
        try {
            Registry r = new RegistryImpl(port, null, null);
            synchronized(r) {
                for(;;) r.wait();
            }
        }
        catch(RemoteException e) {
            System.err.println("rmiregistry: " + e.getMessage());
            System.exit(10);
        }
        catch(InterruptedException e) {
        }
    }
}

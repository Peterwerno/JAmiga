/*
 * RegistryImpl_Stub.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.rmi.AlreadyBoundException;
import java.rmi.NotBoundException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.UnexpectedException;
import java.rmi.UnmarshalException;
import java.rmi.registry.Registry;
import java.rmi.server.RemoteRef;
import java.rmi.server.RemoteStub;

/** Calls a registry. */
public final class RegistryImpl_Stub extends RemoteStub implements Registry {
    private static final long serialVersionUID = 2;

    public RegistryImpl_Stub(RemoteRef ref) {
        super(ref);
    }

    private Object call(int number, String name, Remote obj) throws Exception {
        UnicastRef r = (UnicastRef)ref;
        Call call = (Call)r.newCall(this, null, number, RegistryImpl.HASH);
        try {
            ObjectOutput out = call.getOutputStream();
            if(number != RegistryImpl.LIST) out.writeObject(name);
            if(number == RegistryImpl.BIND || number == RegistryImpl.REBIND) out.writeObject(obj);
        }
        catch(java.io.IOException e) {
            call.failed(e);
            call.done();
            throw new java.rmi.MarshalException("error marshalling arguments", e);
        }
        r.invoke(call);
        try {
            if(number != RegistryImpl.LIST && number != RegistryImpl.LOOKUP) return null;
            ObjectInput in = call.getInputStream();
            return in.readObject();
        }
        catch(Exception e) {
            call.failed(e);
            throw new UnmarshalException("error unmarshalling return", e);
        }
        finally {
            call.releaseInputStream();
            call.done();
        }
    }

    private static RemoteException other(Exception e) {
        if(e instanceof RuntimeException) throw (RuntimeException)e;
        if(e instanceof RemoteException) return (RemoteException)e;
        return new UnexpectedException("undeclared checked exception", e);
    }

    public Remote lookup(String name) throws RemoteException, NotBoundException {
        try {
            return (Remote)call(RegistryImpl.LOOKUP, name, null);
        }
        catch(NotBoundException e) {
            throw e;
        }
        catch(Exception e) {
            throw other(e);
        }
    }

    public void bind(String name, Remote obj) throws RemoteException, AlreadyBoundException {
        try {
            call(RegistryImpl.BIND, name, obj);
        }
        catch(AlreadyBoundException e) {
            throw e;
        }
        catch(Exception e) {
            throw other(e);
        }
    }

    public void rebind(String name, Remote obj) throws RemoteException {
        try {
            call(RegistryImpl.REBIND, name, obj);
        }
        catch(Exception e) {
            throw other(e);
        }
    }

    public void unbind(String name) throws RemoteException, NotBoundException {
        try {
            call(RegistryImpl.UNBIND, name, null);
        }
        catch(NotBoundException e) {
            throw e;
        }
        catch(Exception e) {
            throw other(e);
        }
    }

    public String[] list() throws RemoteException {
        try {
            return (String[])call(RegistryImpl.LIST, null, null);
        }
        catch(Exception e) {
            throw other(e);
        }
    }
}

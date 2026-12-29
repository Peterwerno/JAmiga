/*
 * ActivationGroupImpl.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.ObjectInputStream;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.rmi.MarshalledObject;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.activation.Activatable;
import java.rmi.activation.ActivationDesc;
import java.rmi.activation.ActivationException;
import java.rmi.activation.ActivationGroup;
import java.rmi.activation.ActivationGroupDesc;
import java.rmi.activation.ActivationGroupID;
import java.rmi.activation.ActivationID;
import java.rmi.activation.UnknownObjectException;
import java.rmi.server.RMIClassLoader;
import java.rmi.server.RemoteObject;
import java.rmi.server.UnicastRemoteObject;
import java.util.HashMap;

/** The usual activation group. rmid starts this class in a VM of its own. */
public class ActivationGroupImpl extends ActivationGroup {
    private static final long serialVersionUID = 1;

    /** An object, or one that is being made */
    private static final class Entry {
        Remote obj;
        MarshalledObject stub;
    }

    /** ActivationID -> Entry */
    private transient HashMap active = new HashMap();
    private transient boolean ended;

    public ActivationGroupImpl(ActivationGroupID id, MarshalledObject data) throws RemoteException {
        super(id);
    }

    private Entry entry(ActivationID id) throws ActivationException {
        synchronized(active) {
            if(ended) throw new ActivationException("group is inactive");
            Entry e = (Entry)active.get(id);
            if(e == null) active.put(id, e = new Entry());
            return e;
        }
    }

    private static MarshalledObject stub(Remote obj) throws ActivationException {
        try {
            return new MarshalledObject(RemoteObject.toStub(obj));
        }
        catch(java.io.IOException e) {
            throw new ActivationException("failed to marshal remote stub", e);
        }
    }

    public MarshalledObject newInstance(ActivationID id, ActivationDesc desc) throws RemoteException, ActivationException {
        Entry e = entry(id);
        synchronized(e) {
            if(e.stub != null) return e.stub;
            String name = desc.getClassName();
            boolean ok = false;
            try {
                final Class c = RMIClassLoader.loadClass(desc.getLocation(), name);
                if(!Remote.class.isAssignableFrom(c)) throw new ActivationException("class not Remote: " + name, new ClassCastException(name));
                Constructor k = c.getDeclaredConstructor(new Class[] {ActivationID.class, MarshalledObject.class});
                k.setAccessible(true);
                Thread t = Thread.currentThread();
                ClassLoader old = t.getContextClassLoader();
                if(c.getClassLoader() != null) t.setContextClassLoader(c.getClassLoader());
                try {
                    e.obj = (Remote)k.newInstance(new Object[] {id, desc.getData()});
                }
                finally {
                    t.setContextClassLoader(old);
                }
                e.stub = stub(e.obj);
                ok = true;
                return e.stub;
            }
            catch(InvocationTargetException x) {
                throw new ActivationException("exception in object constructor", x.getTargetException());
            }
            catch(NoSuchMethodException x) {
                throw new ActivationException("Activatable object must provide an activation constructor", x);
            }
            catch(ActivationException x) {
                throw x;
            }
            catch(Exception x) {
                throw new ActivationException("cannot make " + name, x);
            }
            finally {
                if(!ok) remove(id);
            }
        }
    }

    public void activeObject(ActivationID id, Remote obj) throws ActivationException, UnknownObjectException, RemoteException {
        Entry e = entry(id);
        synchronized(e) {
            if(e.stub == null) {
                e.obj = obj;
                e.stub = stub(obj);
            }
        }
        super.activeObject(id, e.stub);
    }

    public boolean inactiveObject(ActivationID id) throws ActivationException, UnknownObjectException, RemoteException {
        Entry e;
        synchronized(active) {
            e = (Entry)active.get(id);
        }
        if(e == null) throw new UnknownObjectException("object not active");
        synchronized(e) {
            try {
                if(!Activatable.unexportObject(e.obj, false)) return false;
            }
            catch(NoSuchObjectException x) {
                // The program has done that
            }
            super.inactiveObject(id);
            remove(id);
        }
        synchronized(active) {
            if(!active.isEmpty() || ended) return true;
            ended = true;
        }
        // Nothing to do any more: the VM ends if nothing else runs in it
        try {
            super.inactiveGroup();
        }
        catch(ActivationException x) {
        }
        catch(RemoteException x) {
        }
        UnicastRemoteObject.unexportObject(this, true);
        return true;
    }

    private void remove(ActivationID id) {
        synchronized(active) {
            active.remove(id);
        }
    }

    private static ActivationGroup group;

    /** Started by rmid, which writes what is to be done to the input */
    public static void main(String[] args) throws Exception {
        ObjectInputStream in = new ObjectInputStream(System.in);
        ActivationGroupID id = (ActivationGroupID)in.readObject();
        ActivationGroupDesc desc = (ActivationGroupDesc)in.readObject();
        long incarnation = in.readLong();
        group = ActivationGroup.createGroup(id, desc, incarnation);
    }
}

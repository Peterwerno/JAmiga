/*
 * Target.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.lang.ref.WeakReference;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.StubNotFoundException;
import java.rmi.activation.ActivationID;
import java.rmi.dgc.VMID;
import java.rmi.server.ExportException;
import java.rmi.server.ObjID;
import java.rmi.server.RMIClientSocketFactory;
import java.rmi.server.RMIServerSocketFactory;
import java.rmi.server.RemoteObjectInvocationHandler;
import java.rmi.server.RemoteRef;
import java.rmi.server.RemoteStub;
import java.rmi.server.Skeleton;
import java.rmi.server.Unreferenced;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;

/**
 * An object of this VM that others can call. As long as nobody else has a
 * reference to it, it does not keep the object from the garbage collector.
 */
final class Target {
    /** ObjID -> Target; the lock for all tables here */
    private static final HashMap byId = new HashMap();
    /** Key -> Target */
    private static final HashMap byObject = new HashMap();

    /** A weak reference that is found by its object, not by equals() */
    private static final class Key extends WeakReference {
        private final int hash;
        final Target target;

        Key(Object obj, Target target) {
            super(obj, target == null ? null : Reaper.queue);
            // (JAmiga's garbage collector would take the plain number for a
            // reference to the object: it is the address)
            hash = ~System.identityHashCode(obj);
            this.target = target;
        }

        public int hashCode() {
            return hash;
        }

        public boolean equals(Object o) {
            if(this == o) return true;
            Object mine = get();
            return mine != null && o instanceof Key && ((Key)o).get() == mine;
        }
    }

    /** What a VM has told about its references to the object */
    private static final class Client {
        long sequence;
        long end;
        boolean gone;
    }

    final ObjID id;
    final Endpoint endpoint;
    Remote stub;
    private Key key;
    private final Listener listener;
    /** Skeleton of Java 1.1, if there is one */
    Skeleton skeleton;
    private final boolean permanent;
    /** The object itself while others have references to it */
    private Remote pin;
    /** VMID -> Client */
    private final HashMap clients = new HashMap();
    private int calls;
    private boolean removed;
    final ClassLoader threadLoader;
    /** Long -> Method, once the first call has come */
    private HashMap methods;

    private Target(ObjID id, Endpoint endpoint, Listener listener, boolean permanent) {
        this.id = id;
        this.endpoint = endpoint;
        this.listener = listener;
        this.permanent = permanent;
        threadLoader = Thread.currentThread().getContextClassLoader();
    }

    static Target find(Remote obj) {
        synchronized(byId) {
            return (Target)byObject.get(new Key(obj, null));
        }
    }

    static Target find(ObjID id) {
        synchronized(byId) {
            return (Target)byId.get(id);
        }
    }

    /**
     * Makes an object callable.
     *
     * @param permanent for the registry: others need not hold it, and the VM may end
     * @param activation null, or its name for rmid
     */
    static Target export(Remote obj, ObjID id, int port, RMIClientSocketFactory client, RMIServerSocketFactory server, boolean stubClass, boolean permanent, ActivationID activation) throws RemoteException {
        synchronized(byId) {
            if(find(obj) != null) throw new ExportException("object already exported");
            if(byId.containsKey(id)) throw new ExportException("internal error: ObjID already in use");
        }
        if(port < 0 || port > 65535) throw new IllegalArgumentException("Port out of range: " + port);
        Listener listener = Listener.get(port, server);
        try {
            Target t = new Target(id, new Endpoint(null, listener.port(), client), listener, permanent);
            RemoteRef ref = UnicastRef.create(t.endpoint, id);
            if(permanent) t.stub = new RegistryImpl_Stub(ref);
            else {
                if(activation != null) ref = new ActivatableRef(activation, ref);
                t.stub = stub(obj.getClass(), ref, stubClass);
                if(t.stub instanceof RemoteStub) t.skeleton = skeleton(obj.getClass());
            }
            synchronized(byId) {
                if(find(obj) != null) throw new ExportException("object already exported");
                t.key = new Key(obj, t);
                if(permanent) t.pin = obj;
                byId.put(id, t);
                byObject.put(t.key, t);
            }
            listener.add(permanent);
            listener.release();
            listener = null;
            Reaper.watch();
            return t;
        }
        finally {
            if(listener != null) listener.release();
        }
    }

    static boolean any() {
        synchronized(byId) {
            return !byId.isEmpty();
        }
    }

    // ----- stubs -----

    /** The class that says "implements" with a remote interface: rmic makes the stub for this one */
    static Class remoteClass(Class c) {
        for(; c != null; c = c.getSuperclass()) {
            Class[] i = c.getInterfaces();
            for(int k = 0; k < i.length; k++) if(Remote.class.isAssignableFrom(i[k])) return c;
        }
        return null;
    }

    private static Class helper(Class c, String end) {
        try {
            Class h = Class.forName(c.getName() + end, false, c.getClassLoader());
            // (a class of this name of the superclass' loader is another one's)
            return h;
        }
        catch(ClassNotFoundException e) {
            return null;
        }
    }

    private static Skeleton skeleton(Class c) throws StubNotFoundException {
        Class s = helper(remoteClass(c), "_Skel");
        try {
            return s == null ? null : (Skeleton)s.newInstance();
        }
        catch(Exception e) {
            throw new StubNotFoundException("Can't create instance of skeleton class: " + s.getName(), e);
        }
    }

    /** A stub for objects of the class c */
    static Remote stub(Class c, RemoteRef ref, boolean stubClass) throws StubNotFoundException {
        Class remote = remoteClass(c);
        if(remote == null) throw new StubNotFoundException("object does not implement a remote interface: " + c.getName());
        Class stubs = stubClass || !"true".equals(System.getProperty("java.rmi.server.ignoreStubClasses")) ? helper(remote, "_Stub") : null;
        if(stubs == null) {
            if(stubClass) throw new StubNotFoundException("Stub class not found: " + remote.getName() + "_Stub (made by rmic)");
            return proxy(c, ref);
        }
        try {
            Constructor k = null;
            try {
                k = stubs.getConstructor(new Class[] {RemoteRef.class});
            }
            catch(NoSuchMethodException e) {
                // Java 1.1
            }
            if(k != null) return (RemoteStub)k.newInstance(new Object[] {ref});
            RemoteStub stub = (RemoteStub)stubs.newInstance();
            StubRef.set(stub, ref);
            return stub;
        }
        catch(InvocationTargetException e) {
            throw new StubNotFoundException("Exception creating instance of stub class: " + stubs.getName(), (Exception)e);
        }
        catch(Exception e) {
            throw new StubNotFoundException("Can't create instance of stub class: " + stubs.getName(), e);
        }
    }

    /** RemoteStub.setRef() is protected */
    private static final class StubRef extends RemoteStub {
        static void set(RemoteStub stub, RemoteRef ref) {
            setRef(stub, ref);
        }
    }

    /** A stub without rmic: a proxy, as since Java 5 */
    private static Remote proxy(Class c, RemoteRef ref) throws StubNotFoundException {
        ArrayList list = new ArrayList();
        addInterfaces(c, list);
        Class[] interfaces = (Class[])list.toArray(new Class[list.size()]);
        try {
            for(int i = 0; i < interfaces.length; i++) checkMethods(interfaces[i]);
            return (Remote)Proxy.newProxyInstance(c.getClassLoader(), interfaces, new RemoteObjectInvocationHandler(ref));
        }
        catch(IllegalArgumentException e) {
            throw new StubNotFoundException("unable to create proxy", e);
        }
    }

    private static void addInterfaces(Class c, ArrayList list) {
        if(c.getSuperclass() != null) addInterfaces(c.getSuperclass(), list);
        Class[] i = c.getInterfaces();
        for(int k = 0; k < i.length; k++) if(Remote.class.isAssignableFrom(i[k]) && !list.contains(i[k])) list.add(i[k]);
    }

    private static void checkMethods(Class c) {
        Method[] m = c.getMethods();
        for(int i = 0; i < m.length; i++) {
            Class[] e = m[i].getExceptionTypes();
            boolean ok = false;
            for(int k = 0; k < e.length; k++) ok |= e[k].isAssignableFrom(RemoteException.class);
            if(!ok) throw new IllegalArgumentException("illegal remote method encountered: " + m[i]);
        }
    }

    /** The method for the number in a call, null: there is none */
    synchronized Method method(Remote obj, long hash) {
        if(methods == null) {
            methods = new HashMap();
            ArrayList list = new ArrayList();
            addInterfaces(obj.getClass(), list);
            for(int i = 0; i < list.size(); i++) {
                Method[] m = ((Class)list.get(i)).getMethods();
                for(int k = 0; k < m.length; k++) {
                    // (the class or its interface may not be public)
                    m[k].setAccessible(true);
                    methods.put(new Long(Marshal.hash(m[k])), m[k]);
                }
            }
        }
        return (Method)methods.get(new Long(hash));
    }

    // ----- calls -----

    /** The object for a call that starts, null: it is gone */
    Remote enter(Listener from) {
        synchronized(byId) {
            if(removed || from != listener) return null;
            Remote obj = (Remote)key.get();
            if(obj != null) {
                calls++;
                listener.calls(1);
            }
            return obj;
        }
    }

    void leave() {
        synchronized(byId) {
            calls--;
        }
        listener.calls(-1);
    }

    static boolean unexport(Remote obj, boolean force) throws NoSuchObjectException {
        Target t;
        synchronized(byId) {
            t = find(obj);
            if(t == null) throw new NoSuchObjectException("object not exported");
            if(t.calls > 0 && !force) return false;
            t.remove();
        }
        t.listener.remove(t.permanent);
        return true;
    }

    private void remove() {
        removed = true;
        byId.remove(id);
        byObject.remove(key);
        clients.clear();
        pin = null;
    }

    /** The garbage collector has found the object */
    static void collected(Object reference) {
        Target t = ((Key)reference).target;
        synchronized(byId) {
            if(t.removed) return;
            t.remove();
        }
        t.listener.remove(t.permanent);
    }

    static boolean isKey(Object reference) {
        return reference instanceof Key;
    }

    // ----- references of other VMs -----

    /** A VM has a reference and keeps it until "end", or longer if it says so again */
    static void dirty(ObjID[] ids, long sequence, VMID vm, long end) {
        synchronized(byId) {
            for(int i = 0; i < ids.length; i++) {
                Target t = (Target)byId.get(ids[i]);
                if(t == null || t.permanent) continue;
                Client c = (Client)t.clients.get(vm);
                if(c == null) t.clients.put(vm, c = new Client());
                else if(sequence < c.sequence) continue;
                c.sequence = sequence;
                c.end = end;
                c.gone = false;
                t.pin = (Remote)t.key.get();
            }
        }
    }

    /** ... and has none any more */
    static void clean(ObjID[] ids, long sequence, VMID vm, boolean strong) {
        for(int i = 0; i < ids.length; i++) {
            Remote obj = null;
            synchronized(byId) {
                Target t = (Target)byId.get(ids[i]);
                if(t == null || t.permanent) continue;
                Client c = (Client)t.clients.get(vm);
                if(c == null ? !strong : sequence < c.sequence) continue;
                boolean had = c != null && !c.gone;
                if(strong) {
                    // A dirty() that was sent before must not count when it comes later
                    if(c == null) t.clients.put(vm, c = new Client());
                    c.sequence = sequence;
                    c.gone = true;
                    c.end = System.currentTimeMillis() + DGC.LEASE;
                }
                else t.clients.remove(vm);
                if(had) obj = t.unpin();
            }
            tell(obj);
        }
    }

    /** Returns the object if the last reference is gone */
    private Remote unpin() {
        for(Iterator i = clients.values().iterator(); i.hasNext(); ) if(!((Client)i.next()).gone) return null;
        Remote obj = pin;
        pin = null;
        return obj;
    }

    private static void tell(final Remote obj) {
        if(!(obj instanceof Unreferenced)) return;
        Thread t = new Thread("RMI unreferenced") {
            public void run() {
                ((Unreferenced)obj).unreferenced();
            }
        };
        t.setDaemon(true);
        t.start();
    }

    /** VMs that have not said for too long that they are still there */
    static void checkLeases(long now) {
        ArrayList list = new ArrayList();
        synchronized(byId) {
            for(Iterator i = byId.values().iterator(); i.hasNext(); ) {
                Target t = (Target)i.next();
                boolean lost = false;
                for(Iterator k = t.clients.values().iterator(); k.hasNext(); ) {
                    Client c = (Client)k.next();
                    if(c.end >= now) continue;
                    lost |= !c.gone;
                    k.remove();
                }
                if(lost) list.add(t.unpin());
            }
        }
        for(int i = 0; i < list.size(); i++) tell((Remote)list.get(i));
    }
}

/*
 * ActivationGroup.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.activation;

import de.jamiga.rmi.ActivationGroupImpl;
import java.lang.reflect.InvocationTargetException;
import java.rmi.MarshalledObject;
import java.rmi.Naming;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.server.RMIClassLoader;
import java.rmi.server.UnicastRemoteObject;

/** The activatable objects of one VM. rmid starts the VM and asks for the objects. */
public abstract class ActivationGroup extends UnicastRemoteObject implements ActivationInstantiator {
    private static final long serialVersionUID = -7696947875314805420L;

    private ActivationGroupID groupID;
    private ActivationMonitor monitor;
    private long incarnation;

    private static ActivationGroup group;
    private static ActivationGroupID id;
    private static ActivationSystem system;

    protected ActivationGroup(ActivationGroupID groupID) throws RemoteException {
        this.groupID = groupID;
    }

    /** Says that the object can go: false if it is being called just now */
    public boolean inactiveObject(ActivationID id) throws ActivationException, UnknownObjectException, RemoteException {
        monitor().inactiveObject(id);
        return true;
    }

    public abstract void activeObject(ActivationID id, Remote obj) throws ActivationException, UnknownObjectException, RemoteException;

    public static synchronized ActivationGroup createGroup(ActivationGroupID id, ActivationGroupDesc desc, long incarnation) throws ActivationException {
        SecurityManager security = System.getSecurityManager();
        if(security != null) security.checkSetFactory();
        if(group != null) throw new ActivationException("group already exists");
        try {
            String name = desc.getClassName();
            Class c = ActivationGroupImpl.class;
            if(name != null && !name.equals("sun.rmi.server.ActivationGroupImpl")) {
                c = RMIClassLoader.loadClass(desc.getLocation(), name);
                if(!ActivationGroup.class.isAssignableFrom(c)) throw new ActivationException("group not correct class: " + c.getName());
            }
            ActivationGroup g = (ActivationGroup)c.getConstructor(new Class[] {ActivationGroupID.class, MarshalledObject.class})
                .newInstance(new Object[] {id, desc.getData()});
            system = id.getSystem();
            g.incarnation = incarnation;
            g.monitor = system.activeGroup(id, g, incarnation);
            group = g;
            ActivationGroup.id = id;
            return g;
        }
        catch(ActivationException e) {
            throw e;
        }
        catch(InvocationTargetException e) {
            throw new ActivationException("exception in group constructor", e.getTargetException());
        }
        catch(Exception e) {
            throw new ActivationException("exception creating group", e);
        }
    }

    public static synchronized ActivationGroupID currentGroupID() {
        return id;
    }

    static synchronized ActivationGroupID groupID() throws ActivationException {
        if(id == null) throw new ActivationException("nonexistent group");
        return id;
    }

    static synchronized ActivationGroup currentGroup() throws ActivationException {
        if(group == null) throw new ActivationException("group is not active");
        return group;
    }

    public static synchronized void setSystem(ActivationSystem system) throws ActivationException {
        SecurityManager security = System.getSecurityManager();
        if(security != null) security.checkSetFactory();
        if(ActivationGroup.system != null) throw new ActivationException("activation system already set");
        ActivationGroup.system = system;
    }

    /** The rmid of this computer */
    public static synchronized ActivationSystem getSystem() throws ActivationException {
        if(system == null) {
            try {
                int port = Integer.getInteger("java.rmi.activation.port", ActivationSystem.SYSTEM_PORT).intValue();
                system = (ActivationSystem)Naming.lookup("//:" + port + "/java.rmi.activation.ActivationSystem");
            }
            catch(Exception e) {
                throw new ActivationException("unable to obtain ActivationSystem", e);
            }
        }
        return system;
    }

    protected void activeObject(ActivationID id, MarshalledObject obj) throws ActivationException, UnknownObjectException, RemoteException {
        monitor().activeObject(id, obj);
    }

    protected void inactiveGroup() throws UnknownGroupException, RemoteException {
        try {
            if(monitor == null) throw new UnknownGroupException("monitor not received");
            monitor.inactiveGroup(groupID, incarnation);
        }
        finally {
            synchronized(ActivationGroup.class) {
                group = null;
                id = null;
            }
        }
    }

    private ActivationMonitor monitor() throws RemoteException {
        synchronized(ActivationGroup.class) {
            if(monitor != null) return monitor;
        }
        throw new RemoteException("monitor not received");
    }
}

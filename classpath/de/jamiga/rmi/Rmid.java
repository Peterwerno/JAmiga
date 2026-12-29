/*
 * Rmid.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.rmi.MarshalledObject;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.activation.ActivationDesc;
import java.rmi.activation.ActivationException;
import java.rmi.activation.ActivationGroupDesc;
import java.rmi.activation.ActivationGroupID;
import java.rmi.activation.ActivationID;
import java.rmi.activation.ActivationInstantiator;
import java.rmi.activation.ActivationMonitor;
import java.rmi.activation.ActivationSystem;
import java.rmi.activation.Activator;
import java.rmi.activation.UnknownGroupException;
import java.rmi.activation.UnknownObjectException;
import java.rmi.server.ObjID;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.Iterator;
import java.util.Map;
import java.util.Properties;

/**
 * The command rmid: knows the activatable objects and starts a VM for their
 * group when somebody calls one. It keeps them in the file Registered of the
 * drawer log.
 */
public final class Rmid implements ActivationSystem, Activator, ActivationMonitor {
    private static final String NAME = "java.rmi.activation.ActivationSystem";
    /** The numbers of the objects, as in the JDK: references stay valid after a new start */
    private static final int SYSTEM_ID = 4, MONITOR_ID = 5;

    private static final class Group implements Serializable {
        private static final long serialVersionUID = 1;

        ActivationGroupDesc desc;
        /** ActivationID -> ActivationDesc */
        final HashMap objects = new HashMap();
        /** Counts the VMs: a call from one that is not the current one is ignored */
        long incarnation;
        transient ActivationInstantiator vm;
        transient Process process;
        transient boolean starting;
        /** ActivationID -> MarshalledObject, the stubs of those that are active */
        transient HashMap active = new HashMap();

        Group(ActivationGroupDesc desc) {
            this.desc = desc;
        }

        private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
            in.defaultReadObject();
            active = new HashMap();
        }

        synchronized void ended() {
            vm = null;
            active.clear();
            notifyAll();
        }
    }

    /** ActivationGroupID -> Group; the lock for groupOf, too */
    private HashMap groups = new HashMap();
    /** ActivationID -> Group */
    private final HashMap groupOf = new HashMap();

    private final File log;
    private final int port;
    private final String[] options;
    private Remote system, activator, monitor;
    private final RegistryImpl registry;
    private int started;

    private Rmid(int port, File log, String[] options) throws RemoteException, IOException, ClassNotFoundException {
        this.port = port;
        this.log = log;
        this.options = options;
        system = export(SYSTEM_ID, new Part(this));
        activator = export(ObjID.ACTIVATOR_ID, new Maker(this));
        monitor = export(MONITOR_ID, new Watcher(this));
        File f = new File(log, "Registered");
        if(f.exists()) {
            ObjectInputStream in = new ObjectInputStream(new BufferedInputStream(new FileInputStream(f)));
            groups = (HashMap)in.readObject();
            in.close();
            for(Iterator i = groups.values().iterator(); i.hasNext(); ) {
                Group g = (Group)i.next();
                for(Iterator k = g.objects.keySet().iterator(); k.hasNext(); ) groupOf.put(k.next(), g);
            }
        }
        // From now on others find it
        registry = new RegistryImpl(NAME, system, port);
    }

    /**
     * One object can have one number only, so there are three. Only programs
     * on this computer may tell rmid what to start.
     */
    private static final class Part implements ActivationSystem {
        final Rmid rmid;

        Part(Rmid rmid) {
            this.rmid = rmid;
        }

        public ActivationID registerObject(ActivationDesc desc) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.registerObject");
            return rmid.registerObject(desc);
        }

        public void unregisterObject(ActivationID id) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.unregisterObject");
            rmid.unregisterObject(id);
        }

        public ActivationGroupID registerGroup(ActivationGroupDesc desc) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.registerGroup");
            return rmid.registerGroup(desc);
        }

        public ActivationMonitor activeGroup(ActivationGroupID id, ActivationInstantiator group, long incarnation) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.activeGroup");
            return rmid.activeGroup(id, group, incarnation);
        }

        public void unregisterGroup(ActivationGroupID id) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.unregisterGroup");
            rmid.unregisterGroup(id);
        }

        public void shutdown() throws RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.shutdown");
            rmid.shutdown();
        }

        public ActivationDesc setActivationDesc(ActivationID id, ActivationDesc desc) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.setActivationDesc");
            return rmid.setActivationDesc(id, desc);
        }

        public ActivationGroupDesc setActivationGroupDesc(ActivationGroupID id, ActivationGroupDesc desc) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.setActivationGroupDesc");
            return rmid.setActivationGroupDesc(id, desc);
        }

        public ActivationDesc getActivationDesc(ActivationID id) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.getActivationDesc");
            return rmid.getActivationDesc(id);
        }

        public ActivationGroupDesc getActivationGroupDesc(ActivationGroupID id) throws ActivationException, RemoteException {
            RegistryImpl.checkAccess("ActivationSystem.getActivationGroupDesc");
            return rmid.getActivationGroupDesc(id);
        }
    }

    private static final class Maker implements Activator {
        private final Rmid rmid;

        Maker(Rmid rmid) {
            this.rmid = rmid;
        }

        public MarshalledObject activate(ActivationID id, boolean force) throws ActivationException, RemoteException {
            return rmid.activate(id, force);
        }
    }

    private static final class Watcher implements ActivationMonitor {
        private final Rmid rmid;

        Watcher(Rmid rmid) {
            this.rmid = rmid;
        }

        public void inactiveObject(ActivationID id) throws UnknownObjectException, RemoteException {
            RegistryImpl.checkAccess("ActivationMonitor.inactiveObject");
            rmid.inactiveObject(id);
        }

        public void activeObject(ActivationID id, MarshalledObject obj) throws UnknownObjectException, RemoteException {
            RegistryImpl.checkAccess("ActivationMonitor.activeObject");
            rmid.activeObject(id, obj);
        }

        public void inactiveGroup(ActivationGroupID id, long incarnation) throws UnknownGroupException, RemoteException {
            RegistryImpl.checkAccess("ActivationMonitor.inactiveGroup");
            rmid.inactiveGroup(id, incarnation);
        }
    }

    /** (they must not be collected) */
    private final ArrayList parts = new ArrayList();

    private Remote export(int id, Remote part) throws RemoteException {
        parts.add(part);
        return Target.export(part, new ObjID(id), port, null, null, false, false, null).stub;
    }

    // ----- what is registered -----

    private Group group(ActivationGroupID id) throws UnknownGroupException {
        synchronized(groups) {
            Group g = (Group)groups.get(id);
            if(g == null) throw new UnknownGroupException("group unknown");
            return g;
        }
    }

    private Group group(ActivationID id) throws UnknownObjectException {
        synchronized(groups) {
            Group g = (Group)groupOf.get(id);
            if(g == null) throw new UnknownObjectException("object unknown");
            return g;
        }
    }

    /** With a second file, so that there always is a complete one */
    private void save() throws ActivationException {
        synchronized(groups) {
            try {
                log.mkdirs();
                File f = new File(log, "Registered"), n = new File(log, "Registered.new");
                ObjectOutputStream out = new ObjectOutputStream(new BufferedOutputStream(new FileOutputStream(n)));
                try {
                    out.writeObject(groups);
                }
                finally {
                    out.close();
                }
                f.delete();
                if(!n.renameTo(f)) throw new IOException("cannot rename " + n);
            }
            catch(IOException e) {
                throw new ActivationException("cannot write the log", e);
            }
        }
    }

    public ActivationID registerObject(ActivationDesc desc) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.registerObject");
        ActivationID id = new ActivationID((Activator)activator);
        synchronized(groups) {
            Group g = group(desc.getGroupID());
            g.objects.put(id, desc);
            groupOf.put(id, g);
            save();
        }
        return id;
    }

    public void unregisterObject(ActivationID id) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.unregisterObject");
        synchronized(groups) {
            Group g = group(id);
            g.objects.remove(id);
            groupOf.remove(id);
            synchronized(g) {
                g.active.remove(id);
            }
            save();
        }
    }

    public ActivationGroupID registerGroup(ActivationGroupDesc desc) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.registerGroup");
        ActivationGroupID id = new ActivationGroupID((ActivationSystem)system);
        synchronized(groups) {
            groups.put(id, new Group(desc));
            save();
        }
        return id;
    }

    public void unregisterGroup(ActivationGroupID id) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.unregisterGroup");
        Group g;
        synchronized(groups) {
            g = group(id);
            groups.remove(id);
            groupOf.keySet().removeAll(g.objects.keySet());
            save();
        }
        synchronized(g) {
            if(g.process != null) g.process.destroy();
            g.ended();
        }
    }

    public ActivationDesc getActivationDesc(ActivationID id) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.getActivationDesc");
        synchronized(groups) {
            return (ActivationDesc)group(id).objects.get(id);
        }
    }

    public ActivationDesc setActivationDesc(ActivationID id, ActivationDesc desc) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.setActivationDesc");
        synchronized(groups) {
            Group g = group(id);
            if(group(desc.getGroupID()) != g) throw new ActivationException("group of the object cannot change");
            ActivationDesc old = (ActivationDesc)g.objects.put(id, desc);
            save();
            return old;
        }
    }

    public ActivationGroupDesc getActivationGroupDesc(ActivationGroupID id) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.getActivationGroupDesc");
        return group(id).desc;
    }

    public ActivationGroupDesc setActivationGroupDesc(ActivationGroupID id, ActivationGroupDesc desc) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.setActivationGroupDesc");
        synchronized(groups) {
            Group g = group(id);
            ActivationGroupDesc old = g.desc;
            g.desc = desc;
            save();
            return old;
        }
    }

    // ----- the VMs of the groups -----

    public ActivationMonitor activeGroup(ActivationGroupID id, ActivationInstantiator vm, long incarnation) throws ActivationException, RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.activeGroup");
        Group g = group(id);
        synchronized(g) {
            if(g.incarnation != incarnation) throw new ActivationException("invalid incarnation");
            if(g.vm != null) throw new ActivationException("group already active");
            g.vm = vm;
            g.notifyAll();
        }
        return (ActivationMonitor)monitor;
    }

    public void inactiveGroup(ActivationGroupID id, long incarnation) throws UnknownGroupException, RemoteException {
        RegistryImpl.checkAccess("ActivationMonitor.inactiveGroup");
        Group g = group(id);
        synchronized(g) {
            if(g.incarnation != incarnation) throw new UnknownGroupException("invalid incarnation");
            g.ended();
        }
    }

    public void activeObject(ActivationID id, MarshalledObject obj) throws UnknownObjectException, RemoteException {
        RegistryImpl.checkAccess("ActivationMonitor.activeObject");
        Group g = group(id);
        synchronized(g) {
            g.active.put(id, obj);
        }
    }

    public void inactiveObject(ActivationID id) throws UnknownObjectException, RemoteException {
        RegistryImpl.checkAccess("ActivationMonitor.inactiveObject");
        Group g = group(id);
        synchronized(g) {
            g.active.remove(id);
        }
    }

    public MarshalledObject activate(ActivationID id, boolean force) throws ActivationException, RemoteException {
        Group g = group(id);
        for(int tries = 3; ; tries--) {
            ActivationDesc desc;
            synchronized(groups) {
                desc = (ActivationDesc)group(id).objects.get(id);
            }
            ActivationInstantiator vm;
            synchronized(g) {
                MarshalledObject stub = (MarshalledObject)g.active.get(id);
                if(stub != null && !force) return stub;
                vm = start(g, desc.getGroupID());
            }
            try {
                MarshalledObject stub = vm.newInstance(id, desc);
                synchronized(g) {
                    if(g.vm == vm) g.active.put(id, stub);
                }
                return stub;
            }
            catch(NoSuchObjectException e) {
                // This VM has just ended
                if(tries == 1) throw new ActivationException("group activation failed", e);
            }
            catch(java.rmi.ConnectException e) {
                if(tries == 1) throw new ActivationException("group activation failed", e);
            }
            catch(java.rmi.ConnectIOException e) {
                if(tries == 1) throw new ActivationException("group activation failed", e);
            }
            catch(RemoteException e) {
                throw new ActivationException("object activation failed", e);
            }
            synchronized(g) {
                if(g.vm == vm) g.ended();
            }
        }
    }

    /** The VM of a group; it is started if there is none (with the lock of the group) */
    private ActivationInstantiator start(Group g, ActivationGroupID id) throws ActivationException {
        try {
            while(g.starting) g.wait();
            if(g.vm != null) return g.vm;
            g.starting = true;
            try {
                long end = System.currentTimeMillis() + Integer.getInteger("sun.rmi.activation.execTimeout", 300000).intValue();
                g.incarnation++;
                final Process p = Runtime.getRuntime().exec(command(g.desc));
                g.process = p;
                copy(g, p, ++started);
                ObjectOutputStream out = new ObjectOutputStream(new BufferedOutputStream(p.getOutputStream()));
                out.writeObject(id);
                out.writeObject(g.desc);
                out.writeLong(g.incarnation);
                out.close();
                while(g.vm == null) {
                    long time = end - System.currentTimeMillis();
                    if(g.process != p) throw new ActivationException("the VM of the group has ended");
                    if(time <= 0) {
                        p.destroy();
                        throw new ActivationException("timeout creating child process");
                    }
                    g.wait(time);
                }
                return g.vm;
            }
            finally {
                g.starting = false;
                g.notifyAll();
            }
        }
        catch(IOException e) {
            throw new ActivationException("unable to start the VM of the group", e);
        }
        catch(InterruptedException e) {
            throw new ActivationException("interrupted", e);
        }
    }

    private String[] command(ActivationGroupDesc desc) {
        ArrayList c = new ArrayList();
        ActivationGroupDesc.CommandEnvironment env = desc.getCommandEnvironment();
        c.add(env != null && env.getCommandPath() != null ? env.getCommandPath()
            : System.getProperty("java.home") + File.separator + "bin" + File.separator + "java");
        c.add("-cp");
        c.add(System.getProperty("java.class.path"));
        for(int i = 0; i < options.length; i++) c.add(options[i]);
        if(env != null && env.getCommandOptions() != null)
            for(int i = 0; i < env.getCommandOptions().length; i++) c.add(env.getCommandOptions()[i]);
        Properties p = desc.getPropertyOverrides();
        if(p != null) for(Enumeration e = p.propertyNames(); e.hasMoreElements(); ) {
            String name = (String)e.nextElement();
            c.add("-D" + name + "=" + p.getProperty(name));
        }
        c.add("de.jamiga.rmi.ActivationGroupImpl");
        return (String[])c.toArray(new String[c.size()]);
    }

    /** Shows what the VM of a group writes, and notices its end */
    private void copy(final Group g, final Process p, final int number) {
        Thread t = new Thread("Group-" + number) {
            public void run() {
                print(p.getInputStream());
                print(p.getErrorStream());
                try {
                    p.waitFor();
                }
                catch(InterruptedException e) {
                }
                synchronized(g) {
                    if(g.process == p) {
                        g.process = null;
                        g.ended();
                    }
                }
            }

            private void print(java.io.InputStream in) {
                try {
                    BufferedReader r = new BufferedReader(new InputStreamReader(in));
                    for(String s; (s = r.readLine()) != null; ) System.out.println("Group-" + number + ": " + s);
                }
                catch(IOException e) {
                }
            }
        };
        t.setDaemon(true);
        t.start();
    }

    public void shutdown() throws RemoteException {
        RegistryImpl.checkAccess("ActivationSystem.shutdown");
        new Thread("Shutdown") {
            public void run() {
                try {
                    // The caller gets the answer first
                    sleep(500);
                }
                catch(InterruptedException e) {
                }
                end();
                System.exit(0);
            }
        }.start();
    }

    private void end() {
        Object[] all;
        synchronized(groups) {
            all = groups.values().toArray();
        }
        for(int i = 0; i < all.length; i++) {
            Process p = ((Group)all[i]).process;
            if(p == null) continue;
            p.destroy();
            try {
                p.waitFor();
            }
            catch(InterruptedException e) {
            }
        }
    }

    // ----- the command -----

    private static final String USAGE =
        "Usage: rmid [options]\n" +
        "  -port <port>    the port of the activation system (default: 1098)\n" +
        "  -log <drawer>   where to keep what is registered (default: log)\n" +
        "  -stop           ends the rmid of this port\n" +
        "  -C<option>      an option of java for the VMs of the groups";

    private static void fail(String s) {
        System.err.println("rmid: " + s);
        System.exit(10);
    }

    public static void main(String[] args) {
        int port = SYSTEM_PORT;
        String log = "log";
        boolean stop = false;
        ArrayList options = new ArrayList();
        for(int i = 0; i < args.length; i++) {
            String a = args[i];
            try {
                if(a.equals("-port")) port = Integer.parseInt(args[++i]);
                else if(a.equals("-log")) log = args[++i];
                else if(a.equals("-stop")) stop = true;
                else if(a.startsWith("-C")) options.add(a.substring(2));
                else {
                    System.err.println(USAGE);
                    System.exit(10);
                }
            }
            catch(RuntimeException e) {
                fail("a value is missing or wrong after " + a);
            }
        }
        System.setProperty("java.rmi.activation.port", Integer.toString(port));
        try {
            if(stop) {
                java.rmi.activation.ActivationGroup.getSystem().shutdown();
                return;
            }
            // The VMs of the groups have to find this one
            options.add("-Djava.rmi.activation.port=" + port);
            final Rmid r = new Rmid(port, new File(log), (String[])options.toArray(new String[options.size()]));
            Runtime.getRuntime().addShutdownHook(new Thread() {
                public void run() {
                    r.end();
                }
            });
            synchronized(r) {
                for(;;) r.wait();
            }
        }
        catch(InterruptedException e) {
        }
        catch(Exception e) {
            fail(e.getMessage() == null ? e.toString() : e.getMessage());
        }
    }
}

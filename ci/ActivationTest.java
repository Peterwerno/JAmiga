/*
 * ActivationTest.java - java.rmi.activation, with the command rmid
 *
 * rmid has to run (port: property java.rmi.activation.port). Prints the same
 * with the JDK up to version 14:
 *
 * ActivationTest [class path of the test for the VM that rmid starts]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.PrintStream;
import java.rmi.*;
import java.rmi.activation.*;
import java.rmi.server.UnicastRemoteObject;
import java.util.Properties;

public class ActivationTest {
    static final PrintStream out = System.out;

    public interface Work extends Remote {
        String hello(String s) throws RemoteException;
        int count() throws RemoteException;
        /** The object goes, the next call makes a new one */
        void sleep() throws RemoteException;
        void fail() throws RemoteException, IllegalStateException;
        String property(String name) throws RemoteException;
        void exit() throws RemoteException;
    }

    public static class WorkImpl extends Activatable implements Work {
        private static int made;
        private int calls;
        private final int number;
        private final Object data;

        public WorkImpl(ActivationID id, MarshalledObject data) throws Exception {
            super(id, 0);
            number = ++made;
            this.data = data == null ? null : data.get();
            if("bad".equals(this.data)) throw new Exception("bad data");
        }

        public String hello(String s) {
            return "hello " + s + ", " + data + " " + number;
        }

        public synchronized int count() {
            return ++calls;
        }

        public void sleep() {
            new Thread() {
                public void run() {
                    try {
                        // (false while a call is running)
                        while(!inactive(getID())) sleep(50);
                    }
                    catch(Exception e) {
                        e.printStackTrace();
                    }
                }
            }.start();
        }

        public void fail() {
            throw new IllegalStateException("failed");
        }

        public String property(String name) {
            return System.getProperty(name);
        }

        public void exit() {
            new Thread() {
                public void run() {
                    try {
                        sleep(300);
                    }
                    catch(InterruptedException e) {
                    }
                    System.exit(0);
                }
            }.start();
        }
    }

    /** Activatable without the class Activatable */
    public static class Plain implements Work {
        private final ActivationID id;

        Plain(ActivationID id, MarshalledObject data) throws RemoteException {
            this.id = id;
            Activatable.exportObject(this, id, 0);
        }

        public String hello(String s) {
            return "plain " + s;
        }

        public int count() {
            return 0;
        }

        public void sleep() {
        }

        public void fail() {
        }

        public String property(String name) {
            return null;
        }

        public void exit() {
        }
    }

    static void show(Throwable t) {
        for(; t != null; t = t instanceof RemoteException ? ((RemoteException)t).detail : t.getCause()) out.println("  " + t.getClass().getName());
    }

    public static void main(String[] args) throws Exception {
        try {
            ActivationGroup.currentGroupID().toString();
        }
        catch(NullPointerException e) {
            out.println("no group");
        }
        try {
            new ActivationDesc("X", null, null);
        }
        catch(ActivationException e) {
            out.println(e.getMessage());
        }
        ActivationSystem system = null;
        // (rmid may just be starting)
        for(int i = 0; system == null; i++) {
            try {
                system = ActivationGroup.getSystem();
            }
            catch(ActivationException e) {
                if(i == 60) throw e;
                Thread.sleep(500);
            }
        }
        Properties p = new Properties();
        p.put("test.name", "some value");
        // The VMs of the JDK's rmid have a security manager
        if(System.getProperty("policy") != null) p.put("java.security.policy", System.getProperty("policy"));
        String[] options = {"-cp", args.length > 0 ? args[0] : System.getProperty("java.class.path")};
        ActivationGroupDesc gd = new ActivationGroupDesc(p, new ActivationGroupDesc.CommandEnvironment(null, options));
        ActivationGroupID group = system.registerGroup(gd);
        out.println(gd.equals(system.getActivationGroupDesc(group)) + " " + gd.getClassName());

        ActivationDesc d = new ActivationDesc(group, "ActivationTest$WorkImpl", null, new MarshalledObject("data"));
        Work w = (Work)Activatable.register(d);
        out.println("registered");
        out.println(w.hello("one"));
        out.println(w.count() + " " + w.count());
        out.println(w.property("test.name"));
        try {
            w.fail();
        }
        catch(IllegalStateException e) {
            out.println(e.getMessage());
        }
        // The stub finds the object also after it was away, and so do its copies
        Work copy = (Work)new MarshalledObject(w).get();
        out.println(copy.equals(w) + " " + (copy.hashCode() == w.hashCode()) + " " + copy.count());

        ActivationDesc d2 = new ActivationDesc(group, "ActivationTest$WorkImpl", null, null, false);
        ActivationID id2 = system.registerObject(d2);
        Work w2 = (Work)id2.activate(false);
        out.println(w2.hello("two") + " " + w2.count() + " " + w2.equals(w) + " " + d2.equals(system.getActivationDesc(id2)));
        w.sleep();
        Thread.sleep(1500);
        out.println("again: " + w.hello("three") + " " + copy.count());
        Work w3 = (Work)Activatable.register(new ActivationDesc(group, "ActivationTest$Plain", null, null));
        out.println(w3.hello("four"));

        String[][] bad = {{"ActivationTest$WorkImpl", "bad"}, {"ActivationTest", "no Remote"}, {"NoSuchClass", ""}};
        for(int i = 0; i < bad.length; i++) {
            ActivationID id = system.registerObject(new ActivationDesc(group, bad[i][0], null, new MarshalledObject(bad[i][1])));
            try {
                id.activate(false);
            }
            catch(Exception e) {
                out.println(bad[i][0] + " " + bad[i][1]);
                show(e);
            }
            system.unregisterObject(id);
        }

        // Its VM ends: the next call starts another one
        w.exit();
        Thread.sleep(3000);
        out.println("new VM: " + w.hello("five") + " " + w.count());
        system.unregisterObject(id2);
        try {
            id2.activate(false);
        }
        catch(UnknownObjectException e) {
            out.println("object unknown");
        }
        system.unregisterGroup(group);
        try {
            system.getActivationGroupDesc(group);
        }
        catch(UnknownGroupException e) {
            out.println(e.getMessage());
        }
        out.println("DONE");
    }
}

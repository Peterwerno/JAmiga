/*
 * RmiTest.java
 *
 * Calls between VMs (java.rmi). Prints the same with JAmiga and with the JDK.
 *
 * RmiTest [part ...]              server and client in one VM
 * RmiTest server [port]           waits for a client, on this or another computer
 * RmiTest client <host> [port]    calls it
 * RmiTest check                   says only if all is as with the JDK (RmiTest.txt)
 * RmiTest names                   what needs no second program
 * RmiTest registry | client | naming   parts of it
 * RmiTest time [host [port]]      how long calls take
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.NotSerializableException;
import java.io.OutputStream;
import java.io.PrintStream;
import java.io.Serializable;
import java.net.MalformedURLException;
import java.net.ServerSocket;
import java.net.Socket;
import java.rmi.*;
import java.rmi.registry.LocateRegistry;
import java.rmi.registry.Registry;
import java.rmi.server.*;
import java.util.*;
import javax.naming.*;

public class RmiTest {
    static final int PORT = 4099;

    /** What the server offers */
    public interface Service extends Remote {
        String echo(String s) throws RemoteException;
        Object object(Object o) throws RemoteException;
        double add(boolean z, byte b, char c, short s, int i, long l, float f, double d) throws RemoteException;
        boolean not(boolean z) throws RemoteException;
        byte next(byte b) throws RemoteException;
        char next(char c) throws RemoteException;
        short next(short s) throws RemoteException;
        int next(int i) throws RemoteException;
        long next(long l) throws RemoteException;
        float next(float f) throws RemoteException;
        void nothing() throws RemoteException;
        int[][] turn(int[][] m) throws RemoteException;
        byte[] large(int n) throws RemoteException;
        int sum(byte[] b) throws RemoteException;
        void fail(String how) throws IOException, Problem;
        Object bad() throws RemoteException;
        String call(Callback c, String s) throws RemoteException;
        void keep(Callback c) throws RemoteException;
        boolean isSame(Callback c) throws RemoteException;
        Counter counter(int start) throws RemoteException;
        String gone() throws RemoteException;
        boolean isLocal() throws RemoteException;
        boolean knows(Object o) throws RemoteException;
        void end() throws RemoteException;
    }

    public interface Callback extends Remote {
        String tell(String s) throws RemoteException;
    }

    public interface Counter extends Remote {
        int next() throws RemoteException;
    }

    /** Not public */
    interface Hidden extends Remote {
        String hidden() throws RemoteException;
    }

    public static class Problem extends Exception {
        public final int number;

        public Problem(String s, int number) {
            super(s);
            this.number = number;
        }
    }

    public static class Person implements Serializable {
        private static final long serialVersionUID = 1;
        String name;
        Date born;
        Person friend;
        transient String secret = "secret";

        Person(String name, long born) {
            this.name = name;
            this.born = new Date(born);
        }

        public String toString() {
            return name + " " + born.getTime() + " " + secret + (friend == null ? "" : friend == this ? " (own friend)" : " + " + friend);
        }
    }

    public static class ServiceImpl extends UnicastRemoteObject implements Service, Unreferenced {
        private Callback kept;
        private final List gone = new ArrayList();
        private final List counters = new ArrayList();

        ServiceImpl(int port) throws RemoteException {
            super(port);
        }

        public String echo(String s) { return s; }
        public Object object(Object o) { return o; }
        public double add(boolean z, byte b, char c, short s, int i, long l, float f, double d) { return (z ? 1 : 0) + b + c + s + i + l + f + d; }
        public boolean not(boolean z) { return !z; }
        public byte next(byte b) { return ++b; }
        public char next(char c) { return ++c; }
        public short next(short s) { return ++s; }
        public int next(int i) { return ++i; }
        public long next(long l) { return ++l; }
        public float next(float f) { return ++f; }
        public void nothing() { }

        public int[][] turn(int[][] m) {
            int[][] t = new int[m[0].length][m.length];
            for(int i = 0; i < m.length; i++) for(int k = 0; k < m[0].length; k++) t[k][i] = m[i][k];
            return t;
        }

        public byte[] large(int n) {
            byte[] b = new byte[n];
            for(int i = 0; i < n; i++) b[i] = (byte)(i * 7);
            return b;
        }

        public int sum(byte[] b) {
            int s = 0;
            for(int i = 0; i < b.length; i++) s += b[i];
            return s;
        }

        public void fail(String how) throws IOException, Problem {
            if(how.equals("checked")) throw new Problem("checked", 42);
            if(how.equals("subclass")) throw new java.io.FileNotFoundException("file");
            if(how.equals("runtime")) throw new IllegalStateException("state");
            if(how.equals("remote")) throw new RemoteException("remote", new Problem("inner", 1));
            if(how.equals("error")) throw new StackOverflowError("error");
            if(how.equals("null")) ((Object)null).hashCode();
        }

        public Object bad() { return new Thread("not serializable"); }
        public String call(Callback c, String s) throws RemoteException { return "<" + c.tell(s) + ">"; }
        public void keep(Callback c) { kept = c; }
        public boolean isSame(Callback c) { return c.equals(kept) && c.hashCode() == kept.hashCode(); }

        public Counter counter(int start) throws RemoteException {
            Counter c = new CounterImpl(start, gone);
            synchronized(counters) {
                counters.add(new java.lang.ref.WeakReference(c));
            }
            return c;
        }

        public String gone() {
            System.gc();
            synchronized(gone) {
                return gone.toString();
            }
        }

        public boolean isLocal() {
            try {
                return getClientHost().length() > 0;
            }
            catch(ServerNotActiveException e) {
                return false;
            }
        }

        public boolean knows(Object o) { return equals(o) || o instanceof Remote && o.hashCode() == hashCode(); }

        public void end() {
            new Thread() {
                public void run() {
                    try {
                        sleep(300);
                    }
                    catch(InterruptedException e) {
                    }
                    try {
                        unexportObject(ServiceImpl.this, true);
                        unexportObject(registry, true);
                        for(int i = 0; i < counters.size(); i++) {
                            Counter c = (Counter)((java.lang.ref.WeakReference)counters.get(i)).get();
                            if(c != null) unexportObject(c, true);
                        }
                    }
                    catch(NoSuchObjectException e) {
                        System.out.println(e);
                    }
                }
            }.start();
        }

        public void unreferenced() { }
    }

    static class CounterImpl extends UnicastRemoteObject implements Counter, Unreferenced {
        private int n;
        private final int start;
        private final List gone;

        CounterImpl(int start, List gone) throws RemoteException {
            n = this.start = start;
            this.gone = gone;
        }

        public synchronized int next() { return n++; }

        public void unreferenced() {
            synchronized(gone) {
                gone.add("" + start);
            }
        }
    }

    /** Does not extend UnicastRemoteObject */
    static class CallbackImpl implements Callback, Hidden {
        private final String sign;

        CallbackImpl(String sign) {
            this.sign = sign;
        }

        public String tell(String s) { return s + sign; }
        public String hidden() { return "hidden" + sign; }
    }

    static Registry registry;
    static PrintStream out = System.out;

    static void show(Throwable e) {
        String s = String.valueOf(e.getMessage());
        // (text of the lower layers is not the same everywhere)
        int i = s.indexOf('\n');
        if(i > 0) s = s.substring(0, i).trim() + " " + s.substring(i).trim();
        out.println("  " + e.getClass().getName() + ": " + s);
        for(e = e.getCause(); e != null; e = e.getCause()) out.println("    " + e.getClass().getName() + ": " + e.getMessage());
    }

    interface Action {
        void run() throws Exception;
    }

    static void fails(String what, Action a) {
        out.println(what + ":");
        try {
            a.run();
            out.println("  no exception");
        }
        catch(Throwable e) {
            show(e);
        }
    }

    // ----- client -----

    static void values(Service s) throws Exception {
        out.println("--- values");
        out.println(s.echo("Gr\u00fc\u00dfe \u20ac") .equals("Gr\u00fc\u00dfe \u20ac") + " " + s.echo("") .length() + " " + s.echo(null));
        out.println(s.add(true, (byte)2, 'A', (short)-4, 5, 1L << 40, 0.5f, 0.25));
        out.println(s.not(true) + " " + s.next((byte)127) + " " + s.next('a') + " " + s.next((short)-1) + " " + s.next(1 << 30) + " " + s.next(Long.MAX_VALUE) + " " + s.next(1.5f));
        s.nothing();
        int[][] m = s.turn(new int[][] {{1, 2, 3}, {4, 5, 6}});
        for(int i = 0; i < m.length; i++) out.print(m[i][0] + "," + m[i][1] + " ");
        out.println();
        Person p = new Person("Anna", 86400000);
        p.friend = new Person("Bert", 5);
        p.friend.friend = p.friend;
        Person q = (Person)s.object(p);
        out.println(q + " " + (p == q) + " " + (q.friend.friend == q.friend));
        Map map = new TreeMap();
        map.put("one", new Integer(1));
        map.put("list", Arrays.asList(new Object[] {"a", new Long(2), null}));
        out.println(s.object(map));
        out.println(s.object(int[].class) + " " + s.object(Integer.TYPE) + " " + s.object(Person.class));
        int[] sizes = {0, 1000, 8000, 8192, 70000};
        for(int i = 0; i < sizes.length; i++) {
            byte[] b = s.large(sizes[i]);
            out.println(b.length + " " + s.sum(b));
        }
        out.println(s.isLocal());
    }

    static void exceptions(final Service s) throws Exception {
        out.println("--- exceptions");
        String[] how = {"checked", "subclass", "runtime", "remote", "error", "null", "none"};
        for(int i = 0; i < how.length; i++) {
            final String h = how[i];
            fails(h, new Action() {
                public void run() throws Exception {
                    try {
                        s.fail(h);
                    }
                    catch(Problem e) {
                        out.println("  number " + e.number);
                        throw e;
                    }
                }
            });
        }
        fails("argument not serializable", new Action() {
            public void run() throws Exception {
                s.object(new Object());
            }
        });
        fails("result not serializable", new Action() {
            public void run() throws Exception {
                try {
                    s.bad();
                }
                catch(RemoteException e) {
                    // JAmiga says a little more
                    Throwable t = e;
                    while(t.getCause() != null) t = t.getCause();
                    throw (Exception)t;
                }
            }
        });
        out.println("still there: " + s.echo("yes"));
    }

    static void objects(final Service s) throws Exception {
        out.println("--- remote objects");
        final CallbackImpl a = new CallbackImpl("!"), b = new CallbackImpl("?");
        final Remote stub = UnicastRemoteObject.exportObject(a, 0);
        UnicastRemoteObject.exportObject(b, 0);
        out.println(s.call(a, "hello") + " " + s.call(b, "hello") + " " + s.call((Callback)stub, "stub"));
        out.println(((Hidden)stub).hidden() + " " + stub.equals(RemoteObject.toStub(a)) + " " + stub.equals(RemoteObject.toStub(b)) + " " + (stub == RemoteObject.toStub(stub)));
        s.keep(a);
        out.println(s.isSame(a) + " " + s.isSame(b));
        s.keep(null);
        Object back = s.object(a);
        out.println((back instanceof Callback) + " " + (back instanceof CallbackImpl) + " " + back.equals(stub) + " " + ((Callback)back).tell("back"));
        out.println(s.knows(s) + " " + s.knows(a));
        fails("exported twice", new Action() {
            public void run() throws Exception {
                UnicastRemoteObject.exportObject(a, 0);
            }
        });
        out.println(UnicastRemoteObject.unexportObject(b, false));
        fails("not exported any more", new Action() {
            public void run() throws Exception {
                UnicastRemoteObject.unexportObject(b, false);
            }
        });
        fails("no stub", new Action() {
            public void run() throws Exception {
                RemoteObject.toStub(b);
            }
        });
        UnicastRemoteObject.unexportObject(a, true);
        fails("call of an object that is gone", new Action() {
            public void run() throws Exception {
                s.call((Callback)stub, "x");
            }
        });
        Counter c = s.counter(5), d = s.counter(100);
        out.println(c.next() + " " + c.next() + " " + d.next() + " " + c.next() + " " + c.equals(d));
        MarshalledObject m = new MarshalledObject(new Object[] {c, "text"});
        Object[] o = (Object[])m.get();
        out.println(((Counter)o[0]).next() + " " + o[1] + " " + o[0].equals(c) + " " + m.equals(new MarshalledObject(o)) + " " + new MarshalledObject(null).hashCode());
    }

    /** The garbage collector of the server learns that the client has a reference no more */
    static void garbage(Service s) throws Exception {
        out.println("--- garbage collection");
        Counter c = s.counter(7);
        s.counter(8);
        out.println(c.next());
        for(int i = 0; i < 60 && s.gone().indexOf("8") < 0; i++) {
            System.gc();
            byte[][] fill = new byte[10][];
            for(int k = 0; k < fill.length; k++) fill[k] = new byte[10000];
            Thread.sleep(500);
        }
        String g = s.gone();
        out.println((g.indexOf("8") >= 0) + " " + (g.indexOf("7") >= 0) + " " + c.next());
    }

    static void threads(final Service s) throws Exception {
        out.println("--- threads");
        final int[] errors = {0};
        Thread[] t = new Thread[4];
        final Counter c = s.counter(0);
        for(int i = 0; i < t.length; i++) {
            final int n = i;
            (t[i] = new Thread() {
                public void run() {
                    try {
                        for(int k = 0; k < 10; k++) {
                            if(s.next(n * 100 + k) != n * 100 + k + 1) throw new Exception("wrong");
                            c.next();
                        }
                    }
                    catch(Exception e) {
                        out.println(e);
                        synchronized(errors) {
                            errors[0]++;
                        }
                    }
                }
            }).start();
        }
        for(int i = 0; i < t.length; i++) t[i].join();
        out.println(errors[0] + " errors, " + c.next() + " calls");
    }

    // ----- the registry -----

    static void registry(final int port) throws Exception {
        out.println("--- registry");
        final Registry r = LocateRegistry.getRegistry(port);
        final Callback a = new CallbackImpl("A");
        final Remote stub = UnicastRemoteObject.exportObject(a, 0);
        r.bind("one", a);
        r.rebind("two", stub);
        String[] l = r.list();
        Arrays.sort(l);
        out.println(Arrays.asList(l));
        l = Naming.list("//localhost:" + port);
        Arrays.sort(l);
        out.println(Arrays.asList(l));
        out.println(((Callback)r.lookup("one")).tell("1") + " " + r.lookup("one").equals(r.lookup("two")) + " " + r.lookup("two").equals(stub));
        out.println(((Callback)Naming.lookup("rmi://localhost:" + port + "/two")).tell("2"));
        fails("bind", new Action() {
            public void run() throws Exception {
                r.bind("one", a);
            }
        });
        fails("lookup", new Action() {
            public void run() throws Exception {
                r.lookup("three");
            }
        });
        fails("unbind", new Action() {
            public void run() throws Exception {
                r.unbind("three");
            }
        });
        String[] wrong = {"http://localhost/x", "rmi:x", "//localhost/x#y", "//localhost/x?y", "//a b/x"};
        for(int i = 0; i < wrong.length; i++) {
            try {
                Naming.lookup(wrong[i]);
            }
            catch(MalformedURLException e) {
                out.println(e.getMessage());
            }
        }
        Naming.unbind("//:" + port + "/two");
        r.unbind("one");
        fails("no registry", new Action() {
            public void run() throws Exception {
                try {
                    LocateRegistry.getRegistry("127.0.0.1", 4098).list();
                }
                catch(java.rmi.ConnectException e) {
                    out.println("  " + e.getClass().getName());
                    throw new java.net.ConnectException(e.getCause().getClass().getName());
                }
            }
        });
        fails("port in use", new Action() {
            public void run() throws Exception {
                try {
                    ServiceImpl s1 = new ServiceImpl(port + 10);
                    new Socket("localhost", port + 10).close();
                    out.println("  " + UnicastRemoteObject.unexportObject(s1, true));
                    ServerSocket s = new ServerSocket(port + 11);
                    try {
                        new ServiceImpl(port + 11);
                    }
                    finally {
                        s.close();
                    }
                }
                catch(ExportException e) {
                    out.println("  " + e.getMessage().substring(0, e.getMessage().indexOf(';')));
                    throw (Exception)new ExportException("export");
                }
            }
        });
        UnicastRemoteObject.unexportObject(a, true);
    }

    // ----- socket factories -----

    /** Turns all bits around */
    public static class Factory implements RMIClientSocketFactory, RMIServerSocketFactory, Serializable {
        static int made;

        public Socket createSocket(String host, int port) throws IOException {
            made++;
            return new Turned(host, port);
        }

        public ServerSocket createServerSocket(int port) throws IOException {
            return new ServerSocket(port) {
                public Socket accept() throws IOException {
                    Socket s = new Turned();
                    implAccept(s);
                    return s;
                }
            };
        }

        public boolean equals(Object o) {
            return o instanceof Factory;
        }

        public int hashCode() {
            return 1;
        }
    }

    static class Turned extends Socket {
        Turned() {
        }

        Turned(String host, int port) throws IOException {
            super(host, port);
        }

        public java.io.InputStream getInputStream() throws IOException {
            return new java.io.FilterInputStream(super.getInputStream()) {
                public int read() throws IOException {
                    int b = in.read();
                    return b < 0 ? b : ~b & 255;
                }

                public int read(byte[] b, int off, int len) throws IOException {
                    int n = in.read(b, off, len);
                    for(int i = 0; i < n; i++) b[off + i] = (byte)~b[off + i];
                    return n;
                }
            };
        }

        public java.io.OutputStream getOutputStream() throws IOException {
            return new java.io.FilterOutputStream(super.getOutputStream()) {
                public void write(int b) throws IOException {
                    out.write(~b);
                }

                public void write(byte[] b, int off, int len) throws IOException {
                    byte[] c = new byte[len];
                    for(int i = 0; i < len; i++) c[i] = (byte)~b[off + i];
                    out.write(c, 0, len);
                }
            };
        }
    }

    static void factories(Service s) throws Exception {
        out.println("--- socket factories");
        Callback a = new CallbackImpl("#");
        Factory f = new Factory();
        Remote stub = UnicastRemoteObject.exportObject(a, 0, f, f);
        out.println(((Callback)stub).tell("direct") + " " + s.call(a, "server") + " " + ((Callback)s.object(a)).tell("back"));
        out.println(Factory.made > 0);
        UnicastRemoteObject.unexportObject(a, true);
    }

    // ----- what needs no second program -----

    static void names() throws Exception {
        out.println("--- names");
        String[] c = {"AccessException", "AlreadyBoundException", "ConnectException", "ConnectIOException", "MarshalException", "MarshalledObject",
            "NoSuchObjectException", "NotBoundException", "RMISecurityException", "RemoteException", "ServerError", "ServerException", "ServerRuntimeException",
            "StubNotFoundException", "UnexpectedException", "UnknownHostException", "UnmarshalException", "dgc.Lease", "dgc.VMID",
            "server.ExportException", "server.ObjID", "server.RemoteObject", "server.RemoteObjectInvocationHandler", "server.RemoteServer", "server.RemoteStub",
            "server.ServerCloneException", "server.ServerNotActiveException", "server.SkeletonMismatchException", "server.SkeletonNotFoundException",
            "server.SocketSecurityException", "server.UID", "server.UnicastRemoteObject"};
        for(int i = 0; i < c.length; i++) out.println(c[i] + " " + java.io.ObjectStreamClass.lookup(Class.forName("java.rmi." + c[i])).getSerialVersionUID());
        out.println(new ObjID(5) + " " + new UID((short)7) + " " + new ObjID(5).equals(new ObjID(5)) + " " + new ObjID().equals(new ObjID()) + " " + new UID().equals(new UID()));
        out.println(LocateRegistry.getRegistry("nowhere", 77));
        MarshalledObject m = new MarshalledObject(new Person("Anna", 7));
        out.println(m.get() + " " + m.hashCode() + " " + m.equals(new MarshalledObject(new Person("Anna", 7))) + " " + m.equals(new MarshalledObject("x")));
        out.println(RMIClassLoader.loadClass("RmiTest") + " " + RMIClassLoader.getClassAnnotation(RmiTest.class) + " " + RMIClassLoader.getClassAnnotation(int[].class));
        out.println(LogStream.parseLevel("brief") + " " + LogStream.parseLevel("7") + " " + LogStream.parseLevel("x"));
        fails("not active", new Action() {
            public void run() throws Exception {
                RemoteServer.getClientHost();
            }
        });
        fails("no remote interface", new Action() {
            public void run() throws Exception {
                Remote r = new Remote() { };
                out.println("  " + (UnicastRemoteObject.exportObject(r, 0) instanceof java.lang.reflect.Proxy));
                UnicastRemoteObject.unexportObject(r, true);
            }
        });
        show(new RemoteException("text", new IOException("inner")));
        show(new ServerException("text", new IOException("inner")));
        show(new RemoteException());
        show(new AccessException("text"));
    }

    // ----- javax.naming -----

    static void find(Context c, String name) {
        try {
            Object o = c.lookup(name);
            out.println(name + ": " + (o instanceof Counter ? "counter" : o instanceof Reference ? "reference " + ((Reference)o).get(0).getContent() : o.getClass().getName()));
        }
        catch(NamingException e) {
            Throwable t = e.getRootCause();
            out.println(name + ": " + e.getClass().getName() + (t == null ? "" : " " + t.getClass().getName()));
        }
    }

    static void naming(int port) throws Exception {
        out.println("--- naming");
        CounterImpl counter = new CounterImpl(1, new ArrayList());
        Hashtable env = new Hashtable();
        env.put(Context.INITIAL_CONTEXT_FACTORY, "com.sun.jndi.rmi.registry.RegistryContextFactory");
        env.put(Context.PROVIDER_URL, "rmi://localhost:" + port);
        Context c = new InitialContext(env);
        c.bind("n1", counter);
        c.rebind("n2", new Reference("X", new StringRefAddr("type", "value")));
        find(c, "n1");
        find(c, "n2");
        find(c, "n3");
        find(c, "");
        try {
            c.bind("n1", counter);
        }
        catch(NameAlreadyBoundException e) {
            out.println(e.getMessage() + " is there");
        }
        c.rename("n1", "n3");
        find(c, "n1");
        TreeSet names = new TreeSet();
        for(NamingEnumeration e = c.list(""); e.hasMore(); ) names.add(((NameClassPair)e.next()).getName());
        out.println(names);
        Context any = new InitialContext();
        find(any, "rmi://localhost:" + port + "/n3");
        find(any, "rmi://localhost:4110/n3");
        c.unbind("n2");
        c.unbind("n3");
        Object o = javax.rmi.PortableRemoteObject.toStub(counter);
        out.println(javax.rmi.PortableRemoteObject.narrow(o, Counter.class) == o);
        javax.rmi.PortableRemoteObject.unexportObject(counter);
        // The object for n2 goes with its reference
        System.gc();
    }

    // ----- time -----

    static void time(Service s) throws Exception {
        long t = System.currentTimeMillis();
        s.nothing();
        out.println("first call: " + (System.currentTimeMillis() - t) + " ms");
        String[] what = {"nothing()", "next(int)", "echo(String)", "object(Person)", "large(20000)"};
        for(int i = 0; i < what.length; i++) {
            Person p = new Person("Anna", 1);
            for(int warm = 1; warm >= 0; warm--) {
                int n = i == 4 ? 4 : 20;
                t = System.currentTimeMillis();
                for(int k = 0; k < n; k++) {
                    if(i == 0) s.nothing();
                    else if(i == 1) s.next(k);
                    else if(i == 2) s.echo("text");
                    else if(i == 3) s.object(p);
                    else s.large(20000);
                }
                if(warm == 0) out.println(what[i] + ": " + (System.currentTimeMillis() - t) * 10 / n / 10.0 + " ms");
            }
        }
    }

    static Service connect(String host, int port) throws Exception {
        return (Service)LocateRegistry.getRegistry(host, port).lookup("service");
    }

    static ServiceImpl serve(int port) throws Exception {
        registry = LocateRegistry.createRegistry(port);
        ServiceImpl s = new ServiceImpl(0);
        registry.rebind("service", s);
        return s;
    }

    static void client(Service s) throws Exception {
        values(s);
        exceptions(s);
        objects(s);
        garbage(s);
        threads(s);
        factories(s);
    }

    /** Compares what the test prints, line by line, with RmiTest.txt */
    static class Check extends OutputStream {
        private final BufferedReader should;
        private final PrintStream screen = out;
        private final ByteArrayOutputStream line = new ByteArrayOutputStream();
        private String part;
        private boolean wrong;
        int count;

        Check() {
            should = new BufferedReader(new InputStreamReader(RmiTest.class.getResourceAsStream("/RmiTest.txt")));
        }

        public void write(int c) throws IOException {
            if(c == '\r') return;
            if(c != '\n') {
                line.write(c);
                return;
            }
            String is = line.toString(), s = should.readLine();
            line.reset();
            if(is.startsWith("--- ") || is.equals("DONE")) {
                if(part != null && !wrong) screen.println("ok     " + part);
                part = is.startsWith("--- ") ? is.substring(4) : null;
                // Go on with the next part
                while(wrong && s != null && !s.equals(is)) s = should.readLine();
                wrong = false;
            }
            if(!wrong && !is.equals(s)) {
                wrong = true;
                count++;
                screen.println("ERROR  " + part + "\n  is:        " + is + "\n  should be: " + s);
            }
            if(is.equals("DONE")) screen.println(count == 0 ? "0 wrong: ALL OK" : count + " wrong");
        }
    }

    public static void main(String[] args) {
        try {
            run(args);
        }
        catch(Throwable e) {
            // (what is exported would keep the VM alive)
            e.printStackTrace(out);
            System.exit(10);
        }
    }

    private static void run(String[] args) throws Exception {
        List a = Arrays.asList(args);
        if(a.size() == 1 && a.get(0).equals("check")) {
            out = new PrintStream(new Check(), true);
            a = Collections.EMPTY_LIST;
        }
        if(a.size() > 0 && a.get(0).equals("server")) {
            serve(args.length > 1 ? Integer.parseInt(args[1]) : PORT);
            out.println("server ready");
            return;
        }
        if(a.size() > 1 && (a.get(0).equals("client") || a.get(0).equals("time"))) {
            Service s = connect(args[1], args.length > 2 ? Integer.parseInt(args[2]) : PORT);
            if(a.get(0).equals("time")) time(s);
            else client(s);
            if(!a.contains("stay")) s.end();
            out.println("DONE");
            return;
        }
        if(a.size() == 0 || a.contains("names")) names();
        if(a.size() == 1 && a.contains("names")) return;
        serve(PORT);
        Service s = connect("localhost", PORT);
        if(a.contains("time")) time(s);
        else {
            if(a.size() == 0 || a.contains("registry")) registry(PORT);
            if(a.size() == 0 || a.contains("naming")) naming(PORT);
            if(a.size() == 0 || a.contains("client")) client(s);
        }
        s.end();
        out.println("DONE");
        // Then the VM ends by itself: nothing is exported any more
    }
}

/*
 * Listener.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.DataInputStream;
import java.io.IOException;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.net.ServerSocket;
import java.net.Socket;
import java.rmi.MarshalException;
import java.rmi.NoSuchObjectException;
import java.rmi.Remote;
import java.rmi.RemoteException;
import java.rmi.ServerError;
import java.rmi.ServerException;
import java.rmi.UnmarshalException;
import java.rmi.server.ExportException;
import java.rmi.server.ObjID;
import java.rmi.server.RMIFailureHandler;
import java.rmi.server.RMIServerSocketFactory;
import java.rmi.server.RMISocketFactory;
import java.rmi.server.RemoteServer;
import java.rmi.server.ServerNotActiveException;
import java.rmi.server.UID;
import java.util.HashMap;

/** Waits at a port for calls. Several objects can share it. */
final class Listener extends Thread {
    /** Port, or key for "any port" with a factory -> Listener; also the lock for the counters */
    private static final HashMap all = new HashMap();
    /** Objects that keep the VM running */
    private static int keeping;
    private static Thread keeper;
    /** Bytes of stack for a thread that calls no methods of the program (else 64 KB) */
    static final long SMALL = 40000;

    private final ServerSocket socket;
    private final Object key;
    private final RMIServerSocketFactory factory;
    private int objects;
    private int calls;
    private boolean closed;

    private Listener(ServerSocket socket, Object key, RMIServerSocketFactory factory) {
        super(null, null, "RMI TCP Accept-" + socket.getLocalPort(), SMALL);
        this.socket = socket;
        this.key = key;
        this.factory = factory;
        setDaemon(true);
    }

    int port() {
        return socket.getLocalPort();
    }

    private static final Object ANY = new Object();

    /** The listener of a port, a new one if needed; after use: release() */
    static Listener get(int port, RMIServerSocketFactory factory) throws RemoteException {
        Object key = port != 0 ? new Integer(port) : factory != null ? (Object)factory : ANY;
        synchronized(all) {
            Listener l = (Listener)all.get(key);
            if(l != null && (l.factory == null ? factory == null : l.factory.equals(factory))) {
                l.objects++;
                return l;
            }
            ServerSocket s;
            try {
                RMIServerSocketFactory f = factory;
                if(f == null) f = RMISocketFactory.getSocketFactory();
                if(f == null) f = RMISocketFactory.getDefaultSocketFactory();
                s = f.createServerSocket(port);
            }
            catch(java.net.BindException e) {
                throw new ExportException("Port already in use: " + port, e);
            }
            catch(IOException e) {
                throw new ExportException("Listen failed on port: " + port, e);
            }
            l = new Listener(s, key, factory);
            all.put(key, l);
            l.objects++;
            l.start();
            return l;
        }
    }

    void release() {
        synchronized(all) {
            if(--objects > 0) return;
            closed = true;
            all.remove(key);
        }
        try {
            socket.close();
        }
        catch(IOException e) {
        }
    }

    /** An object more */
    void add(boolean permanent) {
        synchronized(all) {
            objects++;
            if(permanent || ++keeping > 1) return;
            // As long as others can call an object the VM does not end
            if(keeper != null) return;
            keeper = new Thread(null, null, "RMI Keeper", SMALL) {
                public void run() {
                    synchronized(all) {
                        // (a call that unexports the last object still gets its answer)
                        while(keeping > 0 || callsNow > 0) {
                            try {
                                all.wait();
                            }
                            catch(InterruptedException e) {
                            }
                        }
                        keeper = null;
                    }
                }
            };
            keeper.setDaemon(false);
            keeper.start();
        }
    }

    void remove(boolean permanent) {
        synchronized(all) {
            if(!permanent && --keeping == 0) all.notifyAll();
        }
        release();
    }

    private static int callsNow;

    void calls(int change) {
        synchronized(all) {
            callsNow += change;
            if(callsNow == 0) all.notifyAll();
        }
    }

    public void run() {
        for(;;) {
            Socket s = null;
            try {
                s = socket.accept();
                new Server(this, s).start();
            }
            catch(Throwable e) {
                if(s != null) {
                    try {
                        s.close();
                    }
                    catch(IOException x) {
                    }
                }
                synchronized(all) {
                    if(closed) return;
                }
                if(!(e instanceof IOException)) System.err.println("RMI: no thread for a client: " + e);
                RMIFailureHandler h = RMISocketFactory.getFailureHandler();
                if(h != null && e instanceof Exception && !h.failure((Exception)e)) return;
                // No memory, no sockets: perhaps later
                try {
                    Thread.sleep(2000);
                }
                catch(InterruptedException x) {
                }
            }
        }
    }

    // ----- one client -----

    private static final ThreadLocal current = new ThreadLocal();

    static String clientHost() throws ServerNotActiveException {
        Connection c = (Connection)current.get();
        if(c == null) throw new ServerNotActiveException("not in a remote call");
        return c.clientHost;
    }

    /** Is the client on this computer? */
    static boolean clientIsLocal() {
        Connection c = (Connection)current.get();
        return c == null || c.clientHost.startsWith("127.") || c.clientHost.equals(c.localAddress());
    }

    private static int number;

    private static synchronized int nextNumber() {
        return ++number;
    }

    /** Answers the calls that come through one connection */
    private static final class Server extends Thread {
        private final Listener listener;
        private final Connection connection;

        Server(Listener listener, Socket socket) throws IOException {
            super("RMI TCP Connection(" + nextNumber() + ")-" + socket.getInetAddress().getHostAddress());
            this.listener = listener;
            connection = new Connection(null, socket);
            connection.clientHost = socket.getInetAddress().getHostAddress();
            setDaemon(true);
        }

        public void run() {
            current.set(connection);
            try {
                serve();
            }
            catch(IOException e) {
                // the client is gone
            }
            catch(Throwable e) {
                System.err.println("RMI: " + e);
            }
            finally {
                connection.close();
            }
        }

        private void serve() throws IOException {
            DataInputStream in = connection.in;
            connection.socket.setSoTimeout(60000);
            if(in.readInt() != Connection.MAGIC) return;
            in.readShort();
            int protocol = Connection.readByte(in);
            if(protocol != Connection.STREAM && protocol != Connection.SINGLE) {
                connection.out.writeByte(Connection.NOT_SUPPORTED);
                connection.send();
                return;
            }
            if(protocol == Connection.STREAM) {
                connection.out.writeByte(Connection.ACK);
                connection.out.writeUTF(connection.clientHost);
                connection.out.writeInt(connection.socket.getPort());
                connection.send();
                in.readUTF();
                in.readInt();
            }
            connection.socket.setSoTimeout(2 * 60 * 60 * 1000);
            for(;;) {
                int b = in.read();
                if(b == Connection.CALL) {
                    if(!call() || protocol == Connection.SINGLE) return;
                }
                else if(b == Connection.PING) {
                    connection.out.writeByte(Connection.PING_ACK);
                    connection.send();
                }
                else if(b == Connection.DGC_ACK) Acks.received(UID.read(in));
                else return;
            }
        }

        /** Returns false if the connection cannot be used any more */
        private boolean call() throws IOException {
            MarshalInput in = new MarshalInput(connection.in);
            Call call = new Call(connection, in);
            ObjID id = ObjID.read(in);
            int number = in.readInt();
            long hash = in.readLong();
            if(id.equals(DGC.ID)) {
                try {
                    DGC.dispatch(call, number, hash);
                    call.releaseOutputStream();
                    return true;
                }
                catch(IOException e) {
                    throw e;
                }
                catch(Exception e) {
                    return answer(call, e, false);
                }
            }
            Target target = Target.find(id);
            Remote obj = target == null ? null : target.enter(listener);
            if(obj == null) return answer(call, new NoSuchObjectException("no such object in table"), false);
            ClassLoader old = getContextClassLoader();
            try {
                setContextClassLoader(target.threadLoader);
                in.loader = obj.getClass().getClassLoader();
                return dispatch(call, target, obj, number, hash);
            }
            finally {
                setContextClassLoader(old);
                target.leave();
            }
        }

        private boolean dispatch(Call call, Target target, Remote obj, int number, long hash) throws IOException {
            try {
                if(number >= 0) {
                    // Java 1.1
                    if(obj instanceof RegistryImpl) ((RegistryImpl)obj).dispatch(call, number, hash);
                    else if(target.skeleton != null) target.skeleton.dispatch(obj, call, number, hash);
                    else throw new UnmarshalException("skeleton class not found but required for client version");
                    if(RemoteServer.getLog() != null) log(obj, "method " + number);
                    call.releaseOutputStream();
                    return true;
                }
                Method m = target.method(obj, hash);
                if(m == null) throw new UnmarshalException("unrecognized method hash: method not supported by remote object");
                Class[] types = m.getParameterTypes();
                Object[] args = new Object[types.length];
                try {
                    for(int i = 0; i < args.length; i++) args[i] = Marshal.read(call.getInputStream(), types[i]);
                }
                catch(IOException e) {
                    throw new UnmarshalException("error unmarshalling arguments", e);
                }
                catch(ClassNotFoundException e) {
                    throw new UnmarshalException("error unmarshalling arguments", e);
                }
                finally {
                    call.releaseInputStream();
                }
                call.complete = true;
                if(RemoteServer.getLog() != null) log(obj, m.toString());
                Object result;
                try {
                    result = m.invoke(obj, args);
                }
                catch(InvocationTargetException e) {
                    throw e.getTargetException();
                }
                try {
                    java.io.ObjectOutput out = call.getResultStream(true);
                    if(m.getReturnType() != Void.TYPE) Marshal.write(out, m.getReturnType(), result);
                    call.releaseOutputStream();
                }
                catch(IOException e) {
                    throw new MarshalException("error marshalling return", e);
                }
                return true;
            }
            catch(Throwable e) {
                if(RemoteServer.getLog() != null) log(obj, "exception: " + e);
                Exception x;
                if(e instanceof Error) x = new ServerError("Error occurred in server thread", (Error)e);
                else if(e instanceof RemoteException) x = new ServerException("RemoteException occurred in server thread", (Exception)e);
                else x = (Exception)e;
                // (a skeleton reads all before it calls the object)
                return answer(call, x, call.complete || target.skeleton != null && !(e instanceof RemoteException));
            }
        }

        /** Sends an exception instead of a result */
        private boolean answer(Call call, Exception e, boolean good) throws IOException {
            if(!call.undo()) return false;
            try {
                call.getResultStream(false).writeObject(e);
            }
            catch(IOException x) {
                // An exception with an object that is not serializable
                if(!call.undo()) return false;
                call.getResultStream(false).writeObject(new ServerException("RemoteException occurred in server thread",
                    new MarshalException("error marshalling return", x)));
            }
            call.releaseOutputStream();
            return good;
        }

        private void log(Remote obj, String text) {
            RemoteServer.getLog().println(getName() + ": [" + connection.clientHost + ": " + obj.getClass().getName() + ": " + text + "]");
        }
    }
}

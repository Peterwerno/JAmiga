/*
 * Channel.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.rmi.RemoteException;
import java.util.ArrayList;
import java.util.HashMap;

/** The connections to one server, and the objects there that this VM knows. */
final class Channel {
    /** All channels by their Endpoint */
    private static final HashMap channels = new HashMap();

    /** Unused connections are kept so long (ms) */
    static final long KEEP = 15000;

    final Endpoint endpoint;
    private final ArrayList idle = new ArrayList();
    /** ObjID -> References.Entry; belongs to the lock of the channel */
    final HashMap objects = new HashMap();

    private Channel(Endpoint endpoint) {
        this.endpoint = endpoint;
    }

    static Channel get(Endpoint endpoint) {
        synchronized(channels) {
            Channel c = (Channel)channels.get(endpoint);
            if(c == null) channels.put(endpoint, c = new Channel(endpoint));
            return c;
        }
    }

    static Channel[] all() {
        synchronized(channels) {
            return (Channel[])channels.values().toArray(new Channel[channels.size()]);
        }
    }

    /** An open connection: one that was used before, or a new one */
    Connection open() throws RemoteException {
        for(;;) {
            Connection c;
            synchronized(idle) {
                if(idle.isEmpty()) break;
                c = (Connection)idle.remove(idle.size() - 1);
            }
            // The server may have gone meanwhile
            long unused = System.currentTimeMillis() - c.time;
            if(unused >= 0 && unused < KEEP && (unused < 1000 || c.ping())) return c;
            c.close();
        }
        String host = endpoint.host();
        java.net.Socket socket;
        try {
            socket = endpoint.connect();
        }
        catch(java.net.UnknownHostException e) {
            throw new java.rmi.UnknownHostException("Unknown host: " + host, e);
        }
        catch(java.net.ConnectException e) {
            throw new java.rmi.ConnectException("Connection refused to host: " + host, e);
        }
        catch(IOException e) {
            throw new java.rmi.ConnectIOException("Exception creating connection to: " + host, e);
        }
        Connection c = null;
        try {
            // As long as nobody has answered, it may be something else
            int timeout = socket.getSoTimeout();
            socket.setSoTimeout(60000);
            c = new Connection(this, socket);
            c.hello();
            socket.setSoTimeout(timeout);
            return c;
        }
        catch(IOException e) {
            try {
                socket.close();
            }
            catch(IOException x) {
            }
            if(e instanceof RemoteException) throw (RemoteException)e;
            throw new java.rmi.ConnectIOException("error during JRMP connection establishment", e);
        }
    }

    /** After a call: the connection can be used again */
    void free(Connection c) {
        c.time = System.currentTimeMillis();
        synchronized(idle) {
            idle.add(c);
        }
        Reaper.watch();
    }

    /** Closes the connections that nobody has used for a while. Returns the number of the others */
    int closeIdle(long now) {
        ArrayList old = new ArrayList();
        int left;
        synchronized(idle) {
            for(int i = idle.size() - 1; i >= 0; i--) {
                long unused = now - ((Connection)idle.get(i)).time;
                if(unused < 0 || unused >= KEEP) old.add(idle.remove(i));
            }
            left = idle.size();
        }
        for(int i = 0; i < old.size(); i++) ((Connection)old.get(i)).close();
        return left;
    }
}

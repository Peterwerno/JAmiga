/*
 * Call.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.ObjectInput;
import java.io.ObjectOutput;
import java.io.StreamCorruptedException;
import java.rmi.MarshalException;
import java.rmi.RemoteException;
import java.rmi.UnmarshalException;
import java.rmi.server.ObjID;
import java.rmi.server.RemoteCall;
import java.rmi.server.UID;
import java.util.ArrayList;

/** One call: the client sends it with executeCall(), the server answers with getResultStream(). */
final class Call implements RemoteCall {
    private Connection connection;
    /** Client: the connection is in order after the call */
    private boolean reuse = true;
    private final boolean server;
    private MarshalOutput out;
    private MarshalInput in;
    /** Server: all arguments are read, so the next call can follow whatever happens */
    boolean complete;
    /** Of the result */
    private UID ackID;
    /** Searches the classes of the result */
    ClassLoader loader;

    /** Client */
    Call(Connection connection, ObjID id, int number, long hash) throws RemoteException {
        this.connection = connection;
        server = false;
        try {
            connection.out.writeByte(Connection.CALL);
            out = new MarshalOutput(connection.out, connection, false);
            id.write(out);
            out.writeInt(number);
            out.writeLong(hash);
        }
        catch(IOException e) {
            connection.close();
            throw new MarshalException("error marshalling call header", e);
        }
    }

    /** Server */
    Call(Connection connection, MarshalInput in) {
        this.connection = connection;
        this.in = in;
        server = true;
    }

    public ObjectOutput getOutputStream() throws IOException {
        return out;
    }

    public void releaseOutputStream() throws IOException {
        if(server && out == null) return;
        out.flush();
        if(server && !out.kept.isEmpty()) Acks.add(ackID, out.kept);
        connection.send();
        out = null;
    }

    public ObjectInput getInputStream() throws IOException {
        return in;
    }

    public void releaseInputStream() throws IOException {
        if(in == null) return;
        MarshalInput i = in;
        in = null;
        i.done();
        if(!server && i.wantsAck) connection.acknowledge(ackID);
    }

    public ObjectOutput getResultStream(boolean success) throws IOException, StreamCorruptedException {
        if(out != null) throw new StreamCorruptedException("result already in progress");
        connection.out.writeByte(Connection.RETURN);
        out = new MarshalOutput(connection.out, connection, true);
        out.writeByte(success ? Connection.NORMAL : Connection.EXCEPTIONAL);
        ackID = new UID();
        ackID.write(out);
        return out;
    }

    /** Server: forgets a result that could not be written. Returns false if a part of it was sent */
    boolean undo() {
        boolean ok = connection.undo();
        out = null;
        return ok;
    }

    public void executeCall() throws Exception {
        try {
            releaseOutputStream();
        }
        catch(IOException e) {
            reuse = false;
            throw new MarshalException("error marshalling arguments", e);
        }
        int kind;
        try {
            int b = Connection.readByte(connection.in);
            if(b != Connection.RETURN) {
                reuse = false;
                throw new UnmarshalException("Transport return code invalid");
            }
            in = new MarshalInput(connection.in);
            in.loader = loader;
            kind = in.readByte();
            ackID = UID.read(in);
        }
        catch(UnmarshalException e) {
            throw e;
        }
        catch(IOException e) {
            reuse = false;
            throw new UnmarshalException("Error unmarshaling return header", e);
        }
        if(kind == Connection.NORMAL) return;
        Object e;
        try {
            e = in.readObject();
        }
        catch(Exception x) {
            reuse = false;
            throw new UnmarshalException("Error unmarshaling return", x);
        }
        if(!(e instanceof Exception)) {
            reuse = false;
            throw new UnmarshalException("Return type not Exception");
        }
        releaseInputStream();
        // After these the server may not have read all of the arguments
        if(e instanceof RemoteException) reuse = false;
        thrown = (Exception)e;
        if(thrown.getStackTrace().length == 0) thrown.fillInStackTrace();
        throw thrown;
    }

    /** The exception that came from the server */
    private Exception thrown;

    /** The call has ended with an exception: is the connection still good? */
    void failed(Throwable e) {
        if(e != thrown) reuse = false;
    }

    public void done() {
        Connection c = connection;
        connection = null;
        if(c == null) return;
        if(reuse) c.channel.free(c);
        else c.close();
    }
}

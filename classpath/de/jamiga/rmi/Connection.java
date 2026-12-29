/*
 * Connection.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.BufferedInputStream;
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.Socket;
import java.rmi.server.UID;

/**
 * A connection of the JRMP protocol, at the side of the client or of the
 * server. It carries one call after the other.
 */
final class Connection {
    static final int MAGIC = 0x4a524d49;        // "JRMI"
    static final int VERSION = 2;
    static final int STREAM = 0x4b;             // protocols
    static final int SINGLE = 0x4c;
    static final int ACK = 0x4e;
    static final int NOT_SUPPORTED = 0x4f;
    static final int CALL = 0x50;               // messages
    static final int RETURN = 0x51;
    static final int PING = 0x52;
    static final int PING_ACK = 0x53;
    static final int DGC_ACK = 0x54;
    static final int NORMAL = 1;                // results
    static final int EXCEPTIONAL = 2;

    /**
     * Collects a message, so that a call costs one access to the TCP/IP stack
     * (3 to 8 ms on an A1200), and so that nothing was sent yet when an object
     * turns out not to be serializable. Large messages go out in pieces.
     */
    private final class Buffer extends OutputStream {
        private byte[] buf = new byte[512];
        private int count;
        boolean sent;

        public void write(int b) throws IOException {
            if(count == buf.length) more(1);
            buf[count++] = (byte)b;
        }

        public void write(byte[] b, int off, int len) throws IOException {
            if(count + len > buf.length) more(len);
            if(len > buf.length) {
                sent = true;
                raw.write(b, off, len);
                return;
            }
            System.arraycopy(b, off, buf, count, len);
            count += len;
        }

        private void more(int len) throws IOException {
            if(count + len <= MAX) {
                byte[] larger = new byte[Math.min(MAX, Math.max(2 * buf.length, count + len))];
                System.arraycopy(buf, 0, larger, 0, count);
                buf = larger;
            }
            else send();
        }

        /** (flush() does nothing: object streams call it often) */
        void send() throws IOException {
            if(count == 0) return;
            sent = true;
            raw.write(buf, 0, count);
            count = 0;
        }
    }

    private static final int MAX = 8192;

    final Socket socket;
    /** null at the side of the server */
    final Channel channel;
    final DataInputStream in;
    private final OutputStream raw;
    private final Buffer buffer = new Buffer();
    final DataOutputStream out = new DataOutputStream(buffer);
    /** Of the client, at the side of the server */
    String clientHost;
    /** When it was used last */
    long time;

    Connection(Channel channel, Socket socket) throws IOException {
        this.channel = channel;
        this.socket = socket;
        try {
            socket.setTcpNoDelay(true);
        }
        catch(IOException e) {
            // (a factory may have sockets of another kind)
        }
        InputStream s = socket.getInputStream();
        in = new DataInputStream(new BufferedInputStream(s, 1024));
        raw = socket.getOutputStream();
    }

    /** The client says hello */
    void hello() throws IOException {
        out.writeInt(MAGIC);
        out.writeShort(VERSION);
        out.writeByte(STREAM);
        send();
        int answer = in.read();
        if(answer != ACK) throw new java.rmi.ConnectIOException(answer == NOT_SUPPORTED ? "JRMP StreamProtocol not supported by server" : "non-JRMP server at remote endpoint");
        in.readUTF();
        in.readInt();
        // This goes with the first call
        out.writeUTF(Endpoint.localHost());
        out.writeInt(0);
    }

    /** Forgets what was not sent yet. Returns false if a part of the message is on its way */
    boolean undo() {
        buffer.count = 0;
        return !buffer.sent;
    }

    void send() throws IOException {
        out.flush();
        buffer.send();
        buffer.sent = false;
        raw.flush();
    }

    /** Is the server still there? */
    boolean ping() {
        try {
            out.writeByte(PING);
            send();
            return in.read() == PING_ACK;
        }
        catch(IOException e) {
            return false;
        }
    }

    /** Tells the server that the references in its result have arrived */
    void acknowledge(UID id) {
        try {
            out.writeByte(DGC_ACK);
            id.write(out);
            send();
        }
        catch(IOException e) {
            // it frees them after a while anyway
        }
    }

    String localAddress() {
        InetAddress a = socket.getLocalAddress();
        return a == null ? null : a.getHostAddress();
    }

    void close() {
        try {
            socket.close();
        }
        catch(IOException e) {
        }
    }

    static int readByte(DataInputStream in) throws IOException {
        int b = in.read();
        if(b < 0) throw new EOFException();
        return b;
    }
}

/*
 * RemoteServer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import java.io.OutputStream;
import java.io.PrintStream;

/** The base of remote objects. */
public abstract class RemoteServer extends RemoteObject {
    private static final long serialVersionUID = -4100238210092549637L;

    private static volatile PrintStream log = Boolean.getBoolean("java.rmi.server.logCalls") ? System.err : null;

    protected RemoteServer() {
    }

    protected RemoteServer(RemoteRef ref) {
        super(ref);
    }

    /** The host whose call this thread is answering */
    public static String getClientHost() throws ServerNotActiveException {
        return new de.jamiga.rmi.UnicastServerRef().getClientHost();
    }

    /** All calls are written there, null: nowhere */
    public static void setLog(OutputStream out) {
        log = out == null ? null : out instanceof PrintStream ? (PrintStream)out : new PrintStream(out, true);
    }

    public static PrintStream getLog() {
        return log;
    }
}

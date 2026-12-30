/*
 * LogStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.rmi.server;

import java.io.IOException;
import java.io.OutputStream;
import java.io.PrintStream;
import java.util.Date;
import java.util.Hashtable;

/**
 * A log: each line starts with its name, the time and the thread.
 *
 * @deprecated
 */
public class LogStream extends PrintStream {
    public static final int SILENT = 0;
    public static final int BRIEF = 10;
    public static final int VERBOSE = 20;

    private static final Hashtable known = new Hashtable();
    private static PrintStream defaultStream = System.err;

    private final String name;
    private OutputStream logOut;
    private boolean lineStart = true;

    private LogStream(String name, OutputStream out) {
        super(out);
        this.name = name;
        logOut = out;
    }

    public static LogStream log(String name) {
        synchronized(known) {
            LogStream s = (LogStream)known.get(name);
            if(s == null) known.put(name, s = new LogStream(name, defaultStream));
            return s;
        }
    }

    public static synchronized PrintStream getDefaultStream() {
        return defaultStream;
    }

    public static synchronized void setDefaultStream(PrintStream newDefault) {
        defaultStream = newDefault;
    }

    public synchronized OutputStream getOutputStream() {
        return logOut;
    }

    public synchronized void setOutputStream(OutputStream out) {
        logOut = out;
    }

    public void write(int b) {
        write(new byte[] {(byte)b}, 0, 1);
    }

    public synchronized void write(byte[] b, int off, int len) {
        if(len < 0) throw new ArrayIndexOutOfBoundsException(len);
        try {
            int end = off + len;
            for(int i = off; i < end; i = off) {
                while(i < end && b[i++] != 10);
                if(lineStart) logOut.write((name + ":" + new Date() + ":" + Thread.currentThread().getName() + ":").getBytes());
                logOut.write(b, off, i - off);
                lineStart = b[i - 1] == 10;
                off = i;
            }
            logOut.flush();
        }
        catch(IOException e) {
            setError();
        }
    }

    public String toString() {
        return name;
    }

    public static int parseLevel(String s) {
        if(s == null || s.length() < 1) return -1;
        try {
            return Integer.parseInt(s);
        }
        catch(NumberFormatException e) {
        }
        if("SILENT".startsWith(s.toUpperCase(java.util.Locale.ENGLISH))) return SILENT;
        if("BRIEF".startsWith(s.toUpperCase(java.util.Locale.ENGLISH))) return BRIEF;
        if("VERBOSE".startsWith(s.toUpperCase(java.util.Locale.ENGLISH))) return VERBOSE;
        return -1;
    }
}

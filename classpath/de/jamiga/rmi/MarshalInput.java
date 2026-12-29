/*
 * MarshalInput.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.io.IOException;
import java.io.InputStream;
import java.io.ObjectInputStream;
import java.io.ObjectStreamClass;
import java.rmi.server.RMIClassLoader;
import java.util.ArrayList;

/** Reads what MarshalOutput, or that of another Java, has written. */
class MarshalInput extends ObjectInputStream {
    /** Searches the classes first, null: only the thread's loader */
    ClassLoader loader;
    /** The references that have arrived (UnicastRef), until done() */
    private ArrayList references;
    /** The server waits for a sign that they have arrived */
    boolean wantsAck;

    MarshalInput(InputStream in) throws IOException {
        super(in);
    }

    protected Class resolveClass(ObjectStreamClass c) throws IOException, ClassNotFoundException {
        String location = readLocation();
        String name = c.getName();
        try {
            return RMIClassLoader.loadClass(location, name, loader);
        }
        catch(ClassNotFoundException e) {
            Class p = primitive(name);
            if(p == null) throw e;
            return p;
        }
    }

    private static Class primitive(String name) {
        Class[] all = {Boolean.TYPE, Byte.TYPE, Character.TYPE, Short.TYPE, Integer.TYPE, Long.TYPE, Float.TYPE, Double.TYPE, Void.TYPE};
        for(int i = 0; i < all.length; i++) if(all[i].getName().equals(name)) return all[i];
        return null;
    }

    protected Class resolveProxyClass(String[] interfaces) throws IOException, ClassNotFoundException {
        return RMIClassLoader.loadProxyClass(readLocation(), interfaces, loader);
    }

    String readLocation() throws IOException, ClassNotFoundException {
        return (String)readObject();
    }

    /** Called for each reference that was read, with its last byte */
    void arrived(UnicastRef ref, boolean ack) {
        if(references == null) references = new ArrayList();
        references.add(ref);
        wantsAck |= ack;
    }

    /** All is read: tells the servers of the references that this VM has them */
    void done() {
        if(references == null) return;
        ArrayList list = references;
        references = null;
        References.arrived(list);
    }
}

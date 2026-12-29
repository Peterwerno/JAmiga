/*
 * Exports.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.rmi.NoSuchObjectException;
import java.rmi.Remote;

/** What java.rmi.server needs to know about the objects that others can call. */
public final class Exports {
    private Exports() {
    }

    public static Remote stub(Remote obj) throws NoSuchObjectException {
        Target t = obj == null ? null : Target.find(obj);
        if(t == null) throw new NoSuchObjectException("object not exported");
        return t.stub;
    }

    public static boolean unexport(Remote obj, boolean force) throws NoSuchObjectException {
        return Target.unexport(obj, force);
    }

    /** The number of a method in a call */
    public static long hash(java.lang.reflect.Method m) {
        return Marshal.knownHash(m);
    }
}

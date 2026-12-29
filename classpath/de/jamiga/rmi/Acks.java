/*
 * Acks.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.rmi.server.UID;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;

/**
 * Remote objects in the results of calls. They must live until the client has
 * them and has said so to the garbage collector.
 */
final class Acks {
    private static final long TIME = 300000;
    /** UID -> Object[] {what is kept, Long: until when} */
    private static final HashMap waiting = new HashMap();

    private Acks() {
    }

    static synchronized void add(UID id, ArrayList objects) {
        waiting.put(id, new Object[] {objects, new Long(System.currentTimeMillis() + TIME)});
    }

    static synchronized void received(UID id) {
        waiting.remove(id);
    }

    static synchronized boolean any() {
        return !waiting.isEmpty();
    }

    static synchronized void check(long now) {
        for(Iterator i = waiting.values().iterator(); i.hasNext(); )
            if(((Long)((Object[])i.next())[1]).longValue() < now) i.remove();
    }
}

/*
 * References.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.lang.ref.PhantomReference;
import java.rmi.server.ObjID;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;

/**
 * The references of this VM to objects of others. The first one for an object
 * is reported to its VM, and so is it when the garbage collector has found
 * the last one.
 */
final class References {
    /** An object with at least one reference; belongs to Channel.objects */
    private static final class Entry {
        int count;
        /** When it must be reported again; 0: could not be reported yet */
        long renew;
    }

    /** Tells when one UnicastRef is gone */
    private static final class Tracker extends PhantomReference {
        final Channel channel;      // null: the object is in this VM
        final ObjID id;

        Tracker(UnicastRef ref, Channel channel) {
            super(ref, Reaper.queue);
            this.channel = channel;
            id = ref.id;
        }
    }

    /** The trackers must stay reachable themselves */
    private static final HashSet trackers = new HashSet();
    /** ObjID -> Entry for objects in this VM, which need no messages */
    private static final HashMap own = new HashMap();
    private static long sequence;

    private References() {
    }

    private static synchronized long next() {
        return ++sequence;
    }

    static boolean any() {
        synchronized(trackers) {
            return !trackers.isEmpty();
        }
    }

    /** UnicastRef objects that came from another VM */
    static void arrived(ArrayList refs) {
        while(!refs.isEmpty()) {
            Endpoint e = ((UnicastRef)refs.get(0)).endpoint;
            ArrayList same = new ArrayList();
            for(int i = 0; i < refs.size(); ) {
                if(((UnicastRef)refs.get(i)).endpoint.equals(e)) same.add(refs.remove(i));
                else i++;
            }
            arrived(e, same);
        }
        Reaper.watch();
    }

    private static void arrived(Endpoint endpoint, ArrayList refs) {
        Channel channel = Channel.get(endpoint);
        ArrayList fresh = new ArrayList();
        // The other threads wait: they must not use an object that its VM
        // does not know about yet
        synchronized(channel.objects) {
            for(int i = 0; i < refs.size(); i++) {
                UnicastRef r = (UnicastRef)refs.get(i);
                boolean here = Target.find(r.id) != null;
                Tracker t = new Tracker(r, here ? null : channel);
                synchronized(trackers) {
                    trackers.add(t);
                }
                if(here) {
                    count(own, r.id);
                    // (no renewing: it ends with this VM)
                    Target.dirty(new ObjID[] {r.id}, next(), DGC.VM, Long.MAX_VALUE);
                }
                else if(count(channel.objects, r.id)) fresh.add(r.id);
            }
            if(!fresh.isEmpty()) report(channel, fresh);
        }
    }

    private static boolean count(HashMap map, ObjID id) {
        synchronized(map) {
            Entry e = (Entry)map.get(id);
            boolean first = e == null;
            if(first) map.put(id, e = new Entry());
            e.count++;
            return first;
        }
    }

    /** (with the lock of channel.objects) */
    private static void report(Channel channel, ArrayList ids) {
        long renew = 0;
        try {
            long time = DGC.dirty(channel, (ObjID[])ids.toArray(new ObjID[ids.size()]), next());
            renew = System.currentTimeMillis() + time / 2;
        }
        catch(Exception e) {
            // The Reaper tries it again. A call will tell the program what is wrong
        }
        for(int i = 0; i < ids.size(); i++) {
            Entry e = (Entry)channel.objects.get(ids.get(i));
            if(e != null) e.renew = renew;
        }
    }

    static boolean isTracker(Object reference) {
        return reference instanceof Tracker;
    }

    /** The garbage collector has found one */
    static void collected(Object reference) {
        Tracker t = (Tracker)reference;
        t.clear();
        synchronized(trackers) {
            trackers.remove(t);
        }
        HashMap map = t.channel == null ? own : t.channel.objects;
        synchronized(map) {
            Entry e = (Entry)map.get(t.id);
            if(e == null || --e.count > 0) return;
            map.remove(t.id);
            ObjID[] ids = {t.id};
            if(t.channel == null) Target.clean(ids, next(), DGC.VM, false);
            else {
                try {
                    // Not reported for sure: the server must not take a late message for a new one
                    DGC.clean(t.channel, ids, next(), e.renew == 0);
                }
                catch(Exception x) {
                    // The other side notices it after ten minutes
                }
            }
        }
    }

    /** Reports the references again before their time is over */
    static void renew(long now) {
        Channel[] all = Channel.all();
        for(int i = 0; i < all.length; i++) {
            synchronized(all[i].objects) {
                ArrayList ids = new ArrayList();
                boolean due = false;
                for(Iterator k = all[i].objects.keySet().iterator(); k.hasNext(); ) {
                    Object id = k.next();
                    ids.add(id);
                    long renew = ((Entry)all[i].objects.get(id)).renew;
                    due |= renew <= now;
                }
                if(due) report(all[i], ids);
            }
        }
    }
}

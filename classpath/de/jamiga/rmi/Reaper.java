/*
 * Reaper.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.rmi;

import java.lang.ref.Reference;
import java.lang.ref.ReferenceQueue;

/**
 * The one thread that cleans up: closes unused connections, notices objects
 * that the garbage collector has found, and repeats messages to the garbage
 * collectors of other VMs. It ends when there is nothing left to watch.
 */
final class Reaper extends Thread {
    /** For the references of Target and References */
    static final ReferenceQueue queue = new ReferenceQueue();
    private static Reaper running;
    /** Something new to watch */
    private static boolean news;

    private Reaper() {
        super(null, null, "RMI Reaper", Listener.SMALL);
        setDaemon(true);
    }

    static synchronized void watch() {
        news = true;
        if(running != null) return;
        running = new Reaper();
        running.start();
    }

    public void run() {
        long checked = System.currentTimeMillis();
        try {
            for(;;) {
                Reference r = queue.remove(5000);
                for(; r != null; r = queue.poll()) {
                    if(Target.isKey(r)) Target.collected(r);
                    else if(References.isTracker(r)) References.collected(r);
                }
                long now = System.currentTimeMillis();
                int open = 0;
                Channel[] all = Channel.all();
                for(int i = 0; i < all.length; i++) open += all[i].closeIdle(now);
                if(now - checked >= 20000 || now < checked) {
                    checked = now;
                    Target.checkLeases(now);
                    References.renew(now);
                    Acks.check(now);
                }
                synchronized(Reaper.class) {
                    if(!news && open == 0 && !Target.any() && !References.any() && !Acks.any()) {
                        running = null;
                        return;
                    }
                    news = false;
                }
            }
        }
        catch(InterruptedException e) {
        }
        finally {
            synchronized(Reaper.class) {
                if(running == this) running = null;
            }
        }
    }
}

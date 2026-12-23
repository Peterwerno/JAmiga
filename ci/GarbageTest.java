/*
 * GarbageTest.java - many threads that make garbage and check what they keep
 *
 * Makes far more garbage than an Amiga has memory (about 6 KB a round and thread): the VM must
 * collect it in time, whatever thread asks for memory, and must not free
 * anything in use. Also counts finalize() calls and expects an
 * OutOfMemoryError (not a dead system) when really everything is in use.
 * Usage: java GarbageTest [threads] [rounds]. Under vamos: 0 threads.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */
import java.util.*;

public class GarbageTest implements Runnable {
    static int errors = 0, finalized = 0, running = 0;
    static final Object lock = new Object();
    final int id, rounds;

    static class Dying {
        final int[] data = { 1, 2, 3 };
        protected void finalize() {
            if (data[0] + data[1] + data[2] != 6) error("finalize: data is gone");
            synchronized (lock) { finalized++; }
        }
    }

    GarbageTest(int id, int rounds) { this.id = id; this.rounds = rounds; }

    static void error(String s) {
        synchronized (lock) { errors++; }
        System.out.println("ERROR " + s);
    }

    public void run() {
        try { work(); }
        catch (Throwable t) { error("thread " + id + ": " + t); }
        if (id > 0) synchronized (lock) { running--; lock.notifyAll(); }
    }

    void work() {
        Vector keep = new Vector();
        Hashtable names = new Hashtable();
        for (int r = 0; r < rounds; r++) {
            byte[] big = new byte[2000];
            for (int i = 0; i < 2; i++) new int[10][30].toString();
            new Dying();
            String s = "t" + id + "-" + r;
            keep.addElement(s);
            names.put(s, new Integer(r));
            if (keep.size() > 50) names.remove(keep.remove(0));
            if (r % 50 == 0) check(keep, names, r);
            big[r % 2000] = 1;
        }
        check(keep, names, rounds - 1);
    }

    void check(Vector keep, Hashtable names, int r) {
        int first = r - keep.size() + 1;
        for (int i = 0; i < keep.size(); i++) {
            String want = "t" + id + "-" + (first + i);
            Object n = names.get(want);
            if (!want.equals(keep.elementAt(i)) || n == null || ((Integer) n).intValue() != first + i)
                error("thread " + id + " round " + r + ": " + keep.elementAt(i) + " / " + n + " for " + want);
        }
    }

    public static void main(String[] args) throws Exception {
        int threads = args.length > 0 ? Integer.parseInt(args[0]) : 3;
        int rounds = args.length > 1 ? Integer.parseInt(args[1]) : 1000;
        if (threads == 0) new GarbageTest(0, rounds).run();
        synchronized (lock) { running = threads; }
        for (int i = 1; i <= threads; i++) new Thread(new GarbageTest(i, rounds)).start();
        synchronized (lock) { while (running > 0) lock.wait(); }
        System.out.println("finalized: " + finalized);
        if (finalized < rounds / 2) error("finalize() was called too rarely");

        Vector all = new Vector();
        try {
            for (;;) all.addElement(new byte[20000]);
        }
        catch (OutOfMemoryError e) {
            int n = all.size();
            all = null;
            System.out.println("OutOfMemoryError after " + n + " blocks");
        }
        for (int i = 0; i < 100; i++) all = new Vector(100);    // works again
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }
}

/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Threads that sleep, wait or compute hold objects that nobody else knows,
 * while others make garbage: the garbage collector has to find them on the
 * stacks and in the registers of all threads.
 *   java HoldTest [seconds]
 */
import java.lang.ref.WeakReference;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.TreeMap;

public class HoldTest extends Thread {
    static volatile boolean stop;
    static final TreeMap faults = new TreeMap();
    static final ArrayList pool = new ArrayList();
    static int result;

    static class Box {
        int a, b, c, d;
        void set(int n) { a = n; b = n + 1; c = n + 2; d = n + 3; }
        boolean is(int n) { return a == n && b == n + 1 && c == n + 2 && d == n + 3; }
    }

    int rounds;

    HoldTest(String name) { super(name); }

    void fault(String what) {
        String key = getName() + ": " + what;
        synchronized(faults) {
            Integer n = (Integer)faults.get(key);
            faults.put(key, new Integer(n == null ? 1 : n.intValue() + 1));
        }
    }

    /* Taken out of the list, only this thread knows the box */
    static Box fetch() {
        synchronized(pool) { return pool.isEmpty() ? new Box() : (Box)pool.remove(pool.size() - 1); }
    }

    void work(int n) throws Exception {
        if(getName().equals("sleep")) Thread.sleep(40);
        else if(getName().equals("wait")) {
            Object o = new Object();
            synchronized(o) { o.wait(40); }
        }
        else {
            for(int i = 0; i < 200000; i++) n = n * 31 + i;
            result = n;
        }
    }

    void hold(int n) throws Exception {
        int[] a = { n, ~n };
        Box box = fetch();
        box.set(n);
        WeakReference weak = new WeakReference(a);
        work(n);
        if(weak.get() != a) fault("reference cleared");
        if(a.length != 2 || a[0] != n || a[1] != ~n) fault("array changed");
        if(!box.is(n)) fault("object changed");
        synchronized(pool) { pool.add(box); }
    }

    public void run() {
        try {
            for(int n = 1; !stop; n++) {
                hold(n);
                rounds = n;
            }
        } catch(Throwable t) {
            fault(t.toString());
        }
    }

    public static void main(String[] args) throws Exception {
        int seconds = args.length > 0 ? Integer.parseInt(args[0]) : 10;
        HoldTest[] threads = { new HoldTest("sleep"), new HoldTest("wait"), new HoldTest("compute") };
        Object[] keep = new Object[200];
        int i, n, errors = 0;

        for(i = 0; i < threads.length; i++) threads[i].start();
        long end = System.currentTimeMillis() + seconds * 1000L;
        for(n = 0; System.currentTimeMillis() < end; n++) {
            for(i = 0; i < 5000; i++) {
                if((i & 1) == 0) {
                    Box box = new Box();
                    box.set(-10);
                    keep[i % 200] = box;
                }
                else keep[i % 200] = new int[] { -5, -6 };
            }
            if(n % 4 == 0) System.gc();
        }
        stop = true;
        for(i = 0; i < threads.length; i++) {
            threads[i].join();
            System.out.println(threads[i].getName() + ": " + threads[i].rounds + " rounds");
            if(threads[i].rounds == 0) threads[i].fault("no round");
        }
        for(Iterator it = faults.keySet().iterator(); it.hasNext();) {
            Object key = it.next();
            System.out.println("WRONG " + key + ", " + faults.get(key) + " times");
            errors += ((Integer)faults.get(key)).intValue();
        }
        System.out.println(errors == 0 ? "ALL OK" : errors + " errors");
    }
}

/*
 * RefTest.java - weak, soft and phantom references
 *
 * Usage: java RefTest [threads] [large] [time]. Prints the same as with the
 * JDK (there with -Xmx32m, or it takes long until the memory is full).
 * "threads" also waits for a ReferenceQueue in other threads, "large" has a
 * cache with large arrays: both only in FS-UAE, vamos has no threads and
 * does not get large blocks back. "time"
 * measures.
 *
 * The VM takes everything on the stack that looks like an object for one, so
 * a few objects may stay for longer: the tests make many and allow that.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */
import java.lang.ref.*;
import java.util.*;

public class RefTest {
    static int errors = 0;
    static final int N = 50, LEFT = 5;

    static void check(String what, boolean ok) {
        System.out.println((ok ? "ok    " : "ERROR ") + what);
        if (!ok) errors++;
    }

    static class Thing {
        final int id;
        final int[] data;
        Thing other;
        Thing(int id) { this.id = id; data = new int[] { id, id + 1, id + 2 }; }
        boolean good() { return data.length == 3 && data[0] == id && data[1] == id + 1 && data[2] == id + 2; }
        public String toString() { return "Thing " + id; }
    }

    static int finalized = 0, weakSeen = 0, phantomEarly = 0;
    static Reference[] weakToDying = new Reference[N], phantomToDying = new Reference[N];

    static class Dying extends Thing {
        Dying(int id) { super(id); }
        protected void finalize() {
            finalized++;
            if (weakToDying[id].get() != null) weakSeen++;
            if (phantomToDying[id].isEnqueued()) phantomEarly++;
            if (!good()) check("the object in finalize() is complete", false);
        }
    }

    /** Two rounds and one for finalizers; also writes over old values on the stack. */
    static void gc() {
        for (int i = 0; i < 4; i++) {
            fill(30);
            System.gc();
            try { Thread.sleep(20); } catch (InterruptedException e) { }
        }
    }

    static int fill(int n) {
        Object a = null, b = null, c = null, d = null;
        return n == 0 ? 0 : fill(n - 1) + (a == b && c == d ? 1 : 0);
    }

    static Reference[] make(int kind, ReferenceQueue q, Thing[] keep) {
        Reference[] r = new Reference[N];
        for (int i = 0; i < N; i++) {
            Thing t = new Thing(i);
            if (i % 2 == 0) keep[i] = t;
            r[i] = kind == 0 ? new WeakReference(t, q) : kind == 1 ? (Reference) new SoftReference(t, q) : new PhantomReference(t, q);
        }
        return r;
    }

    static void weak() {
        ReferenceQueue q = new ReferenceQueue();
        Thing[] keep = new Thing[N];
        Reference[] r = make(0, q, keep);
        gc();
        int left = 0, lost = 0, enqueued = 0;
        for (int i = 0; i < N; i++) {
            Thing t = (Thing) r[i].get();
            if (keep[i] != null) { if (t != keep[i] || !t.good()) lost++; }
            else if (t != null) left++;
            if (r[i].isEnqueued()) enqueued++;
        }
        check("weak: objects in use stay", lost == 0);
        check("weak: the others go", left <= LEFT);
        check("weak: isEnqueued()", enqueued == N / 2 - left);
        int n = 0, wrong = 0;
        Reference p;
        while ((p = q.poll()) != null) {
            n++;
            if (p.get() != null || p.isEnqueued() || p.enqueue()) wrong++;
        }
        check("weak: all of them came to the queue", n == enqueued);
        check("weak: once, and are empty", wrong == 0);
        for (int i = 0; i < N; i++) keep[i] = null;
        gc();
        while (q.poll() != null) n++;
        check("weak: the rest goes later", n >= N - LEFT);
    }

    static void byHand() throws Exception {
        ReferenceQueue q = new ReferenceQueue();
        Thing t = new Thing(1);
        Reference r = new WeakReference(t, q);
        check("enqueue()", r.enqueue() && r.isEnqueued() && !r.enqueue());
        check("remove()", q.remove() == r && !r.isEnqueued() && q.poll() == null);
        Reference c = new WeakReference(t, q);
        c.clear();
        check("clear() does not enqueue", c.get() == null && !c.isEnqueued() && q.poll() == null);
        long start = System.currentTimeMillis();
        check("remove(100) with an empty queue", q.remove(100) == null);
        long took = System.currentTimeMillis() - start;
        check("remove(100) takes about 100 ms", took >= 60 && took < 3000);
        try { q.remove(-1); check("remove(-1)", false); }
        catch (IllegalArgumentException e) { check("remove(-1)", true); }
        check("no object", new WeakReference(null, q).get() == null && new SoftReference(null).get() == null);
        check("no queue", !new WeakReference(t, null).enqueue() && !new WeakReference(t).enqueue());
        check("a phantom has nothing", new PhantomReference(t, q).get() == null);
        Reference s = new WeakReference("a constant"), k = new WeakReference(RefTest.class);
        gc();
        check("constants and classes stay", s.get() == "a constant" && k.get() == RefTest.class);
        check("the object was in use", t.good());
    }

    static void makeDying(ReferenceQueue q) {
        for (int i = 0; i < N; i++) {
            Dying d = new Dying(i);
            weakToDying[i] = new WeakReference(d);
            phantomToDying[i] = new PhantomReference(d, q);
        }
    }

    static void phantom() {
        ReferenceQueue q = new ReferenceQueue();
        makeDying(q);
        gc();
        gc();
        int n = 0;
        while (q.poll() != null) n++;
        check("finalize() was called", finalized >= N - LEFT);
        check("weak references are empty before finalize()", weakSeen == 0);
        check("phantom references come after finalize()", phantomEarly == 0 && n >= N - LEFT && n <= finalized);
    }

    /** Fills a cache with n arrays of this size and looks at old ones meanwhile. */
    static void cache(int n, int size) {
        SoftReference[] cache = new SoftReference[n];
        int there = 0, wrong = 0;
        for (int i = 0; i < n; i++) {
            int[] data = new int[size];
            data[0] = data[size - 1] = i;
            cache[i] = new SoftReference(data);
            int look = i * 7 % (i + 1);
            int[] old = (int[]) cache[look].get();
            if (old != null && (old.length != size || old[0] != look || old[size - 1] != look)) wrong++;
        }
        for (int i = 0; i < n; i++) if (cache[i].get() != null) there++;
        check("soft: a cache larger than the memory", there > 0 && wrong == 0);
    }

    static void soft(boolean large) throws InterruptedException {
        ReferenceQueue q = new ReferenceQueue();
        Thing[] keep = new Thing[N];
        Reference[] r = make(1, q, keep);
        gc();
        int there = 0;
        for (int i = 0; i < N; i++) if (r[i].get() != null) there++;
        check("soft: stay while there is memory", there == N);
        // Far more than there is memory: the old ones have to go
        cache(14000, 120);
        if (large) cache(8000, 2500);
        Vector all = new Vector();
        try { for (;;) all.addElement(new byte[20000]); }
        catch (OutOfMemoryError e) { all = null; }
        there = 0;
        int lost = 0;
        for (int i = 0; i < N; i++) {
            if (keep[i] != null) { if (r[i].get() != keep[i]) lost++; }
            else if (r[i].get() != null) there++;
        }
        check("soft: all gone before an OutOfMemoryError", there <= LEFT);
        check("soft: objects in use stay", lost == 0);
        int n = 0;
        // (in the JDK a thread of its own puts them there, perhaps a bit later)
        while (n < N / 2 - there && q.remove(2000) != null) n++;
        while (q.poll() != null) n++;
        check("soft: queue", n == N / 2 - there);
    }

    static void addKeys(Map m, Vector keep) {
        for (int i = 0; i < 300; i++) {
            String key = new String("key " + i);
            m.put(key, new Thing(i));
            if (i % 10 == 0) keep.addElement(key);
        }
        m.put(null, "nothing");
    }

    static void map() {
        WeakHashMap m = new WeakHashMap();
        Vector keep = new Vector();
        addKeys(m, keep);
        check("WeakHashMap: complete", m.size() >= 31 && m.get("key 290").toString().equals("Thing 290"));
        gc();
        int size = m.size(), n = 0;
        check("WeakHashMap: keys without a use go", size >= 31 && size <= 31 + LEFT);
        for (Iterator i = m.entrySet().iterator(); i.hasNext(); ) {
            Map.Entry e = (Map.Entry) i.next();
            if (e.getKey() == null ? e.getValue().equals("nothing") : e.getKey().equals("key " + ((Thing) e.getValue()).id)) n++;
        }
        check("WeakHashMap: the rest is right", n >= 31 && n <= size);
        for (int i = 0; i < keep.size(); i++)
            if (((Thing) m.get(keep.elementAt(i))).id != i * 10) check("WeakHashMap: value " + i, false);
    }

    /**
     * Takes objects out of weak references at random and makes new ones that
     * refer to them, while garbage is collected: nothing may be freed that
     * can still be reached.
     */
    static void random(int rounds) throws InterruptedException {
        Random rnd = new Random(42);
        ReferenceQueue q = new ReferenceQueue();
        Reference[] refs = new Reference[400];
        Thing[] roots = new Thing[20];
        int wrong = 0, gone = 0;
        for (int i = 0; i < rounds; i++) {
            Reference r = refs[rnd.nextInt(refs.length)];
            Thing old = r == null ? null : (Thing) r.get(), t = new Thing(i);
            t.other = old;
            int depth = 0;
            for (Thing x = t; x != null; x = x.other) {
                if (!x.good()) wrong++;
                if (++depth == 20) x.other = null;
            }
            int at = rnd.nextInt(refs.length);
            refs[at] = rnd.nextInt(4) == 0 ? (Reference) new SoftReference(t, q) : new WeakReference(t, q);
            if (rnd.nextInt(3) == 0) roots[rnd.nextInt(roots.length)] = t;
            if (i % 5 == 0) t = new Thing(-i);
            byte[] garbage = new byte[rnd.nextInt(2000)];
            if (i % 200 == 199) System.gc();
            while ((r = q.poll()) != null) {
                gone++;
                if (r.get() != null) wrong++;
            }
        }
        // (see soft(): in the JDK they may come later)
        while (gone <= rounds / 50 && q.remove(2000) != null) gone++;
        for (int i = 0; i < roots.length; i++)
            for (Thing x = roots[i]; x != null; x = x.other) if (!x.good()) wrong++;
        check("random: nothing was freed too early", wrong == 0);
        check("random: references were cleared", gone > rounds / 50);
    }

    static int arrived = 0;

    static void drop(Reference[] refs, ReferenceQueue q) {
        for (int i = 0; i < refs.length; i++) refs[i] = new WeakReference(new Thing(i), q);
    }

    /** A thread waits for the queue, as programs do that clean up. */
    static void threads() throws Exception {
        final ReferenceQueue q = new ReferenceQueue();
        Thread[] t = new Thread[2];
        for (int i = 0; i < t.length; i++) {
            t[i] = new Thread() {
                public void run() {
                    try {
                        for (;;) {
                            Reference r = q.remove();
                            synchronized (RefTest.class) { arrived++; }
                            byte[] garbage = new byte[3000];
                        }
                    }
                    catch (InterruptedException e) { }
                }
            };
            t[i].start();
        }
        Reference[][] refs = new Reference[10][N];
        int want = 0;
        for (int round = 0; round < 10; round++) {
            drop(refs[round], q);
            want += N;
            // Without System.gc(): garbage as in any program
            for (int i = 0; i < 400; i++) { byte[] garbage = new byte[5000]; }
            Thread.sleep(50);
        }
        gc();
        Thread.sleep(500);
        for (int i = 0; i < t.length; i++) t[i].interrupt();
        for (int i = 0; i < t.length; i++) t[i].join(5000);
        check("threads: remove() gets the references", arrived >= want - 10 * LEFT && arrived <= want);
        check("threads: interrupt() ends remove()", !t[0].isAlive() && !t[1].isAlive());
    }

    static int late = 0, inTime = 0;

    /**
     * The only thread that does anything makes the garbage, too: the round of
     * the GC that puts a reference into the queue can be the one that the VM
     * does when this thread is about to wait in remove(). If it missed that,
     * remove() would only find the reference at the end of its time.
     */
    static void ownGarbage() throws Exception {
        Thread t = new Thread() {
            public void run() {
                ReferenceQueue q = new ReferenceQueue();
                Reference[][] refs = new Reference[10][10];
                try {
                    for (int i = 0; i < 60 && late < 5; i++) {
                        drop(refs[i % 10], q);
                        for (int n = 0; n < 200 + i * 5; n++) { byte[] garbage = new byte[1000]; }
                        long start = System.currentTimeMillis();
                        while (q.remove(300) != null) {
                            long now = System.currentTimeMillis();
                            if (now - start >= 280) late++;
                            else inTime++;
                            start = now;
                        }
                    }
                }
                catch (InterruptedException e) { }
            }
        };
        t.start();
        t.join();
        check("threads: remove() does not miss its own garbage collection", late == 0);
    }

    static void time() {
        Object o = new Object();
        int n = 5000;
        long t0 = System.currentTimeMillis();
        for (int i = 0; i < n; i++) new Thing(i);
        long t1 = System.currentTimeMillis();
        for (int i = 0; i < n; i++) new WeakReference(o);
        long t2 = System.currentTimeMillis();
        Reference r = new WeakReference(o);
        for (int i = 0; i < n * 4; i++) r.get();
        long t3 = System.currentTimeMillis();
        System.gc();
        long t4 = System.currentTimeMillis();
        System.out.println(n + " objects " + (t1 - t0) + " ms, " + n + " references " + (t2 - t1) + " ms, "
            + n * 4 + " get() " + (t3 - t2) + " ms, gc() " + (t4 - t3) + " ms, in time " + inTime + ", late " + late);
    }

    public static void main(String[] args) throws Exception {
        List a = Arrays.asList(args);
        weak();
        byHand();
        phantom();
        map();
        random(4000);
        if (a.contains("threads")) {
            threads();
            ownGarbage();
        }
        soft(a.contains("large"));
        if (a.contains("time")) time();
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }
}

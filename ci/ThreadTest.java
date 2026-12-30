// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

/**
 * Thread.stop(), suspend(), resume(), yield() and setPriority().
 * Needs a real exec, so it runs in the emulator (not in vamos). The output
 * says itself what is wrong. With "e": the time in which many threads end.
 */
public class ThreadTest {
    static volatile int count;
    static volatile boolean flag, go;
    static int errors;

    static void check(String what, boolean ok) {
        System.out.println((ok ? "ok    " : "WRONG ") + what);
        if (!ok) errors++;
    }

    static void pause(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { System.out.println("interrupted?"); }
    }

    static class Loop extends Thread {
        volatile String end = "not yet";
        Loop(String name) { super(name); }
        public void run() {
            try { work(); end = "returned"; }
            catch (ThreadDeath e) { end = "ThreadDeath"; throw e; }
            catch (Throwable t) { end = t.toString(); }
            finally { flag = true; }
        }
        void work() throws Exception { for (;;) count++; }
        boolean ends() throws Exception { join(8000); return !isAlive(); }
    }

    static volatile boolean cleaning;
    static class Garbage {
        protected void finalize() {
            cleaning = true;
            for (long end = System.currentTimeMillis() + 500; System.currentTimeMillis() < end; ) count++;
        }
    }

    static boolean moves() {
        int c = count;
        for (int i = 0; i < 40 && c == count; i++) pause(50);
        return c != count;
    }

    static boolean stands() {
        int c = count;
        pause(400);
        return c == count;
    }

    static synchronized void locked(Thread t) { t.stop(); }

    static int depth(int n) { count++; return n == 0 ? 0 : depth(n - 1) + 1; }

    public static void main(String[] args) throws Exception {
        final Object lock = new Object();
        if (args.length > 0 && args[0].equals("e")) {
            endings(args.length > 1 ? Integer.parseInt(args[1]) : 600);
            return;
        }

        Loop t = new Loop("loop");
        t.start();
        check("a loop runs", moves());
        t.suspend();
        check("suspend() stops it", stands());
        t.suspend();
        t.resume();
        check("resume() lets it go on", moves());
        t.resume();
        check("a second resume() does nothing", moves());
        flag = false;
        t.stop();
        check("stop() ends it", t.ends() && flag);
        check("with a " + t.end, t.end.equals("ThreadDeath"));
        t.stop();
        t.suspend();
        t.resume();

        t = new Loop("calls") { void work() { for (;;) depth(20); } };
        t.start();
        check("recursion runs", moves());
        t.suspend();
        check("suspend() stops it", stands());
        t.stop();
        check("stop() ends a suspended thread", t.ends() && t.end.equals("ThreadDeath"));

        t = new Loop("empty") { void work() { for (;;) ; } };
        t.start();
        pause(200);
        t.stop(new IllegalStateException("from outside"));
        check("stop(Throwable) in an empty loop: " + (t.ends() ? t.end : "-"), t.end.indexOf("outside") > 0);

        t = new Loop("handler") {
            void work() {
                for (int i = 0; i < 3; i++)
                    try { for (;;) count++; }
                    catch (RuntimeException e) { end = "caught " + i; }
            }
        };
        t.start();
        boolean ok = true;
        for (int i = 0; i < 3; i++) {
            ok &= moves();
            t.stop(new RuntimeException());
            // (not again before the handler has done its work)
            while (i < 2 && !t.end.equals("caught " + i)) pause(20);
        }
        check("caught three times: " + (t.ends() ? t.end : "-"), ok && t.end.equals("returned"));

        t = new Loop("sleeper") { void work() throws Exception { sleep(60000); } };
        t.start();
        pause(200);
        t.stop();
        check("stop() ends sleep(): " + (t.ends() ? t.end : "-"), t.end.equals("ThreadDeath"));

        t = new Loop("waiter") { void work() throws Exception { synchronized (lock) { lock.wait(); } } };
        t.start();
        pause(200);
        t.stop();
        check("stop() ends wait(): " + (t.ends() ? t.end : "-"), t.end.equals("ThreadDeath"));
        synchronized (lock) { check("and the lock is free", true); }

        // stop() while the thread runs a finalize() method, which must not swallow it
        t = new Loop("finalizer") {
            void work() throws Exception {
                for (int i = 0; i < 20 && !cleaning; i++) { new Garbage(); System.gc(); }
                synchronized (lock) { lock.wait(); }
            }
        };
        t.start();
        for (int i = 0; i < 300 && !cleaning; i++) pause(20);
        t.stop();
        check("stop() while finalize() runs: " + (t.ends() ? t.end : "-"), t.end.equals("ThreadDeath"));

        t = new Loop("waiter 2") { void work() throws Exception { synchronized (lock) { lock.wait(); } go = true; } };
        go = false;
        t.start();
        pause(200);
        t.suspend();
        synchronized (lock) { lock.notifyAll(); }
        pause(300);
        check("a suspended wait() does not go on", !go);
        t.resume();
        check("until resume(): " + (t.ends() ? t.end : "-"), go && t.end.equals("returned"));

        t = new Loop("itself") { void work() { go = false; suspend(); go = true; } };
        go = true;
        t.start();
        pause(300);
        check("a thread suspends itself", !go && t.isAlive());
        t.resume();
        check("and goes on: " + (t.ends() ? t.end : "-"), go);

        t = new Loop("interrupted") { void work() throws Exception { suspend(); sleep(5000); } };
        t.start();
        pause(200);
        t.interrupt();
        t.resume();
        check("interrupt() while suspended: " + (t.ends() ? t.end : "-"), t.end.indexOf("InterruptedException") > 0);

        t = new Loop("before") { void work() throws Exception { interrupt(); synchronized (lock) { lock.wait(5000); } } };
        t.start();
        check("interrupt() before wait(): " + (t.ends() ? t.end : "-"), t.end.indexOf("InterruptedException") > 0);

        t = new Loop("myself") { void work() { stop(); } };
        t.start();
        check("a thread stops itself: " + (t.ends() ? t.end : "-"), t.end.equals("ThreadDeath"));

        t = new Loop("holder") { void work() { synchronized (lock) { for (;;) count++; } } };
        t.start();
        check("a thread with a lock runs", moves());
        t.stop();
        long before = System.currentTimeMillis();
        synchronized (lock) { ok = System.currentTimeMillis() - before < 5000; }
        check("stop() frees the lock", ok);
        t.join();

        // yield(): two threads play ball
        final int[] ball = { 0 };
        Thread other = new Thread("other") {
            public void run() { while (ball[0] < 200) if ((ball[0] & 1) == 1) hit(); else yield(); }
            void hit() { synchronized (ball) { ball[0]++; } }
        };
        before = System.currentTimeMillis();
        other.start();
        while (ball[0] < 200) if ((ball[0] & 1) == 0) synchronized (ball) { ball[0]++; } else Thread.yield();
        other.join();
        long time = System.currentTimeMillis() - before;
        check("yield() gives the other thread its turn", time < 6000);
        if (args.length > 0) System.out.println("200 turns: " + time + " ms");

        // a low priority still gets its turn if the others wait with yield()
        t = new Loop("low") { void work() { for (int i = 0; i < 1000; i++) count++; go = true; } };
        go = false;
        t.setPriority(Thread.MIN_PRIORITY);
        t.start();
        before = System.currentTimeMillis();
        while (!go && System.currentTimeMillis() - before < 8000) Thread.yield();
        check("a thread with the lowest priority runs meanwhile", go);
        t.join();

        // priorities
        t = new Loop("low 2");
        t.setPriority(2);
        check("priority before start " + t.getPriority(), t.getPriority() == 2);
        t.start();
        check("runs", moves());
        t.setPriority(9);
        check("priority after start " + t.getPriority(), t.getPriority() == 9);
        check("runs", moves());
        check("main, too, though its priority is lower", true);
        t.setPriority(5);
        check("runs", moves());
        t.stop();
        t.join();

        // a low thread has the lock, a middle one works, main (high) wants it
        final boolean[] in = { false };
        Loop low = new Loop("owner") {
            void work() { synchronized (lock) { in[0] = true; for (int i = 0; i < 20000; i++) go = !go; } }
        };
        Loop middle = new Loop("middle");
        low.setPriority(1);
        Thread.currentThread().setPriority(10);
        low.start();
        while (!in[0]) pause(20);
        middle.start();
        before = System.currentTimeMillis();
        synchronized (lock) { ok = System.currentTimeMillis() - before < 8000; }
        check("a lock of a low thread is free soon", ok);
        Thread.currentThread().setPriority(5);
        middle.stop();
        middle.join();
        low.join();

        ThreadGroup g = new ThreadGroup("group");
        Thread a = new Thread(g, "a") { public void run() { for (;;) count++; } };
        Thread b = new Thread(g, "b") { public void run() { for (;;) count++; } };
        a.start();
        b.start();
        check("a group runs", moves());
        g.suspend();
        check("and is suspended", stands());
        g.resume();
        check("and runs", moves());
        g.stop();
        a.join(8000);
        b.join(8000);
        check("and is stopped", !a.isAlive() && !b.isAlive());

        // afterwards loops are as fast as before: nothing is left open
        System.out.println(errors + " errors");
        final Thread main = Thread.currentThread();
        new Thread("stops main") { public void run() { main.stop(); try { main.join(); } catch (InterruptedException e) { }
            System.out.println("main has ended"); } }.start();
        for (;;) count++;
    }

    /**
     * Many threads with a low priority end while others work and want the
     * same locks. This took 20 times as long with real priorities.
     */
    static void endings(int n) throws Exception {
        long before = System.currentTimeMillis();
        go = true;
        Thread[] busy = new Thread[3];
        for (int i = 0; i < busy.length; i++) {
            busy[i] = new Thread("busy " + i) { public void run() { while (go) { Object o = new byte[40]; count++; } } };
            busy[i].start();
        }
        final int[] ended = { 0 };
        for (int i = 0; i < n; i += 4) {
            Thread[] t = new Thread[4];
            for (int k = 0; k < t.length; k++) {
                t[k] = new Thread("short") {
                    public void run() {
                        for (int j = 0; j < 20; j++) { Object o = new byte[40]; }
                        synchronized (ended) { ended[0]++; }
                    }
                };
                t[k].setPriority(1 + k);
                t[k].start();
            }
            for (int k = 0; k < t.length; k++) t[k].join();
            if (i % 200 == 0) System.out.println(i);
        }
        go = false;
        for (int i = 0; i < busy.length; i++) busy[i].join();
        System.out.println(ended[0] + " threads have ended");
        System.err.println(System.currentTimeMillis() - before + " ms");
    }
}

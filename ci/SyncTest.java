/*
 * File:    ci/SyncTest.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

import java.util.Hashtable;
import java.util.Vector;

/**
 * Synchronized methods and blocks.
 *
 *   java SyncTest time [rounds]   what they cost
 *   java SyncTest threads [n]     several threads on the same locks
 *                                 (not in vamos, which has no processes)
 */
public class SyncTest {
    static int errors = 0;
    static final Object lock = new Object();
    static int inBlock, inStatic;      // no atomic operations: only right with a lock
    int inMethod, field;
    static int sum;

    static void check(String name, long is, long should) {
        if (is != should) errors++;
        System.out.println((is == should ? "ok   " : "FAIL ") + name + (is == should ? "" : ": " + is + ", not " + should));
    }

    // --- times
    int plain(int n) { return field + n; }
    synchronized int sync(int n) { return field + n; }
    static synchronized int syncStatic(int n) { return sum + n; }
    int block(int n) { synchronized (this) { return field + n; } }
    synchronized int nested(int n) { return sync(n) + sync(n); }

    static long start;
    static void report(String name, int rounds, long result) {
        long ms = System.currentTimeMillis() - start;
        System.out.println("time " + name + " " + rounds + " " + ms + " ms " + result);
        System.gc();
        start = System.currentTimeMillis();
    }

    static int plainLoop(SyncTest t, int n) { int s = 0; for (int i = 0; i < n; i++) s += t.plain(i); return s; }
    static int syncLoop(SyncTest t, int n) { int s = 0; for (int i = 0; i < n; i++) s += t.sync(i); return s; }
    static int staticLoop(int n) { int s = 0; for (int i = 0; i < n; i++) s += syncStatic(i); return s; }
    static int blockLoop(SyncTest t, int n) { int s = 0; for (int i = 0; i < n; i++) s += t.block(i); return s; }
    static int nestedLoop(SyncTest t, int n) { int s = 0; for (int i = 0; i < n; i++) s += t.nested(i); return s; }
    static int appendChars(int n) {
        int len = 0;
        for (int i = 0; i < n; i += 50) {
            StringBuffer b = new StringBuffer();
            for (int j = 0; j < 50; j++) b.append((char) ('a' + (j & 15)));
            len += b.length() + b.charAt(20);
        }
        return len;
    }
    static int appendStrings(int n) {
        int len = 0;
        for (int i = 0; i < n; i += 10) {
            StringBuffer b = new StringBuffer(100);
            for (int j = 0; j < 10; j++) b.append("JAmiga");
            len += b.toString().length();
        }
        return len;
    }
    static int appendInts(int n) {
        int len = 0;
        for (int i = 0; i < n; i += 10) {
            StringBuffer b = new StringBuffer(100);
            for (int j = 0; j < 10; j++) b.append(i + j);
            len += b.length();
        }
        return len;
    }
    static int table(int n) {
        Hashtable h = new Hashtable();
        String[] keys = new String[40];
        int found = 0;
        for (int i = 0; i < keys.length; i++) h.put(keys[i] = "key" + i, keys[i]);
        for (int i = 0; i < n; i++) if (h.get(keys[i % 40]) == keys[i % 40]) found++;
        return found;
    }
    static int vector(int n) {
        Vector v = new Vector();
        int found = 0;
        for (int i = 0; i < 40; i++) v.addElement(lock);
        for (int i = 0; i < n; i++) if (v.elementAt(i % 40) == lock) found++;
        return found;
    }

    static void time(int n) {
        SyncTest t = new SyncTest();
        // translate first
        plainLoop(t, 50); syncLoop(t, 50); staticLoop(50); blockLoop(t, 50); nestedLoop(t, 50);
        appendChars(100); appendStrings(100); appendInts(100); table(100); vector(100);
        System.gc();
        start = System.currentTimeMillis();
        report("plainMethod", n, plainLoop(t, n));
        report("syncMethod", n, syncLoop(t, n));
        report("syncStatic", n, staticLoop(n));
        report("syncBlock", n, blockLoop(t, n));
        report("syncNested", n, nestedLoop(t, n));
        report("append(char)", n, appendChars(n));
        report("append(String)", n, appendStrings(n));
        report("append(int)", n, appendInts(n));
        report("Hashtable.get", n, table(n));
        report("Vector.elementAt", n, vector(n));
    }

    // --- threads
    static synchronized void addStatic() { int v = inStatic; spin(); inStatic = v + 1; }
    synchronized void add(boolean deep) {
        if (deep) { add(false); return; }
        int v = inMethod; spin(); inMethod = v + 1;
    }
    void addThrow() { try { addAndThrow(); } catch (IllegalStateException e) { } }
    synchronized void addAndThrow() { int v = inMethod; spin(); inMethod = v + 1; throw new IllegalStateException(); }
    static void addBlock() { synchronized (lock) { int v = inBlock; spin(); inBlock = v + 1; } }
    // now and then long enough for a task switch inside the lock
    static int seed;
    static void spin() {
        if ((++seed & 63) != 0) return;
        for (int i = 0; i < 3000; i++) sum += i;
    }

    static class Worker extends Thread {
        SyncTest t; int n; boolean done;
        Worker(SyncTest t, int n) { this.t = t; this.n = n; }
        public void run() {
            for (int i = 0; i < n; i++) {
                t.add((i & 1) == 0);
                addStatic();
                addBlock();
                if (i % 5 == 0) t.addThrow();
            }
            done = true;
        }
    }

    // a buffer with one place: wait() and notifyAll() in synchronized methods
    static class Box {
        Object value;
        synchronized void put(Object o) throws InterruptedException {
            while (value != null) wait();
            value = o; notifyAll();
        }
        synchronized Object take() throws InterruptedException { return take2(); }
        // waits with the lock taken twice
        private synchronized Object take2() throws InterruptedException {
            while (value == null) wait();
            Object o = value; value = null; notifyAll();
            return o;
        }
    }
    static class Producer extends Thread {
        Box b; int n;
        Producer(Box b, int n) { this.b = b; this.n = n; }
        public void run() {
            try { for (int i = 1; i <= n; i++) b.put(new Integer(i)); } catch (InterruptedException e) { }
        }
    }

    // a lock taken by one thread several times, wanted by others meanwhile
    static class Nested extends Thread {
        Object o; int depth, order; boolean ok = true;
        static int inside;
        Nested(Object o, int depth) { this.o = o; this.depth = depth; }
        void enter(int d) {
            synchronized (o) {
                if (d > 1) enter(d - 1);
                else {
                    if (inside++ != 0) ok = false;
                    for (int i = 0; i < 4; i++) { Thread.yield(); spin(); }
                    try { Thread.sleep(20); } catch (InterruptedException e) { }
                    if (--inside != 0) ok = false;
                }
                if (!Thread.holdsLock(o)) ok = false;
            }
        }
        public void run() {
            for (int i = 0; i < 5; i++) enter(depth);
            if (Thread.holdsLock(o)) ok = false;
        }
    }

    /* Every change of a lock: free, one thread, more than one, wait() */
    static int states() throws Exception {
        int wrong = 0;
        Object[] all = { new Object(), new int[3], "text", SyncTest.class, String[].class };
        for (int k = 0; k < all.length; k++) {
            Object o = all[k];
            if (Thread.holdsLock(o)) wrong++;
            synchronized (o) {
                synchronized (o) {
                    o.notify();
                    if (!Thread.holdsLock(o)) wrong++;
                    o.wait(20);         // gives both up, takes both again
                    if (!Thread.holdsLock(o)) wrong++;
                }
                if (!Thread.holdsLock(o)) wrong++;
                o.notifyAll();
            }
            if (Thread.holdsLock(o)) wrong++;
            try { o.wait(1); wrong++; } catch (IllegalMonitorStateException e) { }

            Object p = k == 1 ? (Object) new int[3] : new Object();
            Nested[] t = { new Nested(p, 1), new Nested(p, 3), new Nested(p, 40) };
            for (int i = 0; i < t.length; i++) t[i].start();
            for (int i = 0; i < t.length; i++) { t[i].join(); if (!t[i].ok) wrong++; }
            synchronized (p) { p.notify(); }
        }
        return wrong;
    }

    // more threads, one after the other and at the same time
    static int left;
    static class Short extends Thread {
        Object own = new Object();
        public void run() {
            synchronized (own) { synchronized (lock) { left--; lock.notifyAll(); } }
        }
    }
    static void crowd(int n) throws Exception {
        left = 3 * n;
        for (int k = 0; k < 3; k++) {
            for (int i = 0; i < n; i++) new Short().start();
            synchronized (lock) { while (left > (2 - k) * n) lock.wait(); }
        }
        check(3 * n + " short threads", left, 0);
    }

    static void threads(int n) throws Exception {
        SyncTest t = new SyncTest();
        Worker[] w = new Worker[4];
        int i;
        long s = 0;
        for (i = 0; i < w.length; i++) (w[i] = new Worker(t, n)).start();
        for (i = 0; i < w.length; i++) w[i].join();
        for (i = 0; i < w.length; i++) check("thread " + i + " finished", w[i].done ? 1 : 0, 1);
        check("synchronized methods", t.inMethod, 4 * (n + (n + 4) / 5));
        check("static synchronized methods", inStatic, 4 * n);
        check("synchronized blocks", inBlock, 4 * n);

        Box b = new Box();
        Producer p = new Producer(b, n);
        p.start();
        for (i = 0; i < n; i++) s += ((Integer) b.take()).intValue();
        p.join();
        check("wait and notifyAll", s, (long) n * (n + 1) / 2);

        check("locks as they were", states(), 0);
        crowd(30);

        // wait() and notify() without the lock
        for (i = 0; i < 20; i++) {
            try { lock.notify(); } catch (IllegalMonitorStateException e) { s = -5; }
            check2(s == -5);
        }
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }
    static void check2(boolean ok) { if (!ok) { errors++; System.out.println("FAIL notify without lock"); } }

    public static void main(String[] args) throws Exception {
        int n = args.length > 1 ? Integer.parseInt(args[1]) : 0;
        if (args.length > 0 && args[0].equals("threads")) threads(n > 0 ? n : 300);
        else time(n > 0 ? n : 2000);
    }
}

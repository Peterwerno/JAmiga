/*
 * File:    ci/ObjectTest.java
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

import java.util.ArrayList;
import java.util.Iterator;

/**
 * New objects and arrays.
 *
 *   java ObjectTest time [rounds]   what they cost, with the garbage
 *                                   collection they cause
 *   java ObjectTest memory [KB]     how many objects fit into the memory that
 *                                   is free (or leave so many KB of it)
 *   java ObjectTest check           are they right (fields zero, classes,
 *                                   finalizers, errors)
 *   java ObjectTest threads [n]     several threads that make objects
 *                                   (not in vamos, which has no processes)
 */
public class ObjectTest {
    static int errors = 0;
    static void check(String name, boolean ok) {
        if (!ok) errors++;
        System.out.println((ok ? "ok   " : "FAIL ") + name);
    }

    static class Empty { }
    static class Point {
        int x, y;
        Point(int x, int y) { this.x = x; this.y = y; }
    }
    static class Big {
        long a, b, c; Object o, p, q; int i, j, k; double d; byte z; boolean t;
        boolean clean() {
            return a == 0 && b == 0 && c == 0 && o == null && p == null && q == null &&
                   i == 0 && j == 0 && k == 0 && d == 0 && z == 0 && !t;
        }
        void dirty() {
            a = b = c = -1; o = p = q = this; i = j = k = -1; d = -1.5; z = -1; t = true;
        }
    }
    static class Late {
        static int count;
        static { count = 100; }
        Late() { count++; }
    }
    static class Final {
        static int finalized;
        int n = 7;
        protected void finalize() { if (n == 7) finalized++; }
    }
    static class Copy implements Cloneable {
        long l; Object o; byte last;
        public Object clone() throws CloneNotSupportedException { return super.clone(); }
    }
    static class Bad {
        static int zero = 0;
        static int x = 1 / zero;
    }

    // --- times
    static Object keep;
    static long start;
    static void report(String name, int rounds, int result) {
        long ms = System.currentTimeMillis() - start;
        System.out.println("time " + name + " " + rounds + " " + ms + " ms " + result);
        System.gc();
        System.gc();
        start = System.currentTimeMillis();
    }

    static int loop(int n) { int s = 0; for (int i = 0; i < n; i++) s += i; return s; }
    static int empty(int n) { for (int i = 0; i < n; i++) keep = new Empty(); return n; }
    static int points(int n) { int s = 0; for (int i = 0; i < n; i++) s += new Point(i, 1).y; return s; }
    static int chars(int n, int size) { int s = 0; for (int i = 0; i < n; i++) s += new char[size].length; return s; }
    static int bytes(int n, int size) { int s = 0; for (int i = 0; i < n; i++) s += new byte[size].length; return s; }
    static int refs(int n, int size) { int s = 0; for (int i = 0; i < n; i++) s += new Object[size].length; return s; }
    static int numbers(int n) { int s = 0; for (int i = 0; i < n; i++) s += Integer.toString(1000 + i).length(); return s; }
    static int appends(int n) {
        int len = 0;
        for (int i = 0; i < n; i += 10) {
            StringBuffer b = new StringBuffer(100);
            for (int j = 0; j < 10; j++) b.append(i + j);
            len += b.length();
        }
        return len;
    }
    static int concat(int n) { int len = 0; String a = "Java"; for (int i = 0; i < n; i++) len += (a + "Amiga").length(); return len; }
    static int substrings(int n) { int len = 0; String a = "JavaAmiga"; for (int i = 0; i < n; i++) len += a.substring(2, 6).length(); return len; }
    static int iterators(int n) {
        ArrayList l = new ArrayList();
        int s = 0;
        l.add("a");
        for (int i = 0; i < n; i++) for (Iterator it = l.iterator(); it.hasNext(); it.next()) s++;
        return s;
    }
    static int clones(int n) { int s = 0; int[] a = new int[8]; for (int i = 0; i < n; i++) s += ((int[]) a.clone()).length; return s; }

    static void time(int n) {
        for (int i = 0; i < 2; i++) {       // translate first
            loop(50); empty(50); points(50); chars(50, 8); bytes(50, 8); refs(50, 8); numbers(50);
            appends(50); concat(50); substrings(50); iterators(50); clones(50);
        }
        System.gc();
        System.gc();
        start = System.currentTimeMillis();
        report("loop", n, loop(n));
        report("new_Empty", n, empty(n));
        report("new_Point", n, points(n));
        report("char[8]", n, chars(n, 8));
        report("char[33]", n, chars(n, 33));
        report("byte[1000]", n, bytes(n, 1000));
        report("Object[8]", n, refs(n, 8));
        report("int[8].clone", n, clones(n));
        report("Integer.toString", n, numbers(n));
        report("append(int)", n, appends(n));
        report("String+String", n, concat(n));
        report("substring", n, substrings(n));
        report("Iterator", n, iterators(n));
    }

    // --- how much memory they take: fills it until the OutOfMemoryError
    static int fill(int kind) {
        Object[] all = new Object[4000];
        int n = 0, k = 0;
        try {
            for (; k < all.length; k++) {
                Object[] some = new Object[100];
                all[k] = some;
                for (int i = 0; i < 100; i++, n++) {
                    switch (kind) {
                        case 0: some[i] = new Empty(); break;
                        case 1: some[i] = new Integer(i); break;
                        case 2: some[i] = new Point(i, i); break;
                        case 3: some[i] = new String("JAmiga"); break;
                        case 4: some[i] = new char[10]; break;
                        case 5: some[i] = new Object[4]; break;
                    }
                }
            }
        }
        catch (OutOfMemoryError e) { }
        return n;
    }
    static void memory(int leave) {
        String[] names = { "Empty", "Integer", "Point", "String", "char[10]", "Object[4]" };
        ArrayList l = new ArrayList();
        try { for (;;) l.add(new byte[8000]); } catch (OutOfMemoryError e) { }
        for (int i = 0; i < leave / 8 && l.size() > 0; i++) l.remove(l.size() - 1);
        for (int kind = 0; kind < names.length; kind++) {
            for (int i = 0; i < 3; i++) System.gc();
            System.out.println("memory " + names[kind] + " " + fill(kind));
        }
    }

    // --- are they right
    static Big big() { return new Big(); }
    static int late() { return new Late().count; }
    static int[] ints(int n) { return new int[n]; }
    static Object[] strings(int n) { return new String[n]; }
    static Object bad() { return new Bad(); }
    static Object[] ring = new Object[512];

    /* Fills memory with other values than zero and gives it back, so that
       new objects get used memory. Every object that is still in the ring
       must be as it was left */
    static boolean churn(int rounds, int salt) {
        boolean ok = true;
        for (int i = 0; i < rounds; i++) {
            int k = i & 511;
            int size = (i * 7 + salt) % 130;
            Object old = ring[k];
            if (old instanceof int[]) {
                int[] a = (int[]) old;
                for (int j = 0; j < a.length; j++) if (a[j] != a.length + j) ok = false;
            }
            else if (old instanceof Point) ok &= ((Point) old).x == k && ((Point) old).y == -k;
            switch (i % 4) {
                case 0: case 1:
                    int[] a = ints(size);
                    ok &= a.length == size;
                    for (int j = 0; j < size; j++) { if (a[j] != 0) ok = false; a[j] = size + j; }
                    ring[k] = a;
                    break;
                case 2:
                    Big b = big();
                    ok &= b.clean();
                    b.dirty();
                    ring[k] = b;
                    break;
                default:
                    ring[k] = new Point(k, -k);
            }
        }
        return ok;
    }

    static void check() throws Exception {
        int i;
        boolean ok = true;
        for (i = 0; i < 60; i++) ok &= late() == 101 + i;
        check("static initializer before the first object", ok);
        check("class", new Empty().getClass() == Empty.class && ints(3).getClass() == int[].class &&
              strings(2).getClass() == String[].class && strings(2)[1] == null);
        check("churn", churn(20000, 3));
        for (i = 0; i < ring.length; i++) ring[i] = null;
        System.gc(); System.gc(); System.gc();
        check("churn after gc", churn(20000, 5));
        for (i = 0; i < 100; i++) try { ints(-1); ok = false; } catch (NegativeArraySizeException e) { }
        for (i = 0; i < 100; i++) try { strings(-1); ok = false; } catch (NegativeArraySizeException e) { }
        check("NegativeArraySizeException", ok);
        int caught = 0;
        for (i = 0; i < 20; i++) try { bad(); } catch (Throwable e) { caught++; }
        System.out.println("     errors of a static initializer caught: " + caught);
        for (i = 0; i < 300; i++) keep = new Final();
        keep = null;
        for (i = 0; i < 6; i++) System.gc();
        check("finalize() called: " + Final.finalized, Final.finalized >= 290 && Final.finalized <= 300);
        synchronized (ints(1)) { check("lock of an array", true); }
        // every object can be locked and unlocked, also in reused memory
        for (i = 0; i < 2000; i++) { Object o = new Point(i, i); synchronized (o) { synchronized (o) { sum += i; } } }
        check("locks", sum == 1999000);
        // arrays keep the class of their elements
        Object[] t2 = strings(3);
        caught = 0;
        for (i = 0; i < 20; i++) {
            try { System.arraycopy(new Object[] { "a", new Empty() }, 0, t2, 0, 2); } catch (ArrayStoreException e) { caught++; }
            try { System.arraycopy(new int[2], 0, new float[2], 0, 2); } catch (ArrayStoreException e) { caught++; }
            t2[2] = t2[0];
        }
        check("ArrayStoreException", caught == 40 && t2[2] == "a" && t2[1] == null);
        Object[][] m = new String[2][3];
        m[1] = strings(1);
        check("arrays of arrays", m[1].length == 1 && m[0].getClass() == String[].class);
        Copy c = new Copy();
        c.l = 1L << 40; c.o = t2; c.last = 9;
        Copy c2 = (Copy) c.clone();
        c.last = 8;
        check("clone", c2 != c && c2.l == 1L << 40 && c2.o == t2 && c2.last == 9 && ((Object[]) t2.clone())[2] == "a");
        // no memory
        caught = 0;
        for (i = 0; i < 5; i++) try { ints(100000000); } catch (OutOfMemoryError e) { caught++; }
        check("OutOfMemoryError", caught == 5);
        check("churn at the end", churn(5000, 9));
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }
    static int sum;

    // --- threads
    static class Worker extends Thread {
        int n, id; boolean ok = true, done;
        Worker(int id, int n) { this.id = id; this.n = n; }
        public void run() {
            Object[] mine = new Object[64];
            for (int i = 0; i < n; i++) {
                int k = i & 63, size = (i * 5 + id) % 60;
                if (mine[k] instanceof int[]) {
                    int[] a = (int[]) mine[k];
                    for (int j = 0; j < a.length; j++) if (a[j] != id * 1000 + j) ok = false;
                }
                else if (mine[k] != null) ok &= ((Point) mine[k]).x == id && ((Point) mine[k]).y == k;
                if ((i & 1) == 0) {
                    int[] a = ints(size);
                    for (int j = 0; j < size; j++) { if (a[j] != 0) ok = false; a[j] = id * 1000 + j; }
                    mine[k] = a;
                }
                else mine[k] = new Point(id, k);
                if ((i & 1023) == 0) Thread.yield();
            }
            done = true;
        }
    }

    static void threads(int n) throws Exception {
        Worker[] w = new Worker[4];
        for (int i = 0; i < w.length; i++) (w[i] = new Worker(i + 1, n)).start();
        for (int i = 0; i < w.length; i++) w[i].join();
        for (int i = 0; i < w.length; i++) check("thread " + i, w[i].ok && w[i].done);
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }

    public static void main(String[] args) throws Exception {
        int n = args.length > 1 ? Integer.parseInt(args[1]) : 0;
        if (args.length > 0 && args[0].equals("check")) check();
        else if (args.length > 0 && args[0].equals("threads")) threads(n > 0 ? n : 5000);
        else if (args.length > 0 && args[0].equals("memory")) memory(n > 0 ? n : 1024);
        else time(n > 0 ? n : 2000);
    }
}

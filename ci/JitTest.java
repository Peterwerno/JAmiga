/*
 * File:    ci/JitTest.java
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

/**
 * Calls, exceptions and garbage collection between translated methods.
 * Every part runs often enough to be translated; CI compares the output
 * with and without JIT.
 */
public class JitTest {
    static int errors = 0;
    static int depth;
    static int count;
    int field = 3;
    Object ref;

    static void check(String name, long is, long should) {
        if (is != should) errors++;
        System.out.println((is == should ? "ok   " : "FAIL ") + name + (is == should ? "" : ": " + is + ", not " + should));
    }

    // --- arguments and results
    static long mix(int a, long b, int c, long d, byte e, char f, boolean g, short h) {
        return a + 3 * b - c + (d << 2) + e + f + (g ? 1 : 0) + h;
    }
    static double dmix(double a, float b, int c) { return a * 2 + b - c; }
    static float fneg(float a) { return -a; }
    static boolean odd(int n) { return n == 0 ? false : even(n - 1); }
    static boolean even(int n) { return n == 0 ? true : odd(n - 1); }
    static long fibl(int n) { return n < 2 ? n : fibl(n - 1) + fibl(n - 2); }
    static int ack(int m, int n) { return m == 0 ? n + 1 : n == 0 ? ack(m - 1, 1) : ack(m - 1, ack(m, n - 1)); }

    // --- receivers
    static abstract class Shape { abstract int area(int f); int twice(int f) { return 2 * area(f); } }
    static class A extends Shape { int area(int f) { return f; } }
    static class B extends Shape { int area(int f) { return f * f; } }
    static class C extends B { int area(int f) { return super.area(f) + 1; } }
    static class D extends A { }
    interface Op { long apply(long a, int b); }
    static class Add implements Op { public long apply(long a, int b) { return a + b; } }
    static class Shl implements Op { public long apply(long a, int b) { return a << (b & 7); } }
    static class Xor implements Op { public long apply(long a, int b) { return a ^ ((long) b << 32); } }

    // --- exceptions
    static int thrower(int n) {
        if (n == 0) throw new IllegalStateException("x");
        try { return thrower(n - 1) + 1; }
        finally { count++; }
    }
    static int catcher(int n) {
        try { return thrower(n); }
        catch (IllegalStateException e) { return -n; }
    }
    static int nullCall(String s) { try { return s.length(); } catch (NullPointerException e) { return -1; } }
    static int nullField(JitTest t) { try { return t.field; } catch (NullPointerException e) { return -2; } }
    static int nullPut(JitTest t) { try { t.field = 5; return 1; } catch (NullPointerException e) { return -3; } }
    static int bounds(int[] a, int i) { try { return a[i]; } catch (ArrayIndexOutOfBoundsException e) { return -4; } }
    static int nullArray(int[] a) { try { return a[0] + a.length; } catch (NullPointerException e) { return -5; } }
    static int div(int a, int b) { try { return a / b; } catch (ArithmeticException e) { return -6; } }
    static int cast(Object o) { try { return ((String) o).length(); } catch (ClassCastException e) { return -7; } }
    static int kind(Object o) { return o instanceof B ? 1 : o instanceof Shape ? 2 : o instanceof String ? 3 : 4; }

    // --- locks
    synchronized int syncAdd(int n) { return n == 0 ? field : syncAdd(n - 1) + 1; }
    static synchronized int syncThrow(int n) { if (n > 0) throw new RuntimeException(); return 1; }
    int block(int n) { synchronized (this) { if (n < 0) return 0; return n + field; } }

    synchronized int syncDeep(int n, int[] a) { return n == 0 ? a[a.length - 1] : syncDeep(n - 1, a) + 1; }
    synchronized long syncLong(long a, int b) { return a * b; }
    static synchronized double syncDouble(double a) { return a / 2; }
    static synchronized void syncBounds(int[] a) { a[a.length] = 1; }
    int blockThrow(int n) { synchronized (this) { synchronized (JitTest.class) { return 10 / n; } } }
    int blockNull(Object o) { try { synchronized (o) { return 1; } } catch (NullPointerException e) { return -1; } }
    /** 1 if this thread does not have the lock of o (any more) */
    static int free(Object o) { try { o.notify(); return 0; } catch (IllegalMonitorStateException e) { return 1; } }
    synchronized int held() { return free(this); }

    // --- System.arraycopy
    static int copy(Object a, int from, Object b, int to, int n) {
        try { System.arraycopy(a, from, b, to, n); return 1; }
        catch (NullPointerException e) { return 100; }
        catch (ArrayStoreException e) { return 1000; }
        catch (IndexOutOfBoundsException e) { return 10000; }
    }
    static String copies(int size) {
        StringBuffer r = new StringBuffer();
        char[] c = new char[size];
        byte[] b = new byte[size];
        long[] l = new long[size];
        int[] n = new int[size];
        Object[] o = new Object[size];
        String[] s = new String[size];
        int i, k = 0, h = 0;
        for (i = 0; i < size; i++) { c[i] = (char) (65 + i); b[i] = (byte) i; l[i] = (long) i << 30; n[i] = -i; s[i] = "s" + i; }
        k += copy(c, 0, c, 3, size - 3) + copy(b, 0, b, 1, size - 1) + copy(l, 0, l, 1, size - 1) + copy(n, 1, n, 0, size - 1);
        k += copy(s, 0, o, 0, size) + copy(o, 0, s, 1, size - 1) + copy(s, 2, s, 1, size - 2) + copy(c, 5, c, 1, 4);
        k += copy(b, 3, b, 2, size - 4) + copy(c, size, c, 0, 0) + copy(b, 1, new byte[size], 0, 3);
        k += copy(null, 0, c, 0, 1) + copy(c, 0, null, 0, 1) + copy("x", 0, c, 0, 1) + copy(c, 0, b, 0, 1) + copy(l, 0, n, 0, 1);
        k += copy(c, -1, c, 0, 1) + copy(c, 0, c, -1, 1) + copy(c, 0, c, 0, -1) + copy(c, 1, c, 0, size) + copy(c, 0, c, 1, size);
        k += copy(c, 0x7FFFFFFF, c, 0, 2);
        o[1] = new Integer(1);
        k += copy(o, 0, s, 0, 2);
        for (i = 0; i < size; i++) h = h * 31 + c[i] + b[i] * 7 + (int) (l[i] >> 29) + n[i] + s[i].hashCode();
        return r.append(k).append(' ').append(h).toString();
    }

    // --- objects that are only on the operand stack or in locals of native frames
    static class Node { Node left, right; int v; Node(int v) { this.v = v; } }
    static Node tree(int d) {
        Node n = new Node(d);
        if (d > 0) { n.left = tree(d - 1); n.right = tree(d - 1); }
        return n;
    }
    static int sum(Node n) { return n == null ? 0 : n.v + sum(n.left) + sum(n.right); }
    static int gcDeep(int n) {
        if (n == 0) { System.gc(); return 0; }
        return use(new int[] { n, n + 1 }, new Node(n), gcDeep(n - 1));
    }
    static int use(int[] a, Node b, int c) { return a[0] == b.v && a[1] == b.v + 1 ? c + 1 : -100000; }

    static int endless(int n) { depth = n; return endless(n + 1) + 1; }
    static int overflow() { try { return endless(0); } catch (StackOverflowError e) { return depth > 50 ? 1 : 0; } }

    // --- a call that sees many classes, and native methods called directly
    static class E extends A { int area(int f) { return f + 1; } }
    static class F extends B { int area(int f) { return f + 2; } }
    static class G extends Shape { int area(int f) { return f + 3; } }
    static class H extends G { }
    static class I extends H { int area(int f) { return twice(f) == 0 ? 0 : 4; } int twice(int f) { return f; } }

    static long manyClasses() {
        Shape[] s = { new A(), new B(), new C(), new D(), new E(), new F(), new G(), new H(), new I() };
        long l = 0;
        for (int i = 0; i < 3000; i++) {
            int n = (i * 7 + i / 9) % s.length;
            l = l * 3 + s[n].area(i) + (n + 1) * s[n].twice(i & 15);
            l ^= l >>> 20;
        }
        return l;
    }

    static int directNatives(Object o) {
        int wrong = 0, hash = System.identityHashCode(o);
        Thread t = Thread.currentThread();
        for (int i = 0; i < 500; i++) {
            if (System.identityHashCode(o) != hash || o.hashCode() != hash) wrong++;
            if (System.identityHashCode(null) != 0) wrong++;
            if (Thread.currentThread() != t || i + System.identityHashCode(o) - i != hash) wrong++;
        }
        return wrong;
    }

    public static void main(String[] args) {
        long l = 0;
        double d = 0;
        int i, k = 0;

        for (i = 0; i < 300; i++) l += mix(i, i * 100000L, -i, -i, (byte) i, (char) (65535 - i), (i & 1) == 0, (short) (i * 200));
        check("long and short arguments", l, 13474584022L);
        for (i = 0; i < 300; i++) d += dmix(i * 0.5, fneg(i * 0.25f), 1);
        check("double arguments", (long) (d * 4), 133350);
        for (i = 0; i < 60; i++) if (even(i)) k++;
        check("mutual recursion", k, 30);
        check("long recursion", fibl(18), 2584);
        check("nested calls", ack(2, 9), 21);
        l = manyClasses();
        check("many classes", l, -1885520238850916243L);
        check("direct native methods", directNatives(new Object()), 0);
        final int[] other = { 1 };
        Thread th = new Thread() { public void run() { other[0] = Thread.currentThread() == this ? directNatives(this) : 2; } };
        th.start();
        try { th.join(); } catch (InterruptedException e) { }
        check("direct native methods in a thread", other[0], 0);

        Shape[] s = { new A(), new B(), new C(), new D() };
        for (i = k = 0; i < 400; i++) k += s[i & 3].twice(i) + s[(i >> 4) & 3].area(3);
        check("virtual calls", k, 21335448);
        Op[] o = { new Add(), new Shl(), new Xor() };
        for (i = 0, l = 1; i < 900; i++) l = o[i % 3].apply(l, i);
        check("interface calls", l, 6380972127832795652L);

        for (i = k = 0; i < 100; i++) k += catcher(i % 7);
        check("exceptions through calls", k * 1000 + count, -294705);
        int[] arr = { 7, 8 };
        for (i = k = 0; i < 100; i++) {
            boolean z = i % 10 == 9;
            k += nullCall(z ? null : "abc") + nullField(z ? null : new JitTest()) + nullPut(z ? null : new JitTest())
                + bounds(arr, z ? -1 : 1) + bounds(arr, z ? 2 : 0) + nullArray(z ? null : arr) + div(100, z ? 0 : 7)
                + cast(z ? (Object) new A() : "four") + kind(i % 5 == 4 ? (Object) "s" : i % 5 == 3 ? null : (Object) s[i % 5]);
        }
        check("null, bounds, division, casts", k, 4310);

        JitTest t = new JitTest();
        for (i = k = 0; i < 100; i++) {
            k += t.syncAdd(i % 5) + t.block(i % 3 - 1);
            try { k += syncThrow(i & 1); } catch (RuntimeException e) { k += 1000; }
        }
        check("synchronized", k, 50781);
        for (i = k = 0; i < 30; i++) {
            k += t.syncLong(3, i) + (int) syncDouble(i) + t.blockNull(i % 3 == 0 ? null : (Object) s) + t.held();
            try { syncBounds(arr); } catch (ArrayIndexOutOfBoundsException e) { k += 100; }
            try { k += t.blockThrow(i & 1); } catch (ArithmeticException e) { k += 1000; }
            try { t.syncDeep(i, new int[0]); } catch (ArrayIndexOutOfBoundsException e) { k += 10000; }
            k += free(t) + free(JitTest.class);
        }
        check("locks after exceptions", k, 319735);
        for (i = k = 0; i < 3; i++) k += t.syncDeep(400, arr) + free(t);
        check("deep synchronized calls", k, 1227);
        String cs = null;
        for (i = k = 0; i < 20; i++) { cs = copies(20 + i); k = k * 7 + cs.hashCode(); }
        check("arraycopy", k, -1121823761);
        for (i = k = 0; i < 20; i++) k += sum(tree(6));
        check("object trees", k, 20 * 120);
        for (i = k = 0; i < 3; i++) k += gcDeep(60);
        check("garbage collection in deep calls", k, 180);
        for (i = k = 0; i < 3; i++) k += overflow();
        check("endless recursion", k, 3);
        check("calls after it", fibl(12), 144);

        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }
}

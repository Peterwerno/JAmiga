/*
 * File:    ci/NativeTest.java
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

import java.lang.reflect.Array;
import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;

/**
 * Calls of native methods (C functions).
 *
 *   java NativeTest time [rounds]   what they cost
 *   java NativeTest check           arguments, results, exceptions, callbacks
 */
public class NativeTest {
    static int errors = 0;
    static void check(String name, boolean ok) {
        if (!ok) errors++;
        System.out.println((ok ? "ok   " : "FAIL ") + name);
    }

    static long start;
    static void report(String name, int rounds, long result) {
        long ms = System.currentTimeMillis() - start;
        System.out.println("time " + name + " " + rounds + " " + ms + " ms " + (ms * 1000 / rounds) + " us " + result);
        System.gc();
        start = System.currentTimeMillis();
    }

    // --- times. Results do not depend on the speed (except the clock's)
    int field = 3;
    int plain(int n) { return field + n; }

    static int plainLoop(NativeTest t, int n) { int s = 0; for (int i = 0; i < n; i++) s += t.plain(i); return s; }
    static int hashLoop(Object o, int n) { int s = 0, h = System.identityHashCode(o); for (int i = 0; i < n; i++) s += System.identityHashCode(o) - h; return s; }
    static int floatLoop(int n) { int s = 0; for (int i = 0; i < n; i++) s += Float.floatToIntBits(1.5f); return s; }
    static long doubleLoop(int n) { long s = 0; for (int i = 0; i < n; i++) s += Double.doubleToLongBits(1.5); return s; }
    static int rintLoop(int n) { double s = 0; for (int i = 0; i < n; i++) s = Math.rint(s) + 1; return (int) s; }
    static int sqrtLoop(int n) { double s = 0; for (int i = 0; i < n; i++) s = Math.sqrt(16.0); return (int) s; }
    static int clockLoop(int n) { int s = 0; for (int i = 0; i < n; i++) if (System.currentTimeMillis() < 0) s++; return s; }
    static int classLoop(Object o, int n) { int s = 0; for (int i = 0; i < n; i++) if (o.getClass() == String.class) s++; return s; }
    static int instanceLoop(Class c, Object o, int n) { int s = 0; for (int i = 0; i < n; i++) if (c.isInstance(o)) s++; return s; }
    static int arrayLoop(Class c, int n) { int s = 0; for (int i = 0; i < n; i++) if (c.isArray()) s++; return s; }
    static int cloneLoop(int[] a, int n) { int s = 0; for (int i = 0; i < n; i++) s += ((int[]) a.clone()).length; return s; }
    static int internLoop(String a, int n) { int s = 0; for (int i = 0; i < n; i++) if (a.intern() == a) s++; return s; }
    static int copyLoop(Object a, Object b, int n) { for (int i = 0; i < n; i++) System.arraycopy(a, 0, b, 0, 10); return n; }
    static int threadLoop(int n) { int s = 0; for (int i = 0; i < n; i++) if (Thread.currentThread() != null) s++; return s; }
    static int notifyLoop(Object o, int n) { synchronized (o) { for (int i = 0; i < n; i++) o.notify(); } return n; }
    static int memoryLoop(int n) { int s = 0; Runtime r = Runtime.getRuntime(); for (int i = 0; i < n; i++) if (r.totalMemory() > 0) s++; return s; }
    static int newArrayLoop(int n) { int s = 0; for (int i = 0; i < n; i++) s += ((Object[]) Array.newInstance(String.class, 3)).length; return s; }
    static int getLoop(Field f, Object o, int n) throws Exception { int s = 0; for (int i = 0; i < n; i++) s += f.getInt(o); return s; }
    static int invokeLoop(Method m, Object o, Object[] args, int n) throws Exception { int s = 0; for (int i = 0; i < n; i++) if (m.invoke(o, args) != null) s++; return s; }

    static void times(int n) throws Exception {
        NativeTest t = new NativeTest();
        Field f = NativeTest.class.getDeclaredField("field");
        Method m = NativeTest.class.getDeclaredMethod("same", new Class[] { Object.class });
        String[] words = new String[10];
        // once for the compiler and for loading classes
        for (int i = 0; i < 2; i++) {
            int r = i == 0 ? 20 : n;
            start = System.currentTimeMillis();
            plainLoop(t, r); if (i > 0) report("plain", r, 0);
            hashLoop(t, r); if (i > 0) report("identityHashCode", r, 0);
            threadLoop(r); if (i > 0) report("currentThread", r, 0);
            floatLoop(r); if (i > 0) report("floatToIntBits", r, 0);
            doubleLoop(r); if (i > 0) report("doubleToLongBits", r, 0);
            sqrtLoop(r); if (i > 0) report("sqrt", r, 0);
            rintLoop(r); if (i > 0) report("rint", r, 0);
            clockLoop(r); if (i > 0) report("currentTimeMillis", r, 0);
            memoryLoop(r); if (i > 0) report("totalMemory", r, 0);
            classLoop("a", r); if (i > 0) report("getClass", r, 0);
            instanceLoop(String.class, "a", r); if (i > 0) report("isInstance", r, 0);
            arrayLoop(words.getClass(), r); if (i > 0) report("isArray", r, 0);
            notifyLoop(t, r); if (i > 0) report("notify", r, 0);
            copyLoop(new int[10], new int[10], r); if (i > 0) report("arraycopy(int)", r, 0);
            copyLoop(words, new Object[10], r); if (i > 0) report("arraycopy(String[],Object[])", r, 0);
            internLoop("a", r); if (i > 0) report("intern", r, 0);
            cloneLoop(new int[10], r / 2); if (i > 0) report("clone", r / 2, 0);
            newArrayLoop(r / 2); if (i > 0) report("Array.newInstance", r / 2, 0);
            getLoop(f, t, r / 2); if (i > 0) report("Field.getInt", r / 2, 0);
            invokeLoop(m, null, new Object[] { t }, r / 4); if (i > 0) report("Method.invoke", r / 4, 0);
        }
    }

    // --- is it right?
    static Object same(Object o) { return o; }
    static int depth(int n) { return n == 0 ? Float.floatToIntBits(2.0f) : depth(n - 1) + 1; }
    static int fail(int n) { throw new IllegalStateException("fail " + n); }
    int count;
    synchronized int locked(int n) { count += n; notify(); return count; }

    static int copyError(Object a, Object b, int len) {
        try { System.arraycopy(a, 0, b, 0, len); return 0; }
        catch (ArrayStoreException e) { return 1; }
        catch (IndexOutOfBoundsException e) { return 2; }
        catch (NullPointerException e) { return 3; }
    }
    static int notifyError(Object o) {
        try { o.notify(); return 0; }
        catch (IllegalMonitorStateException e) { return 1; }
    }
    static int forNameError(String name) {
        try { Class.forName(name); return 0; }
        catch (ClassNotFoundException e) { return 1; }
    }
    static class NoClone { Object copy() throws CloneNotSupportedException { return clone(); } }
    static class WithClone implements Cloneable {
        int a = 5; long b = -7; Object c = "c";
        Object copy() throws CloneNotSupportedException { return clone(); }
    }
    static class WithError {
        String name;
        WithError() { this(null); }
        WithError(String n) {
            if (n == null) throw new IllegalStateException("no name");
            name = n;
        }
    }
    static int invokeError(Method m, int n) throws Exception {
        try { m.invoke(null, new Object[] { new Integer(n) }); return 0; }
        catch (InvocationTargetException e) {
            return ("fail " + n).equals(e.getTargetException().getMessage()) ? 1 : 2;
        }
    }
    /** What a call by reflection throws, "/" for each InvocationTargetException around it. */
    static String thrown(Method m, Object obj, Object[] args) {
        try { m.invoke(obj, args); return "nothing"; }
        catch (Throwable t) { return unwrapped(t); }
    }
    static String unwrapped(Throwable t) {
        String s = "";
        while (t instanceof InvocationTargetException) {
            if (t.getCause() != ((InvocationTargetException) t).getTargetException()) return "wrong cause";
            t = ((InvocationTargetException) t).getTargetException();
            s = "/";
        }
        return s + t.getClass().getName();
    }
    static Method nest;
    static int levels;
    /** Calls itself by reflection: every level needs more of the C stack. */
    static Integer nest(Integer n) throws Exception {
        levels++;
        if (n.intValue() == 0) return n;
        return (Integer) nest.invoke(null, new Object[] { new Integer(n.intValue() - 1) });
    }
    static String trace(int n) {
        // the names of the callers, seen from a native method
        if (n > 0) return trace(n - 1);
        StackTraceElement[] e = new Throwable().getStackTrace();
        String s = "";
        for (int i = 0; i < e.length; i++) s += e[i].getMethodName() + " ";
        return s;
    }

    static void checks() throws Exception {
        boolean ok = true;
        long l = 0;
        double d = 0;
        NativeTest t = new NativeTest();

        // the first calls come from the interpreter, the later ones from
        // native code, so every check runs often enough
        for (int i = 0; i < 100; i++) ok &= Float.floatToIntBits(i * 0.5f) == Float.floatToRawIntBits(i * 0.5f) && Float.intBitsToFloat(Float.floatToIntBits(i * 0.5f)) == i * 0.5f;
        check("float bits", ok);
        check("float NaN", Float.floatToIntBits(Float.NaN) == 0x7fc00000);
        ok = true;
        for (int i = -50; i < 50; i++) {
            l = Double.doubleToLongBits(i * 0.25);
            ok &= Double.longBitsToDouble(l) == i * 0.25 && (l < 0) == (i < 0);
        }
        check("double bits", ok);
        check("double 1.5", Double.doubleToLongBits(1.5) == 0x3FF8000000000000L);
        ok = true;
        for (int i = 1; i < 60; i++) ok &= Math.sqrt((double) (i * i)) == i;
        check("sqrt", ok);
        ok = true;
        for (int i = 0; i < 60; i++) { d = Math.pow(2.0, (double) (i % 10)); ok &= Math.abs(d - (1 << (i % 10))) < 1e-9; }
        check("pow (two double arguments)", ok);
        ok = true;
        for (int i = 0; i < 60; i++) ok &= Math.floor(i + 0.75) == i && Math.ceil(i + 0.25) == i + 1 && Math.rint(i + 0.1) == i;
        check("floor ceil rint", ok);
        ok = true;
        l = System.currentTimeMillis();
        for (int i = 0; i < 100; i++) { long n = System.currentTimeMillis(); ok &= n >= l && n - l < 600000; l = n; }
        check("clock", ok);

        ok = true;
        for (int i = 0; i < 60; i++) ok &= depth(i % 30) == Float.floatToIntBits(2.0f) + i % 30;
        check("native calls at any depth", ok);
        // frames in the heap, behind the frame area
        check("deep recursion", depth(600) == Float.floatToIntBits(2.0f) + 600);

        Object[] things = { "text", new Integer(1), new int[3], new String[2], NativeTest.class };
        Class[] classes = { String.class, Integer.class, int[].class, String[].class, Class.class };
        ok = true;
        for (int i = 0; i < 100; i++) ok &= things[i % 5].getClass() == classes[i % 5];
        check("getClass", ok);
        ok = true;
        for (int i = 0; i < 100; i++)
            ok &= classes[i % 5].isInstance(things[i % 5]) && !classes[i % 5].isInstance(things[(i + 1) % 5]) &&
                  Object.class.isInstance(things[i % 5]) && !classes[i % 5].isInstance(null);
        check("isInstance", ok);
        ok = true;
        for (int i = 0; i < 100; i++) ok &= classes[i % 5].isArray() == (i % 5 == 2 || i % 5 == 3);
        check("isArray (boolean result)", ok);
        ok = true;
        for (int i = 0; i < 30; i++) ok &= ("a" + (i % 3)).intern() == ("a" + (i % 3)).intern();
        check("intern", ok);

        // copies
        int[] a = { 1, 2, 3, 4, 5, 6, 7, 8 };
        ok = true;
        for (int i = 0; i < 30; i++) {
            int[] b = (int[]) a.clone();
            ok &= b != a && b.length == 8 && b[7] == 8;
            b[0] = 9;
            ok &= a[0] == 1;
            WithClone w = new WithClone();
            w.a = i;
            WithClone v = (WithClone) w.copy();
            ok &= v != w && v.a == i && v.b == -7 && v.c == w.c && v.getClass() == WithClone.class;
        }
        check("clone", ok);
        ok = true;
        for (int i = 0; i < 30; i++) {
            try { new NoClone().copy(); ok = false; }
            catch (CloneNotSupportedException e) { }
        }
        check("clone: not supported", ok);
        ok = true;
        for (int i = 0; i < 30; i++) {
            String[] s = { "x", "y", "z" };
            Object[] o = new Object[3];
            String[] s2 = new String[3];
            System.arraycopy(s, 0, o, 0, 3);
            ok &= o[0] == "x" && o[2] == "z";
            System.arraycopy(o, 1, s2, 0, 2);
            ok &= s2[0] == "y" && s2[1] == "z" && s2[2] == null;
            o[1] = new Integer(i);
            ok &= copyError(o, s2, 3) == 1 && s2[0] == "x";       // up to the wrong one
            ok &= copyError(a, o, 1) == 1 && copyError("no", o, 1) == 1;
            ok &= copyError(s, o, 4) == 2 && copyError(null, o, 1) == 3 && copyError(s, o, -1) == 2;
            ok &= copyError(new Object[2][2], new Object[2], 2) == 0;
            ok &= copyError(s, new int[3][], 1) == 1 && copyError(o, new String[3][3], 1) == 1;
            ok &= copyError(s, new Comparable[3], 3) == 0 && copyError(o, new Runnable[3], 1) == 1;
        }
        check("arraycopy", ok);

        // exceptions
        ok = true;
        for (int i = 0; i < 30; i++) ok &= notifyError(t) == 1;
        check("notify without the lock", ok);
        ok = true;
        for (int i = 1; i <= 30; i++) ok &= t.locked(1) == i;
        check("notify with the lock", ok);
        ok = true;
        for (int i = 0; i < 20; i++) ok &= forNameError("no.such.Class" + (i & 1)) == 1 && forNameError("java.lang.String") == 0;
        check("forName", ok);

        // C functions that call Java methods
        Method m = NativeTest.class.getDeclaredMethod("fail", new Class[] { int.class });
        ok = true;
        for (int i = 0; i < 20; i++) ok &= invokeError(m, i) == 1;
        check("invoke: exception in the method", ok);
        Object[] one = { new Integer(1) };
        check("invoke: exception wrapped", thrown(m, null, one).equals("/java.lang.IllegalStateException"));
        check("invoke: wrong arguments", thrown(m, null, null).equals("java.lang.IllegalArgumentException") &&
              thrown(m, null, new Object[] { "1" }).equals("java.lang.IllegalArgumentException"));
        m = NativeTest.class.getDeclaredMethod("locked", new Class[] { int.class });
        check("invoke: wrong object", thrown(m, null, one).equals("java.lang.NullPointerException") &&
              thrown(m, "text", one).equals("java.lang.IllegalArgumentException") && thrown(m, t, one).equals("nothing"));
        Constructor c = WithError.class.getDeclaredConstructor(new Class[] { String.class });
        ok = true;
        for (int i = 0; i < 20; i++) {
            try { ok &= ((WithError) c.newInstance(new Object[] { "x" + i })).name.equals("x" + i); }
            catch (Throwable e) { ok = false; }
            try { c.newInstance(new Object[] { null }); ok = false; }
            catch (InvocationTargetException e) { ok &= e.getTargetException().getMessage().equals("no name"); }
        }
        check("newInstance: exception wrapped", ok);
        // Class.newInstance() throws it as it is
        try { WithError.class.newInstance(); ok = false; }
        catch (IllegalStateException e) { ok = "no name".equals(e.getMessage()); }
        check("Class.newInstance: exception not wrapped", ok);
        nest = NativeTest.class.getDeclaredMethod("nest", new Class[] { Integer.class });
        ok = true;
        for (int i = 0; i < 5; i++) {
            levels = 0;
            ok &= nest(new Integer(60)).intValue() == 0 && levels == 61;
            // endless
            try { nest(new Integer(-1)); ok = false; }
            catch (Throwable e) {
                String s = unwrapped(e);
                if (!s.equals("/java.lang.StackOverflowError")) { ok = false; System.out.println(s); }
            }
        }
        check("invoke: nested, stack overflow", ok);
        m = NativeTest.class.getDeclaredMethod("same", new Class[] { Object.class });
        ok = true;
        for (int i = 0; i < 20; i++) { Object o = things[i % 5]; ok &= m.invoke(null, new Object[] { o }) == o; }
        check("invoke", ok);
        m = NativeTest.class.getDeclaredMethod("depth", new Class[] { int.class });
        ok = true;
        for (int i = 0; i < 20; i++) ok &= ((Integer) m.invoke(null, new Object[] { new Integer(i) })).intValue() == Float.floatToIntBits(2.0f) + i;
        check("invoke: native methods inside", ok);
        Field f = NativeTest.class.getDeclaredField("count");
        ok = true;
        for (int i = 0; i < 30; i++) { f.setInt(t, i * 3); ok &= t.count == i * 3 && f.getInt(t) == i * 3; }
        check("Field.setInt getInt", ok);
        ok = true;
        String s = null;
        for (int i = 0; i < 20; i++) { s = trace(3); ok &= s.indexOf("trace trace trace trace checks main") >= 0; }
        check("stack trace", ok);
        if (!ok) System.out.println(s);
        // the results of native methods must survive the garbage collection
        ok = true;
        Object[] keep = new Object[50];
        for (int i = 0; i < 600; i++) {
            int[] b = (int[]) a.clone();
            b[3] = i;
            keep[i % 50] = b;
            if (i % 200 == 199) System.gc();
            ok &= ((int[]) keep[(i / 2) % 50])[4] == 5;
        }
        for (int i = 0; i < 50; i++) ok &= ((int[]) keep[i])[3] == 550 + i;
        check("clone and GC", ok);
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 0 && args[0].equals("check")) checks();
        else times(args.length > 1 ? Integer.parseInt(args[1]) : 2000);
    }
}

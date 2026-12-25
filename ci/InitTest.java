/*
 * File:    ci/InitTest.java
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


import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;

/**
 * Exceptions in static initializers. Prints what each use of such a class
 * throws; the JDK must print the same.
 *
 *   java InitTest            all but the threads
 *   java InitTest threads    two threads use the same class at once
 *   java InitTest main       ends with an uncaught exception
 */
public class InitTest {
    static int zero = 0;
    static int fail(String what) {
        if (what.length() != zero) throw new IllegalStateException("failed: " + what);
        return 1;
    }

    static class ByNew { static int v = fail("a"); }
    static class ByCall { static int v = fail("a"); static int f(int n) { return n; } }
    static class ByGet { static int v = fail("a"); }
    static class ByPut { static int v = fail("a"); }
    static class ByLong { static long v = fail("a"); static void set(long a, long b) { v = a + b; } }
    static class ByError { static int v; static { if (zero == 0) throw new IllegalStateError("no state"); } }
    static class IllegalStateError extends Error { IllegalStateError(String s) { super(s); } }
    static class Base { static int v = fail("a"); }
    static class Derived extends Base { static int w = 1; static int f() { return w; } }
    static class ByName { static int v = fail("a"); }
    static class ByMethod { static int v = fail("a"); public static int f() { return 1; } }
    static class ByConstructor { static int v = fail("a"); public ByConstructor() { } }
    static class ByField { public static int v = fail("a"); }
    static class ByLoop { static int v = fail("a"); static int f(int n) { return n; } }
    static class Hidden { static int v = new Inner().hashCode(); static class Inner { static int v = fail("a"); } }
    static class Caught { static int v = 5; static { try { fail("a"); } catch (IllegalStateException e) { v = 6; } } }
    static class Itself { static int a = 1; static Itself one = new Itself(); static int b = 2; int seen = a * 10 + b; }
    interface Constants { int V = fail("a"); }
    static class User implements Constants { static int f() { return 7; } }
    static class Fine { public static int v = "abc".length(); public static int w; static { w = v * 2; } }
    static class ByThread { static int v; static { try { Thread.sleep(1500); } catch (InterruptedException e) { } v = fail("a"); } }

    static String name(Throwable t) {
        return t == null ? "-" : t.getClass().getName() + "(" + t.getMessage() + ")";
    }

    static String use(int what) {
        int before = 3;
        try {
            switch (what) {
                case 0: return "" + (before + (new ByNew() == null ? 1 : 2));
                case 1: return "" + (before + ByCall.f(4));
                case 2: return "" + (before + ByGet.v);
                case 3: ByPut.v = before; return "put";
                case 4: ByLong.v = before * 5L; return "put";
                case 5: return "" + (before + ByError.v);
                case 6: return "" + (before + Derived.f());
                case 7: return "" + (before + Base.v);
                case 8: return "" + Class.forName("InitTest$ByName");
                case 9: return "" + ByMethod.class.getMethod("f", new Class[0]).invoke(null, new Object[0]);
                case 10: return "" + ByConstructor.class.getConstructors()[0].newInstance(new Object[0]);
                case 11: return "" + ByField.class.getField("v").getInt(null);
                case 12: return "" + Hidden.v;
                case 13: return "" + Caught.v;
                case 14: return "" + Itself.one.seen + " " + new Itself().seen;
                case 15: return "" + User.f();
                case 16: return "" + Constants.V;
                case 17: return "" + Fine.class.getField("w").getInt(null) + " " + Fine.v;
                case 18: return "" + ByName.class.newInstance();
                default: return null;
            }
        }
        catch (InvocationTargetException e) {
            return before + " wrapped " + name(e.getTargetException());
        }
        catch (Throwable t) {
            return before + " " + name(t) + " because of " + name(t.getCause());
        }
    }

    // the same call from byte code that the JIT has translated
    static int loop(int n) {
        int errors = 0;
        for (int i = 0; i < n; i++) {
            try {
                errors += ByLoop.f(0);
            }
            catch (ExceptionInInitializerError e) { errors += 1000; }
            catch (NoClassDefFoundError e) { errors++; }
        }
        return errors;
    }
    static int called(int n) { return n < 60 ? n : ByLoop.f(n) + 1; }
    static int calls() {
        int sum = 0;
        for (int i = 0; i < 100; i++) {
            try { sum += called(i); }
            catch (NoClassDefFoundError e) { sum += 10000; }
            finally { sum++; }
        }
        return sum;
    }

    static class User2 extends Thread {
        String result;
        public void run() {
            try { result = "" + ByThread.v; }
            catch (Throwable t) { result = t.getClass().getName(); }
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 0 && args[0].equals("main")) {
            System.out.println("before");
            System.out.println(ByGet.v);
        }
        else if (args.length > 0) {
            User2 a = new User2(), b = new User2();
            a.start();
            Thread.sleep(500);
            b.start();
            a.join();
            b.join();
            System.out.println("first " + a.result);
            System.out.println("second " + b.result);
        }
        else {
            for (int i = 0; i < 19; i++)
                for (int k = 0; k < 3; k++)
                    System.out.println(i + ": " + use(i));
            System.out.println("loop " + loop(200) + " " + loop(200));
            System.out.println("calls " + calls());
        }
        System.out.println("END");
    }
}

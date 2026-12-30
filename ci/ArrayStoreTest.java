/*
 * File:    ci/ArrayStoreTest.java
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

import java.util.*;

/**
 * Storing objects in arrays (aastore), and the messages of the exceptions
 * for arrays and casts. The output must be that of a JDK 8.
 *
 *   java ArrayStoreTest          every kind of object into every kind of array
 *   java ArrayStoreTest time     what storing costs (not for a comparison)
 */
public class ArrayStoreTest {
    interface Shape { }
    static class Round implements Shape { }
    static class Ball extends Round { }
    static class Box implements Shape, Cloneable { }

    static Object[] arrays() {
        return new Object[] {
            new Object[2], new String[2], new Number[2], new Integer[2], new Comparable[2], new Shape[2], new Round[2],
            new Ball[2], new Box[2], new Cloneable[2], new java.io.Serializable[2], new Object[2][], new String[2][],
            new Shape[2][], new int[2][], new int[2][2][], new Class[2], new Throwable[2] };
    }

    static Object[] values() {
        return new Object[] {
            null, new Object(), "text", new Integer(5), new Long(6), new Round(), new Ball(), new Box(), new Object[1],
            new String[1], new Ball[1], new Shape[1], new int[1], new int[1][1], new byte[1], String.class,
            new Error("e"), new ArrayList() };
    }

    // Often enough called for native code, with the exception in the
    // method, in the caller and in a method that gets inlined
    static void put(Object[] array, int i, Object value) {
        array[i] = value;
    }

    static boolean tryPut(Object[] array, int i, Object value) {
        try {
            array[i] = value;
            return true;
        }
        catch (ArrayStoreException e) {
            return false;
        }
    }

    // Many operands on the stack while the element is stored
    static int nested(Object[] array, Object value, int a, int b, int c) {
        return a * (b + (c - a) * ((array[a & 1] = value) == value ? b - c : a + 1000));
    }

    static void table(int round) {
        Object[] arrays = arrays(), values = values();
        StringBuffer line = new StringBuffer();
        int wrong = 0;
        for (int a = 0; a < arrays.length; a++) {
            Object[] array = (Object[]) arrays[a];
            Class type = array.getClass().getComponentType();
            for (int v = 0; v < values.length; v++) {
                Object value = values[v];
                boolean should = value == null || type.isInstance(value);
                boolean first = tryPut(array, 0, value);
                boolean second = true;
                try {
                    put(array, 1, value);
                }
                catch (ArrayStoreException e) {
                    second = false;
                    if (!value.getClass().getName().equals(e.getMessage())) wrong++;
                }
                int n = 0;
                try {
                    n = nested(array, value, 7 + v, 20 - a, 3);
                }
                catch (ArrayStoreException e) {
                    n = -1;
                }
                if (first != should || second != should) wrong++;
                if (should ? n != (7 + v) * (20 - a + (-4 - v) * (17 - a)) : n != -1) wrong++;
                if (should && (array[0] != value || array[1] != value)) wrong++;
                line.append(first ? '+' : '-');
            }
            line.append(' ');
        }
        if (round == 0 || wrong > 0) System.out.println("round " + round + ": " + line + " wrong " + wrong);
    }

    static void message(String name, Throwable e) {
        System.out.println(name + ": " + e);
    }

    static Object same(Object o) {
        return o;
    }

    static void messages(int rounds) {
        for (int i = 0; i < rounds; i++) {
            boolean last = i == rounds - 1;
            Object text = same("text"), strings = same(new String[] { "a" });
            try { int[] x = new int[2]; x[5 - i + i] = 1; }
            catch (ArrayIndexOutOfBoundsException e) { if (last) message("int[]", e); }
            try { long[] x = new long[2]; x[-1] = 1; }
            catch (ArrayIndexOutOfBoundsException e) { if (last) message("long[]", e); }
            try { Object x = ((Object[]) strings)[1]; }
            catch (ArrayIndexOutOfBoundsException e) { if (last) message("String[]", e); }
            try { Object[] x = (Object[]) strings; x[3] = text; }
            catch (ArrayIndexOutOfBoundsException e) { if (last) message("String[] =", e); }
            try { Object[] x = (Object[]) strings; x[0] = new Integer(1); }
            catch (ArrayStoreException e) { if (last) message("String[] = Integer", e); }
            try { Integer x = (Integer) text; }
            catch (ClassCastException e) { if (last) message("cast", e); }
            try { int[] x = (int[]) strings; }
            catch (ClassCastException e) { if (last) message("cast of an array", e); }
            try { Shape x = (Shape) text; }
            catch (ClassCastException e) { if (last) message("cast to an interface", e); }
        }
    }

    // --- times
    static void report(String name, long start, int count) {
        long ms = System.currentTimeMillis() - start;
        System.out.println("time " + name + " " + ms + " ms, " + ms * 1000000L / count + " ns each");
        System.gc();
    }

    static void fill(Object[] array, Object value, int rounds) {
        for (int r = 0; r < rounds; r++)
            for (int i = 0; i < array.length; i++) array[i] = value;
    }

    static void mixed(Object[] array, Object[] values, int rounds) {
        for (int r = 0; r < rounds; r++)
            for (int i = 0; i < array.length; i++) array[i] = values[i & 3];
    }

    static void sort(String[] names) {
        for (int i = 1; i < names.length; i++) {
            String s = names[i];
            int k = i;
            for (; k > 0 && names[k - 1].compareTo(s) > 0; k--) names[k] = names[k - 1];
            names[k] = s;
        }
    }

    static void times(int rounds) {
        int n = rounds * 1000;
        fill(new Object[1000], "x", 20);
        mixed(new Object[1000], new Object[4], 20);
        for (int pass = 0; pass < 2; pass++) {
            long t = System.currentTimeMillis();
            fill(new Object[1000], "x", rounds);
            report("Object[] = String", t, n);
            t = System.currentTimeMillis();
            fill(new String[1000], "x", rounds);
            report("String[] = String", t, n);
            t = System.currentTimeMillis();
            fill(new String[1000], null, rounds);
            report("String[] = null", t, n);
            t = System.currentTimeMillis();
            fill(new Shape[1000], new Ball(), rounds);
            report("Shape[] = Ball", t, n);
            t = System.currentTimeMillis();
            mixed(new Shape[1000], new Object[] { new Ball(), new Box(), new Ball(), new Box() }, rounds);
            report("Shape[] = 2 classes", t, n);
            t = System.currentTimeMillis();
            mixed(new Shape[1000], new Object[] { new Ball(), new Box(), new Round(), new Box() }, rounds);
            report("Shape[] = 3 classes", t, n);
            String[] names = new String[200];
            Random random = new Random(1);
            for (int i = 0; i < names.length; i++) names[i] = "n" + random.nextInt(10000);
            t = System.currentTimeMillis();
            sort(names);
            report("sort 200 names", t, 10000);
            Vector v = new Vector();
            t = System.currentTimeMillis();
            for (int i = 0; i < n / 10; i++) v.addElement("x");
            report("Vector.addElement", t, n / 10);
        }
    }

    public static void main(String[] args) {
        if (args.length > 0) {
            times(args.length > 1 ? Integer.parseInt(args[1]) : 100);
            return;
        }
        for (int i = 0; i < 30; i++) table(i);
        messages(1);
        messages(50);
        System.out.println("ALL OK");
    }
}

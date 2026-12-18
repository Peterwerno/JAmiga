/*
 * File:    classpath/Bench.java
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
 * Small benchmarks for the VM: each test runs a fixed number of rounds of
 * one kind of work and prints the time it took. Used to compare the
 * interpreter before and after changes (and later the JIT).
 *
 * Usage: java Bench [rounds]   (default 2000)
 * Output: one line per test, "bench <name> <rounds> <ms> ms <check>"
 */
public class Bench {
    private int counter;
    private static int staticCounter;

    static class Shape {
        int area() { return 1; }
    }

    static class Box extends Shape {
        int w, h;
        Box(int w, int h) { this.w = w; this.h = h; }
        int area() { return w * h; }
    }

    static int add(int a, int b) {
        return a + b;
    }

    int getCounter() {
        return counter;
    }

    static long time() {
        return System.currentTimeMillis();
    }

    static void report(String name, int rounds, long start, long check) {
        long ms = time() - start;
        System.out.println("bench " + name + " " + rounds + " " + ms + " ms " + check);
    }

    /** int arithmetic and a loop: only local variables */
    static int intLoop(int rounds) {
        int sum = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                sum += (i * 3) ^ (j << 2);
                sum -= i >> 1;
            }
        }
        return sum;
    }

    /** reading and writing an instance field */
    int fieldLoop(int rounds) {
        counter = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                counter += j;
            }
        }
        return counter;
    }

    /** reading and writing a static field */
    static int staticLoop(int rounds) {
        staticCounter = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                staticCounter += j;
            }
        }
        return staticCounter;
    }

    /** int[] stores and loads */
    static int arrayLoop(int rounds) {
        int[] a = new int[100];
        int sum = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                a[(i + j) % 100] = j;
                sum += a[j];
            }
        }
        return sum;
    }

    /** static method calls */
    static int staticCalls(int rounds) {
        int sum = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                sum = add(sum, j);
            }
        }
        return sum;
    }

    /** virtual calls through a superclass reference */
    static int virtualCalls(int rounds) {
        Shape s = new Box(2, 3);
        int sum = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                sum += s.area();
            }
        }
        return sum;
    }

    /** a getter, as used everywhere in AWT */
    int getterCalls(int rounds) {
        counter = 1;
        int sum = 0;
        for (int i = 0; i < rounds; i++) {
            for (int j = 0; j < 10; j++) {
                sum += getCounter();
            }
        }
        return sum;
    }

    /** creating small objects (and garbage collection) */
    static int allocation(int rounds) {
        int sum = 0;
        for (int i = 0; i < rounds; i++) {
            Box b = new Box(i, 2);
            sum += b.w;
        }
        return sum;
    }

    /** double arithmetic (math libraries on a plain 68000/68020) */
    static long doubleLoop(int rounds) {
        double d = 0.0;
        for (int i = 0; i < rounds; i++) {
            d = d * 0.5 + i;
        }
        return (long) d;
    }

    /** string concatenation */
    static int strings(int rounds) {
        int len = 0;
        for (int i = 0; i < rounds / 10; i++) {
            String s = "x" + i + "y";
            len += s.length();
        }
        return len;
    }

    public static void main(String[] args) {
        int rounds = 2000;
        if (args.length > 0) rounds = Integer.parseInt(args[0]);
        Bench b = new Bench();
        long all = time();
        long t;

        t = time(); report("intLoop", rounds, t, intLoop(rounds));
        t = time(); report("fieldLoop", rounds, t, b.fieldLoop(rounds));
        t = time(); report("staticLoop", rounds, t, staticLoop(rounds));
        t = time(); report("arrayLoop", rounds, t, arrayLoop(rounds));
        t = time(); report("staticCalls", rounds, t, staticCalls(rounds));
        t = time(); report("virtualCalls", rounds, t, virtualCalls(rounds));
        t = time(); report("getterCalls", rounds, t, b.getterCalls(rounds));
        t = time(); report("allocation", rounds, t, allocation(rounds));
        t = time(); report("doubleLoop", rounds, t, doubleLoop(rounds));
        t = time(); report("strings", rounds, t, strings(rounds));
        report("total", rounds, all, 0);
    }
}

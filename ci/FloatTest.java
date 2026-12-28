/*
 * File:    ci/FloatTest.java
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
 * Floating point in native code.
 *
 *   FloatTest check   prints results as bits; must be the same as with the
 *                     JDK (not with the AROS libraries on a 68000)
 *   FloatTest threads five threads that calculate at the same time (order of
 *                     the lines may differ)
 *   FloatTest time    microseconds for each operation
 */
public class FloatTest {
    static double sd = 1.5;
    static float sf = 2.5f;
    double fd = 0.75;
    float ff = 0.25f;

    /* ------------------------------------------------------------ check */

    static final double[] D = {
        0.0, -0.0, 1.0, -1.0, 0.1, 0.2, 0.5, 1.5, 2.5, -2.5, 3.0, 1.0 / 3.0, 10.0, 1e10, -1e10, 123456.789,
        2147483647.0, 2147483648.0, -2147483648.0, -2147483649.0, 4294967296.5, 9.3e18, -9.3e18, 1e300, 1e-300,
        1.7976931348623157e308, 2.2250738585072014e-308, Double.POSITIVE_INFINITY, Double.NEGATIVE_INFINITY,
        Double.NaN, 4503599627370497.5, 0.9999999999999999, 1.0000000000000002
    };
    static final float[] F = {
        0.0f, -0.0f, 1.0f, -1.0f, 0.1f, 0.2f, 0.5f, 1.5f, -2.5f, 3.0f, 1.0f / 3.0f, 1e10f, 16777217.0f, 2147483648.0f,
        -2147483648.0f, 1e30f, 1e-30f, 3.4028235e38f, 1.17549435e-38f, Float.POSITIVE_INFINITY,
        Float.NEGATIVE_INFINITY, Float.NaN, 0.99999994f, 1.0000001f
    };

    static int hash;

    static void put(double d) {
        long l = Double.doubleToLongBits(d);
        hash = hash * 31 + (int) (l >>> 32);
        hash = hash * 31 + (int) l;
    }

    static void put(float f) {
        hash = hash * 31 + Float.floatToIntBits(f);
    }

    static void put(int i) {
        hash = hash * 31 + i;
    }

    static void put(long l) {
        put((int) (l >>> 32));
        put((int) l);
    }

    static void show(String name) {
        System.out.println(name + " " + Integer.toHexString(hash));
        hash = 0;
    }

    static double add(double a, double b) { return a + b; }
    static double sub(double a, double b) { return a - b; }
    static double mul(double a, double b) { return a * b; }
    static double div(double a, double b) { return a / b; }
    static double rem(double a, double b) { return a % b; }
    static float add(float a, float b) { return a + b; }
    static float sub(float a, float b) { return a - b; }
    static float mul(float a, float b) { return a * b; }
    static float div(float a, float b) { return a / b; }
    static float rem(float a, float b) { return a % b; }

    /** every branch, also with NaN */
    static int compare(double a, double b) {
        int r = 0;
        if (a < b) r |= 1;
        if (a <= b) r |= 2;
        if (a > b) r |= 4;
        if (a >= b) r |= 8;
        if (a == b) r |= 16;
        if (a != b) r |= 32;
        if (!(a < b)) r |= 64;
        if (!(a >= b)) r |= 128;
        boolean x = a < b, y = a > b;
        return r | (x ? 256 : 0) | (y ? 512 : 0);
    }

    static int compare(float a, float b) {
        int r = 0;
        if (a < b) r |= 1;
        if (a <= b) r |= 2;
        if (a > b) r |= 4;
        if (a >= b) r |= 8;
        if (a == b) r |= 16;
        if (a != b) r |= 32;
        if (!(a < b)) r |= 64;
        if (!(a >= b)) r |= 128;
        boolean x = a < b, y = a > b;
        return r | (x ? 256 : 0) | (y ? 512 : 0);
    }

    static double many(double a, double b, double c, double d) {
        return (a + b) * (c - d) + ((a - c) * (b + d) - (a * b + c * d)) / ((a + 1.0) + (b + (c + (d + 2.0))));
    }

    static float many(float a, float b, float c, float d) {
        return (a + b) * (c - d) + ((a - c) * (b + d) - (a * b + c * d)) / ((a + 1.0f) + (b + (c + (d + 2.0f))));
    }

    /** more values at the same time than there are registers in the FPU */
    static double deep(double[] v, int i) {
        return v[i] + (v[i + 1] - (v[i + 2] * (v[i + 3] + (v[i + 4] - (v[i + 5] * (v[i + 6] + (v[i + 7]
            - (v[i + 8] * (v[i + 9] + v[i + 10])))))))));
    }

    double fields(double x) {
        fd += x;
        sd = sd * 0.5 + fd;
        ff = (float) (ff + x);
        sf -= ff;
        fd = -fd;
        return fd * sd + ff / sf;
    }

    static double mixed(int i, long l, float f, double d) {
        double r = i + d;
        r -= l;
        r += f * i;
        long k = (long) r + l;
        int n = (int) d + (int) f;
        float g = (float) d - (float) l;
        return r + k - n + g;
    }

    static double call(double x) {
        return Math.sqrt(x * x + 1.0) + Math.abs(-x) + Math.max(x, 2.0) + Math.floor(x) - Math.ceil(x * 0.5) + Math.rint(x);
    }

    static double caught(double[] v, int i, double x) {
        double y = x * 2.0;
        try {
            y += v[i];
            y = y * 3.0 + v[i + 1];
            x += y;
        } catch (ArrayIndexOutOfBoundsException e) {
            return y + x;
        }
        return y - x;
    }

    static void swap(double[] v) {
        for (int i = 0; i + 1 < v.length; i += 2) {
            double t = v[i];
            v[i] = v[i + 1];
            v[i + 1] = t;
            v[i] += t++;
            v[i + 1] = v[i] = t;
        }
    }

    static void check() {
        int n = D.length, m = F.length;
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
            put(add(D[i], D[j]));
        }
        show("dadd");
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) put(sub(D[i], D[j]));
        show("dsub");
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) put(mul(D[i], D[j]));
        show("dmul");
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) put(div(D[i], D[j]));
        show("ddiv");
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) put(compare(D[i], D[j]));
        show("dcmp");
        for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) put(add(F[i], F[j]));
        show("fadd");
        for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) put(sub(F[i], F[j]));
        show("fsub");
        for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) put(mul(F[i], F[j]));
        show("fmul");
        for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) put(div(F[i], F[j]));
        show("fdiv");
        for (int i = 0; i < m; i++) for (int j = 0; j < m; j++) put(compare(F[i], F[j]));
        show("fcmp");
        for (int i = 2; i < 12; i++) for (int j = 2; j < 12; j++) {
            put(rem(D[i], D[j]));
            put(rem((float) D[i], (float) D[j]));
        }
        show("rem");
        for (int i = 0; i < n; i++) {
            double d = D[i];
            put((int) d);
            put((long) d);
            put((float) d);
            put(-d);
        }
        show("d2x");
        for (int i = 0; i < m; i++) {
            float f = F[i];
            put((int) f);
            put((long) f);
            put((double) f);
            put(-f);
        }
        show("f2x");
        int x = 1;
        for (int i = 0; i < 100; i++) {
            put((double) x);
            put((float) x);
            put((double) ((long) x * x));
            put((float) ((long) x * x));
            x = x * -1103515245 + 12345;
        }
        put((double) Integer.MIN_VALUE);
        put((float) Integer.MAX_VALUE);
        show("x2d");
        for (int i = 0; i < 20; i++) {
            put(many(D[i], D[i + 1], D[i + 2], D[i + 3]));
            put(many(F[i], F[i + 1], F[i + 2], F[i + 3]));
            put(deep(D, i));
        }
        show("many");
        FloatTest t = new FloatTest();
        for (int i = 0; i < 40; i++) put(t.fields(i * 0.1));
        put(sd);
        put(sf);
        show("fields");
        for (int i = 0; i < 40; i++) put(mixed(i * 1000 - 7, i * 123456789012L, i * 0.3f, i * 1234.5678));
        show("mixed");
        for (int i = 0; i < 40; i++) put(call(i * 1.7 - 20.0));
        show("calls");
        for (int i = -10; i < n + 5; i++) put(caught(D, i, i * 0.7));
        show("exceptions");
        double[] v = new double[21];
        for (int k = 0; k < 10; k++) {
            for (int i = 0; i < v.length; i++) v[i] += i * 0.1;
            swap(v);
        }
        for (int i = 0; i < v.length; i++) put(v[i]);
        show("arrays");
    }

    /* ------------------------------------------------------------- time */

    static final int N = 2000;
    static long empty;

    static void result(String name, long start, int ops, double value) {
        long ms = System.currentTimeMillis() - start;
        System.out.println(name + ": " + ((ms - empty) * 1000 / ops) + " us");
        sd = value;
    }

    static int loopEmpty(int n) {
        int x = 0;
        for (int i = 0; i < n; i++) x += i;
        return x;
    }

    static double loopAdd(int n, double a, double b) {
        for (int i = 0; i < n; i++) { a = a + b; b = b + a; a = a - b; b = b - a; }
        return a;
    }

    static double loopMul(int n, double a, double b) {
        double c = a;
        for (int i = 0; i < n; i++) { c = a * b; c = c * b; c = c * a; c = c * b; }
        return c;
    }

    static double loopDiv(int n, double a, double b) {
        double c = a;
        for (int i = 0; i < n; i++) { c = a / b; c = c / b; c = c / a; c = c / b; }
        return c;
    }

    static float loopFAdd(int n, float a, float b) {
        for (int i = 0; i < n; i++) { a = a + b; b = b + a; a = a - b; b = b - a; }
        return a;
    }

    static float loopFMul(int n, float a, float b) {
        float c = a;
        for (int i = 0; i < n; i++) { c = a * b; c = c * b; c = c * a; c = c * b; }
        return c;
    }

    static int loopCmp(int n, double a, double b) {
        int c = 0;
        for (int i = 0; i < n; i++) { if (a < b) c++; if (a > b) c--; if (a <= b) c++; if (b >= a) c--; }
        return c;
    }

    static double loopConv(int n, int a) {
        double d = 0;
        for (int i = 0; i < n; i++) { d = a; a = (int) d; d = a; a = (int) d; }
        return d;
    }

    static float loopConv2(int n, float a) {
        double d = 0;
        for (int i = 0; i < n; i++) { d = a; a = (float) d; d = a; a = (float) d; }
        return a;
    }

    static double loopSqrt(int n, double a) {
        double c = 0;
        for (int i = 0; i < n; i++) c = Math.sqrt(a);
        return c;
    }

    static double loopSin(int n, double a) {
        double c = 0;
        for (int i = 0; i < n; i++) c = Math.sin(a);
        return c;
    }

    static int mandelbrot(int size, int max) {
        int sum = 0;
        for (int py = 0; py < size; py++) {
            double ci = py * 2.0 / size - 1.0;
            for (int px = 0; px < size; px++) {
                double cr = px * 3.0 / size - 2.0, zr = 0, zi = 0;
                int n = 0;
                while (n < max && zr * zr + zi * zi < 4.0) {
                    double t = zr * zr - zi * zi + cr;
                    zi = 2.0 * zr * zi + ci;
                    zr = t;
                    n++;
                }
                sum += n;
            }
        }
        return sum;
    }

    static double matrix(int n) {
        double[][] a = new double[n][n], b = new double[n][n], c = new double[n][n];
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { a[i][j] = i + j; b[i][j] = i - j; }
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
            double s = 0;
            for (int k = 0; k < n; k++) s += a[i][k] * b[k][j];
            c[i][j] = s;
        }
        return c[1][n - 1];
    }

    static void time() {
        long t;
        double r = loopEmpty(10) + loopAdd(10, 1, 2) + loopMul(10, 1, 2) + loopDiv(10, 1, 2) + loopFAdd(10, 1, 2)
            + loopFMul(10, 1, 2) + loopCmp(10, 1, 2) + loopConv(10, 1) + loopConv2(10, 1) + loopSqrt(10, 2) + loopSin(10, 2);
        t = System.currentTimeMillis();
        loopEmpty(N);
        empty = System.currentTimeMillis() - t;
        t = System.currentTimeMillis(); r = loopAdd(N, 1.1, 2.3); result("double add", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopMul(N, 1.1, 2.3); result("double mul", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopDiv(N, 1.1, 2.3); result("double div", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopFAdd(N, 1.1f, 2.3f); result("float add", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopFMul(N, 1.1f, 2.3f); result("float mul", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopCmp(N, 1.1, 2.3); result("double compare", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopConv(N, 12345); result("int <-> double", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopConv2(N, 12345); result("float <-> double", t, 4 * N, r);
        t = System.currentTimeMillis(); r = loopSqrt(N / 4, 12345); result("sqrt", t, N / 4, r);
        t = System.currentTimeMillis(); r = loopSin(N / 4, 12345); result("sin", t, N / 4, r);
        empty = 0;
        t = System.currentTimeMillis();
        r = mandelbrot(20, 30);
        System.out.println("mandelbrot: " + (System.currentTimeMillis() - t) + " ms " + (int) r);
        t = System.currentTimeMillis();
        r = matrix(16);
        System.out.println("matrix: " + (System.currentTimeMillis() - t) + " ms " + (int) r);
    }

    /* Many values in registers for a long time, different for each start */
    static double work(int start, int n) {
        double a = start, b = 1 / a, c = a + b, d = 0;
        float f = start;
        for (int i = 1; i < n; i++) {
            d = d * 0.5 + (a * b - c) / (c + i * b) + Math.sqrt(a + i);
            f = f * 0.75f + i;
            a = a + b * f;
            if (a > 1e6) a = a / c;
        }
        return a + c + d + f;
    }

    static int wrong;
    static final Object lock = new Object();

    /** Threads that calculate at the same time must not disturb each other */
    static void threads() {
        Thread[] t = new Thread[5];
        for (int i = 0; i < t.length; i++) {
            final int start = i + 3;
            t[i] = new Thread() {
                public void run() {
                    double first = work(start, 3000);
                    for (int k = 0; k < 40; k++) {
                        double x = work(start, 3000);
                        if (x != first) {
                            synchronized (lock) { wrong++; }
                            System.out.println("thread " + start + ": " + Long.toHexString(Double.doubleToLongBits(x))
                                    + " not " + Long.toHexString(Double.doubleToLongBits(first)));
                        }
                    }
                    synchronized (lock) {
                        System.out.println("thread " + start + " " + Long.toHexString(Double.doubleToLongBits(first)));
                    }
                }
            };
        }
        for (int i = 0; i < t.length; i++) t[i].start();
        for (int i = 0; i < t.length; i++) {
            try {
                t[i].join();
            } catch (InterruptedException e) {
            }
        }
        System.out.println(wrong == 0 ? "ALL OK" : wrong + " wrong");
    }

    public static void main(String[] args) {
        if (args.length > 0 && args[0].equals("time")) time();
        else if (args.length > 0 && args[0].equals("threads")) threads();
        else check();
    }
}

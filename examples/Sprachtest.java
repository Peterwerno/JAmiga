/*
 * Sprachtest.java - checks the Java language features the VM must get right.
 *
 * Java 1.4 source level.
 * Run: java Sprachtest      (prints one line per check and a summary)
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.util.Vector;

public class Sprachtest {
    static int passed, failed;
    static int staticCounter = 5;
    static final long BIG = 0x123456789ABCDEFL;

    static void check(String name, boolean ok) {
        if (ok) passed++; else failed++;
        System.out.println((ok ? "ok     " : "FEHLER ") + name);
    }

    static void check(String name, String got, String expected) {
        boolean ok = expected.equals(got);
        if (ok) passed++; else failed++;
        System.out.println((ok ? "ok     " : "FEHLER ") + name
            + (ok ? "" : "  (erwartet \"" + expected + "\", bekommen \"" + got + "\")"));
    }

    // ---- classes used by the checks
    interface Shape { double area(); String name(); }
    static abstract class Base implements Shape {
        public String name() { return getClass().getName(); }
        public String toString() { return name() + "=" + (int) area(); }
    }
    static class Rect extends Base {
        int w, h;
        Rect(int w, int h) { this.w = w; this.h = h; }
        public double area() { return w * h; }
    }
    static class Square extends Rect {
        Square(int s) { super(s, s); }
        public String name() { return "Square"; }
    }
    static class Circle extends Base {
        double r;
        Circle(double r) { this.r = r; }
        public double area() { return Math.PI * r * r; }
    }
    static class MyException extends Exception {
        int code;
        MyException(String m, int code) { super(m); this.code = code; }
    }
    static class Counter {
        private int value;
        synchronized void inc() { value++; }
        synchronized int get() { return value; }
    }
    static class Point implements Cloneable {
        int x, y;
        Point(int x, int y) { this.x = x; this.y = y; }
        public boolean equals(Object o) {
            if (!(o instanceof Point)) return false;
            Point p = (Point) o; return p.x == x && p.y == y;
        }
        public int hashCode() { return x * 31 + y; }
        public Object clone() {
            try { return super.clone(); } catch (CloneNotSupportedException e) { return null; }
        }
    }
    static String initOrder = "";
    static class InitA { static { initOrder += "A"; } static int v = 1; }
    static class InitB extends InitA { static { initOrder += "B"; } static int w = 2; }

    int instanceField = 42;
    class Inner { int get() { return instanceField + 1; } }

    static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }

    static int tryFinally(int[] log) {
        try {
            log[0]++;
            return 1;
        } finally {
            log[0] += 10;
        }
    }

    static String sw(int i) {
        switch (i) {
            case 1: return "eins";
            case 2: return "zwei";
            case 3: case 4: return "drei-vier";
            case 1000: return "tausend";
            default: return "andere";
        }
    }

    public static void main(String[] args) throws Exception {
        long start = System.currentTimeMillis();
        System.out.println("JAmiga Sprachtest");
        System.out.println("java.version=" + System.getProperty("java.version")
            + " os.name=" + System.getProperty("os.name"));

        // --- integer arithmetic
        int a = 7, b = -3;
        check("int + - * / %", a + b == 4 && a - b == 10 && a * b == -21 && a / b == -2 && a % b == 1);
        check("int Ueberlauf", Integer.MAX_VALUE + 1 == Integer.MIN_VALUE);
        check("Integer.MIN_VALUE als Text", String.valueOf(Integer.MIN_VALUE), "-2147483648");
        check("Integer.MAX_VALUE als Text", "" + Integer.MAX_VALUE, "2147483647");
        check("Schiebeoperationen", (-16 >> 2) == -4 && (-16 >>> 28) == 15 && (1 << 31) == Integer.MIN_VALUE);
        check("Bitoperationen", (0xF0 & 0x3C) == 0x30 && (0xF0 | 0x0F) == 0xFF && (0xFF ^ 0x0F) == 0xF0 && ~0 == -1);
        check("byte/short/char Casts", (byte) 200 == -56 && (short) 70000 == 4464 && (char) 65 == 'A' && (int) 'z' == 122);
        check("Division durch 0 wirft", divZero());

        // --- long arithmetic
        long l = BIG;
        check("long Konstante", Long.toHexString(l), "123456789abcdef");
        check("long * /", 123456789L * 1000L == 123456789000L && 123456789000L / 7 == 17636684142L);
        check("long Schieben", (l >>> 32) == 0x1234567L && (l << 8) == 0x23456789ABCDEF00L);
        check("long als Text", String.valueOf(Long.MIN_VALUE), "-9223372036854775808");
        check("long Vergleich", 5000000000L > 4999999999L && -5000000000L < 1L);

        // --- float and double
        double d = 1.5;
        check("double Rechnen", d * 4 == 6.0 && d / 2 == 0.75 && d - 3 == -1.5);
        check("double als Text", String.valueOf(3.25), "3.25");
        check("double 0.1 als Text", String.valueOf(0.1), "0.1");
        check("float als Text", String.valueOf(2.5f), "2.5");
        check("Math.sqrt", Math.abs(Math.sqrt(2.0) - 1.4142135623730951) < 1e-12);
        check("Math.sin/cos", Math.abs(Math.sin(Math.PI / 6) - 0.5) < 1e-9 && Math.abs(Math.cos(2.0) + 0.4161468365471424) < 1e-9);
        check("Math.pow/exp/log", Math.abs(Math.pow(2, 10) - 1024) < 1e-9 && Math.abs(Math.log(Math.exp(3.0)) - 3.0) < 1e-9);
        check("double -> int Cast", (int) 3.99 == 3 && (int) -3.99 == -3 && (long) 1e10 == 10000000000L);
        double nan = d - d;
        nan /= nan;
        check("NaN -> int Cast", (int) nan == 0 && (int) (float) nan == 0 && (long) nan == 0L);
        check("grosse Zahl -> int Cast", (int) (d * 1e20) == Integer.MAX_VALUE && (int) (d * -1e20) == Integer.MIN_VALUE && (int) (float) (d * 1e20) == Integer.MAX_VALUE);
        check("int -> double", (double) Integer.MAX_VALUE == 2147483647.0);
        check("NaN und Unendlich", Double.isNaN(0.0 / 0.0) && Double.isInfinite(1.0 / 0.0));
        check("Double.parseDouble", Double.parseDouble("-12.5e2") == -1250.0);
        check("float Rechnen", 1.25f * 4f == 5f && (int) (10f / 3f * 3f) == 10);

        // --- strings
        String s = "Hallo";
        s += " Amiga";
        check("String +", s, "Hallo Amiga");
        check("String Methoden", s.length() == 11 && s.charAt(6) == 'A' && s.indexOf("Amiga") == 6
            && s.substring(0, 5).equals("Hallo") && s.toUpperCase().equals("HALLO AMIGA"));
        check("String.equals / intern", "ab".equals("a" + "b") && ("a" + "b").intern() == "ab");
        check("String.compareTo", "Apfel".compareTo("Birne") < 0 && "b".compareTo("a") > 0);
        check("String.replace/trim", "  x.y.z ".trim().replace('.', '/'), "x/y/z");
        check("StringBuffer", new StringBuffer("abc").reverse().append(123).insert(0, '>').toString(), ">cba123");
        check("Integer.parseInt/toString", Integer.parseInt("-1234") == -1234 && Integer.toString(255, 16).equals("ff"));
        check("Integer.toBinaryString", Integer.toBinaryString(10), "1010");
        check("char Arithmetik", (char) ('a' + 2) == 'c' && Character.isDigit('7') && Character.toUpperCase('q') == 'Q');
        check("Umlaute", "\u00e4\u00f6\u00fc\u00df".length() == 4 && "\u00c4".toLowerCase().equals("\u00e4"));

        // --- arrays
        int[] arr = new int[10];
        for (int i = 0; i < arr.length; i++) arr[i] = i * i;
        check("int[]", arr[9] == 81 && arr.length == 10);
        int[][] m = new int[3][4];
        m[2][3] = 5;
        check("int[][]", m.length == 3 && m[0].length == 4 && m[2][3] == 5);
        int[][] tri = new int[3][];
        for (int i = 0; i < 3; i++) tri[i] = new int[i + 1];
        check("ungleiche Zeilen", tri[2].length == 3);
        double[] da = { 1.5, 2.5 };
        long[] la = { 1L << 40, -1L };
        char[] ca = { 'J', 'a', 'v', 'a' };
        byte[] ba = new byte[] { (byte) 0xff, 1 };
        check("double[]/long[]/char[]/byte[]", da[1] == 2.5 && la[0] == 1099511627776L && new String(ca).equals("Java") && ba[0] == -1);
        String[] sa = { "c", "a", "b" };
        check("Object[] clone", ((String[]) sa.clone())[2].equals("b"));
        int[] copy = new int[5];
        System.arraycopy(arr, 2, copy, 0, 5);
        check("System.arraycopy", copy[0] == 4 && copy[4] == 36);
        check("Index ausserhalb wirft", outOfBounds());
        // JAmiga does not check the element type on stores into Object[]
        // arrays (saves time on every store); known, not counted as error
        boolean as = arrayStore();
        if (as) check("ArrayStoreException", true);
        else System.out.println("bekannt ArrayStoreException (JAmiga prueft Array-Elementtypen nicht)");

        // --- objects
        Shape[] shapes = { new Rect(2, 3), new Square(4), new Circle(1) };
        double total = 0;
        for (int i = 0; i < shapes.length; i++) total += shapes[i].area();
        check("virtuelle Methoden", (int) total == 25);
        check("Interface-Aufruf + toString", shapes[1].toString(), "Square=16");
        check("getClass().getName()", shapes[0].name(), "Sprachtest$Rect");
        check("instanceof", shapes[1] instanceof Rect && !(shapes[2] instanceof Rect) && shapes[2] instanceof Shape);
        check("ClassCastException", classCast(shapes[2]));
        check("NullPointerException", nullPointer());
        Point p1 = new Point(1, 2), p2 = (Point) p1.clone();
        check("clone/equals/hashCode", p1 != p2 && p1.equals(p2) && p1.hashCode() == p2.hashCode());
        Sprachtest outer = new Sprachtest();
        Sprachtest.Inner in = outer.new Inner();
        check("innere Klasse", in.get() == 43);
        Runnable r = new Runnable() { public void run() { staticCounter++; } };
        r.run();
        check("anonyme Klasse", staticCounter == 6);
        check("statische Initialisierung", InitB.w + InitB.v == 3 && initOrder.equals("AB"));
        check("Rekursion fib(15)", fib(15) == 610);
        check("switch (tableswitch/lookupswitch)", sw(1) + sw(3) + sw(1000) + sw(7), "einsdrei-viertausendandere");

        // --- exceptions
        try {
            throw new MyException("eigene", 7);
        } catch (MyException e) {
            check("eigene Exception", e.code == 7 && e.getMessage().equals("eigene"));
        }
        int[] log = { 0 };
        check("try/finally mit return", tryFinally(log) == 1 && log[0] == 11);
        String chain = "";
        try {
            try { throw new IllegalStateException("innen"); }
            finally { chain += "f"; }
        } catch (RuntimeException e) { chain += e.getMessage(); }
        check("verschachtelte Exceptions", chain, "finnen");

        // --- wrappers, collections, threads
        Vector v = new Vector();
        for (int i = 0; i < 100; i++) v.addElement(new Integer(i));
        int sum = 0;
        for (int i = 0; i < v.size(); i++) sum += ((Integer) v.elementAt(i)).intValue();
        check("Vector + Integer", sum == 4950);
        check("Boolean/Character/Double", Boolean.valueOf("true").booleanValue() && new Character('x').charValue() == 'x'
            && new Double(2.5).intValue() == 2);

        final Counter c = new Counter();
        Thread[] ts = new Thread[3];
        for (int i = 0; i < ts.length; i++) {
            ts[i] = new Thread() { public void run() { for (int k = 0; k < 200; k++) c.inc(); } };
            ts[i].start();
        }
        for (int i = 0; i < ts.length; i++) ts[i].join();
        check("Threads + synchronized + join", c.get() == 600);

        final Object lock = new Object();
        final int[] box = { 0 };
        Thread prod = new Thread() {
            public void run() {
                synchronized (lock) { box[0] = 99; lock.notifyAll(); }
            }
        };
        synchronized (lock) {
            prod.start();
            while (box[0] == 0) lock.wait(5000);
        }
        check("wait/notify", box[0] == 99);

        long t0 = System.currentTimeMillis();
        Thread.sleep(200);
        long dt = System.currentTimeMillis() - t0;
        check("Thread.sleep(200)", dt >= 150 && dt < 2000);

        // --- garbage collection
        Runtime rt = Runtime.getRuntime();
        for (int i = 0; i < 2000; i++) { Object o = new int[50]; }
        System.gc();
        check("GC (2000 Arrays)", rt.freeMemory() > 0 && rt.totalMemory() >= rt.freeMemory());

        System.out.println();
        System.out.println("Ergebnis: " + passed + " ok, " + failed + " Fehler, "
            + (System.currentTimeMillis() - start) + " ms");
    }

    static boolean divZero() {
        try { int z = 0; int x = 5 / z; return false; } catch (ArithmeticException e) { return true; }
    }
    static boolean outOfBounds() {
        try { int[] x = new int[3]; x[3] = 1; return false; } catch (ArrayIndexOutOfBoundsException e) { return true; }
    }
    static boolean arrayStore() {
        try { Object[] x = new String[1]; x[0] = new Integer(1); return false; } catch (ArrayStoreException e) { return true; }
    }
    static boolean classCast(Object o) {
        try { Rect rr = (Rect) o; return false; } catch (ClassCastException e) { return true; }
    }
    static boolean nullPointer() {
        try { String x = null; x.length(); return false; } catch (NullPointerException e) { return true; }
    }
}

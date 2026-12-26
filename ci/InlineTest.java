/*
 * InlineTest.java - short methods that the JIT puts into their callers
 *
 * Usage: java InlineTest check    must print the same as with the JDK
 *        java InlineTest time [calls]    milliseconds for some typical calls
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

public class InlineTest {
    interface Shape { int area(); String name(); }

    static class Square implements Shape {
        protected int side;
        Square(int side) { this.side = side; }
        public int area() { return side * side; }
        public String name() { return "square"; }
        int getSide() { return side; }
        void setSide(int s) { side = s; }
    }

    static final class Rect extends Square {
        private final int height;
        Rect(int w, int h) { super(w); height = h; }
        public int area() { return side * height; }
        public String name() { return "rect"; }
        int getSide() { return -super.getSide(); }
    }

    /** A picture as in image libraries: checks, then one byte */
    static class Picture {
        final byte[][] data;
        final int width, height;
        Picture(int channels, int w, int h) {
            width = w;
            height = h;
            data = new byte[channels][w * h];
        }
        final int getWidth() { return width; }
        final int getHeight() { return height; }
        void check(int c, int x, int y) {
            if(c < 0 || c >= data.length) throw new IllegalArgumentException("channel " + c);
            if(x < 0 || x >= getWidth()) throw new IllegalArgumentException("x " + x + " of " + getWidth());
            if(y < 0 || y >= getHeight()) throw new IllegalArgumentException("y " + y);
        }
        final void put(int c, int x, int y, int v) {
            check(c, x, y);
            data[c][y * width + x] = (byte)v;
        }
        final int get(int c, int x, int y) {
            try {
                return data[c][y * width + x] & 0xff;
            }
            catch(ArrayIndexOutOfBoundsException e) {
                return -1;
            }
        }
    }

    static class Counter {
        int n;
        long sum;
        static int all;
        int next() { return n++; }
        void add(long v) { sum += v; }
        long getSum() { return sum; }
        static void count() { all++; }
        // changes a field, then may fail
        void step(int[] a, int i) { n++; a[i] = n; }
        int twice() { return next() + next(); }
        synchronized int locked() { return n; }
    }

    static class Late {
        static int value = start();
        static int start() { System.out.println("Late starts"); return 7; }
        static int get() { return value; }
    }

    static class Node {
        Node next;
        Object item;
        Node(Object item, Node next) { this.item = item; this.next = next; }
        Object getItem() { return item; }
        Node getNext() { return next; }
    }

    static int max(int a, int b) { return a >= b ? a : b; }
    static int abs(int a) { return a < 0 ? -a : a; }
    static int clamp(int v, int lo, int hi) { if(v < lo) return lo; if(v > hi) v = hi; return v; }
    static long mix(long a, int b) { long r = a << 3; r ^= b; return r + a; }
    static double pick(double a, double b, boolean first) { return first ? a : b; }
    static int depth(int n) { return n <= 0 ? 0 : 1 + depth(n - 1); }
    static boolean isSmall(int c) { return c >= 'a' && c <= 'z'; }
    static char up(char c) { return isSmall(c) ? (char)(c - 32) : c; }
    static String text(boolean b) { return b ? "ja" : "nein"; }
    static int swap(int a, int b) { int t = a; a = b; b = t; return a * 10 + b; }

    static void show(String what, Object value) {
        System.out.println(what + ": " + value);
    }

    /** The exception and the methods it went through */
    static String trace(Throwable t) {
        StackTraceElement[] s = t.getStackTrace();
        StringBuffer b = new StringBuffer(t.getClass().getName());
        for(int i = 0; i < s.length && i < 5; i++) b.append(' ').append(s[i].getMethodName());
        return b.toString();
    }

    static int areas(Shape[] s, int rounds) {
        int sum = 0;
        for(int i = 0; i < rounds; i++) sum += s[i % s.length].area();
        return sum;
    }

    static int sides(Square[] s, int rounds) {
        int sum = 0;
        for(int i = 0; i < rounds; i++) {
            Square q = s[i % s.length];
            q.setSide(q.getSide() + (i & 1));
            sum += q.getSide();
        }
        return sum;
    }

    static void fill(Picture p, int c, int w, int h) {
        for(int y = 0; y < h; y++)
            for(int x = 0; x < w; x++) p.put(c, x, y, x * y + c);
    }

    static int sum(Picture p, int c, int w, int h) {
        int sum = 0;
        for(int y = 0; y < h; y++)
            for(int x = 0; x < w; x++) sum = sum * 31 + p.get(c, x, y);
        return sum;
    }

    static int length(Node n) {
        int len = 0;
        for(; n != null; n = n.getNext())
            if(n.getItem() != null) len++;
        return len;
    }

    static void check() {
        Shape[] one = { new Square(3) };
        Shape[] two = { new Square(3), new Rect(4, 5) };
        for(int i = 0; i < 3; i++) {
            show("areas", areas(one, 100) + " " + areas(two, 101));
            show("sides", "" + sides(new Square[] { new Square(1), new Rect(2, 3), new Square(9) }, 200));
        }
        try { areas(new Shape[] { new Square(1), null }, 60); }
        catch(NullPointerException e) { show("null", trace(e)); }

        Picture p = new Picture(3, 20, 10);
        for(int c = 0; c < 3; c++) {
            fill(p, c, 20, 10);
            show("picture " + c, "" + sum(p, c, 20, 10));
        }
        show("outside", sum(p, 0, 21, 11) + " " + sum(p, 3, 5, 5));
        try { fill(p, 0, 21, 1); }
        catch(IllegalArgumentException e) { show("x", trace(e) + " " + e.getMessage()); }
        try { fill(p, 3, 20, 1); }
        catch(IllegalArgumentException e) { show("channel", trace(e) + " " + e.getMessage()); }
        try { fill(null, 3, 20, 1); }
        catch(NullPointerException e) { show("null", trace(e)); }

        Counter c = new Counter();
        int[] a = new int[50];
        try { for(int i = 0; i < 60; i++) c.step(a, i); }
        catch(ArrayIndexOutOfBoundsException e) { show("step", c.n + " " + a[49] + " " + trace(e)); }
        try { for(int i = 0; i < 60; i++) c.step(i < 55 ? a : null, i % 50); }
        catch(NullPointerException e) { show("step", c.n + " " + a[4] + " " + trace(e)); }
        for(int i = 0; i < 100; i++) {
            c.add(0x100000001L * i);
            Counter.count();
            c.n += c.twice() + c.locked() & 7;
        }
        show("counter", c.n + " " + c.getSum() + " " + Counter.all);

        int m = 0;
        long l = 1;
        double d = 0;
        StringBuffer b = new StringBuffer();
        for(int i = -100; i < 100; i++) {
            m = m * 7 + max(i, -i) + abs(i) * clamp(i * 3, -50, 60) + swap(i, m);
            l = mix(l, i);
            d += pick(i, 0.5, (i & 1) == 0);
            if(i > 60) b.append(up((char)i)).append(text(isSmall(i)));
        }
        show("static", m + " " + l + " " + d + " " + b);
        show("depth", depth(10) + " " + depth(300));

        int late = 0;
        for(int i = 0; i < 100; i++) if(i > 70) late += Late.get();
        show("late", "" + late);

        Node n = null;
        for(int i = 0; i < 300; i++) n = new Node((i & 3) == 0 ? null : new Integer(i), n);
        show("nodes", length(n) + " " + n.getNext().getItem());
        System.out.println("DONE");
    }

    static long start;

    static void time(String what, int calls) {
        long t = System.currentTimeMillis() - start;
        System.out.println("time " + what + ": " + t + " ms, " + (t * 1000 / calls) + " us each");
        start = System.currentTimeMillis();
    }

    static void time(int calls) {
        Square s = new Square(3);
        Picture p = new Picture(1, 100, 1);
        int i, n = 0;
        Node list = new Node("a", null);
        for(i = 0; i < 100; i++) { s.setSide(i); n += s.getSide(); n += max(i, n); p.put(0, i, 0, i); n += list.getItem() == null ? 1 : 0; }
        start = System.currentTimeMillis();
        for(i = 0; i < calls; i++) n += i;
        time("empty loop", calls);
        for(i = 0; i < calls; i++) n += s.getSide();
        time("getter", calls);
        for(i = 0; i < calls; i++) s.setSide(i);
        time("setter", calls);
        for(i = 0; i < calls; i++) n = max(i, n);
        time("static max", calls);
        for(i = 0; i < calls; i++) p.put(0, i % 100, 0, i);
        time("pixel", calls);
        for(i = 0; i < calls; i++) list = new Node("b", null);
        time("new node", calls);
        System.out.println("(" + n + ")");
    }

    public static void main(String[] args) {
        if(args.length > 0 && args[0].equals("time")) time(args.length > 1 ? Integer.parseInt(args[1]) : 20000);
        else check();
    }
}

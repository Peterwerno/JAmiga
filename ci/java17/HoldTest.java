/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Threads that wait, compute or convert pictures hold objects that nobody
 * else knows, while others make garbage: the garbage collector has to find
 * them on the stacks and in the registers. Also what a class says that
 * could not be initialized. The output must be that of the JDK.
 */
import java.awt.Rectangle;
import java.awt.color.ColorSpace;
import java.awt.image.BufferedImage;
import java.awt.image.ColorConvertOp;
import java.io.File;
import java.lang.ref.WeakReference;
import java.nio.file.Files;
import java.util.*;

public class HoldTest {
    static volatile boolean stop;
    static final Map<String, Integer> faults = new TreeMap<>();
    static final ArrayList<Rectangle> pool = new ArrayList<>();
    static final ColorConvertOp grey = new ColorConvertOp(ColorSpace.getInstance(ColorSpace.CS_GRAY), null);

    interface Work { void run(int n) throws Exception; }

    static void fault(String what) {
        synchronized (faults) { faults.merge(what, 1, Integer::sum); }
    }

    static Rectangle fetch() {
        synchronized (pool) { return pool.isEmpty() ? new Rectangle() : pool.remove(pool.size() - 1); }
    }

    static void hold(String name, int n, Work work) throws Exception {
        int[] a = { n, ~n };
        Rectangle r = fetch();
        r.setBounds(n, n + 1, n + 2, n + 3);
        var weak = new WeakReference<>(a);
        work.run(n);
        if (weak.get() != a) fault(name + ": reference cleared");
        if (a[0] != n || a[1] != ~n) fault(name + ": array changed");
        if (r.x != n || r.height != n + 3) fault(name + ": rectangle changed");
        synchronized (pool) { pool.add(r); }
    }

    static int result;
    static void compute(int n) {
        for (int i = 0; i < 1000000; i++) n = n * 31 + i;
        result = n;
    }

    static void convert(int n) {
        var b = new BufferedImage(90, 90, BufferedImage.TYPE_INT_RGB);
        b.setRGB(3, 3, n);
        grey.filter(b, new BufferedImage(90, 90, BufferedImage.TYPE_3BYTE_BGR));
    }

    static class Broken {
        static final int value = Integer.parseInt("no number");
    }

    static class Below extends Broken {
        static int other = 1;
    }

    static void broken() {
        for (int i = 0; i < 4; i++) {
            try {
                System.out.println(i < 2 ? Broken.value : Below.other);
            } catch (Throwable t) {
                System.out.println(t + " / " + t.getCause());
            }
        }
    }

    public static void main(String[] args) throws Exception {
        broken();
        File a = new File("HoldTest.a"), b = new File("HoldTest.b");
        Files.writeString(a.toPath(), "one");
        Files.writeString(b.toPath(), "two");
        System.out.println("rename: " + a.renameTo(b) + " " + Files.readString(b.toPath()) + " " + a.exists() + " " + b.renameTo(b) + " " + b.delete());

        Work wait = n -> { var o = new Object(); synchronized (o) { o.wait(40); } };
        var works = new LinkedHashMap<String, Work>();
        works.put("sleep", n -> Thread.sleep(40));
        works.put("wait", wait);
        works.put("compute", HoldTest::compute);
        works.put("convert", HoldTest::convert);
        var threads = new ArrayList<Thread>();
        works.forEach((name, work) -> threads.add(new Thread(() -> {
            try {
                for (int n = 1; !stop; n++) hold(name, n, work);
            } catch (Throwable t) {
                fault(name + ": " + t);
            }
        })));
        threads.forEach(Thread::start);
        var keep = new Object[200];
        long end = System.currentTimeMillis() + 6000;
        for (int n = 0; System.currentTimeMillis() < end; n++) {
            for (int i = 0; i < 10000; i++) keep[i % 200] = (i & 1) == 0 ? new Rectangle(-1, -1, -1, -1) : new int[] { -5, -6 };
            if (n % 4 == 0) System.gc();
        }
        stop = true;
        for (Thread t : threads) t.join();
        System.out.println("held: " + faults);
    }
}

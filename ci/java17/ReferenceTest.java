/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Tests weak, soft and phantom references, cleaners and maps with weak keys.
 * The output must be that of the JDK.
 */
import java.lang.ref.*;
import java.nio.*;
import java.nio.channels.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.atomic.*;
import java.util.function.*;

public class ReferenceTest {
    static final Cleaner cleaner = Cleaner.create();
    static Object keep;

    /* Runs the garbage collector until it is so, up to 5 seconds */
    static boolean until(BooleanSupplier done) throws Exception {
        for (int i = 0; i < 100; i++) {
            if (done.getAsBoolean()) return true;
            System.gc();
            Thread.sleep(50);
        }
        return false;
    }

    /* (in methods of their own: nothing of it stays on the stack) */
    static List<Reference<Object>> weak(int count, ReferenceQueue<Object> queue) {
        var list = new ArrayList<Reference<Object>>();
        for (int i = 0; i < count; i++) list.add(new WeakReference<>(new int[] { i }, queue));
        return list;
    }

    static void clean(AtomicInteger count, int n) {
        for (int i = 0; i < n; i++) cleaner.register(new Object(), count::incrementAndGet);
    }

    static void fill(WeakHashMap<Object, String> map) {
        for (int i = 0; i < 100; i++) map.put(new Object(), "wert " + i);
    }

    static void map(Path file) throws Exception {
        try (var c = FileChannel.open(file, StandardOpenOption.READ, StandardOpenOption.WRITE)) {
            MappedByteBuffer b = c.map(FileChannel.MapMode.READ_WRITE, 0, 100);
            for (int i = 0; i < 100; i++) b.put(i, (byte) ('a' + i % 26));
        }
    }

    static class Old {
        static final AtomicInteger finalized = new AtomicInteger();
        final byte[] data = new byte[100];
        @Override @SuppressWarnings({"deprecation", "removal"}) protected void finalize() { finalized.addAndGet(data.length); }
    }

    /* Numbers that look like the object, in every kind of field */
    static class Numbers {
        int a, b; long c; Object none; int[] d = new int[1]; float e; int f;
        static int still;
    }
    static class More extends Numbers {
        Object x1, x2, x3; int i01, i02, i03, i04, i05, i06, i07, i08, i09, i10, i11, i12, i13, i14, i15, i16, i17, i18, i19, i20, i21, i22, i23, i24, last;
        Object behind;
    }
    static class NumberedReference extends WeakReference<Object> {
        int number;
        NumberedReference(Object o) { super(o); number = System.identityHashCode(o); }
    }

    static List<Reference<Object>> numbers(List<Object> all) {
        var list = new ArrayList<Reference<Object>>();
        for (int i = 0; i < 20; i++) {
            Object o = new StringBuilder("x" + i);
            int h = System.identityHashCode(o);
            var n = new More();
            n.a = n.b = n.d[0] = n.f = n.i10 = n.i24 = n.last = h;
            n.c = (long) h << 32 | h & 0xffffffffL;
            n.e = Float.intBitsToFloat(h);
            n.behind = new WeakReference<>("behind " + i);
            n.x3 = "x3 " + i;
            Numbers.still = h;
            all.add(n);
            list.add(new NumberedReference(o));
        }
        return list;
    }

    static void old() { for (int i = 0; i < 10; i++) new Old(); }

    public static void main(String[] args) throws Exception {
        var queue = new ReferenceQueue<Object>();
        var refs = weak(1000, queue);
        System.out.println("weak: " + until(() -> refs.stream().allMatch(r -> r.get() == null)));
        var seen = new HashSet<Reference<?>>();
        System.out.println("queue: " + until(() -> {
            for (Reference<?> r; (r = queue.poll()) != null; ) seen.add(r);
            return seen.size() == 1000;
        }) + " " + seen.containsAll(refs));

        keep = new String("bleibt".toCharArray());
        var strong = new WeakReference<>(keep);
        var soft = new SoftReference<>(new StringBuilder("weich"));
        System.gc();
        System.gc();
        System.gc();
        System.out.println("strong: " + strong.get() + " " + strong.refersTo(keep) + ", soft: " + soft.get());
        keep = null;
        System.out.println("then: " + until(() -> strong.refersTo(null)));

        var all = new ArrayList<Object>();
        var numbered = numbers(all);
        System.out.println("numbers: " + until(() -> numbered.stream().allMatch(r -> r.get() == null))
            + " " + all.stream().allMatch(o -> ((More) o).x3.toString().startsWith("x3 ") && ((More) o).behind instanceof WeakReference));

        var phantoms = new ReferenceQueue<Object>();
        var phantom = new PhantomReference<Object>(new Object(), phantoms);
        System.out.println("phantom: " + phantom.get() + " " + until(() -> phantoms.poll() == phantom));

        var count = new AtomicInteger();
        clean(count, 50);
        System.out.println("cleaner: " + until(() -> count.get() == 50));
        var now = cleaner.register(ReferenceTest.class, count::incrementAndGet);
        now.clean();
        now.clean();
        System.out.println("clean: " + count);

        var map = new WeakHashMap<Object, String>();
        fill(map);
        map.put("fest", "da");
        System.out.println("map: " + until(() -> map.size() == 1) + " " + map);

        old();
        System.out.println("finalize: " + until(() -> Old.finalized.get() == 1000));

        Path file = Path.of("ReferenceTest.tmp");
        Files.write(file, new byte[100]);
        map(file);
        System.out.println("mapped: " + until(() -> {
            try {
                return Files.readString(file).startsWith("abcdefghijklmnopqrstuvwxyzabc");
            } catch (java.io.IOException e) {
                return false;
            }
        }));
        Files.delete(file);

        // Each round needs more than the memory that is there at the end
        long sum = 0;
        for (int i = 0; i < 300; i++) {
            ByteBuffer b = ByteBuffer.allocateDirect(1 << 20);
            b.putInt(i, i);
            sum += b.getInt(i);
        }
        System.out.println("direct: " + sum);
        var local = new ThreadLocal<byte[]>();
        for (int i = 0; i < 200; i++) {
            var t = new Thread(() -> local.set(new byte[200000]));
            t.start();
            t.join();
        }
        System.out.println("threads: " + local.get());
    }
}

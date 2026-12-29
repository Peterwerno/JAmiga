/* NioTest.java: java.nio. Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later */
import java.io.*;
import java.net.*;
import java.nio.*;
import java.nio.channels.*;
import java.nio.charset.*;
import java.util.*;

/**
 * Tests java.nio: buffers, files (also mapped ones), pipes, selectors and
 * socket channels. Must print the same as with the JDK.
 *
 *   java NioTest [name of a test ...]    (none: all)
 *   java NioTest offline                 (all that need no TCP/IP stack)
 *   java NioTest single                  (all that need no second thread either)
 *   java NioTest check [name ...]        (compares with the output of the JDK in
 *                                         NioTest.txt and only says ok or not)
 *
 * It writes some small files into the current directory and deletes them.
 */
public class NioTest
{
  static final String[] SINGLE = { "bytes", "random", "views", "chars", "wrong", "file", "locks",
                                   "streams", "readers", "pipe", "selector" };
  static final String[] THREADS = { "map", "mapend", "pipethreads", "wakeup", "interrupt", "echo" };
  static final String[] NET = { "tcp", "connect", "server", "blocking", "udp", "netinterrupt" };

  static InetAddress local;

  public static void main(String[] args) throws Exception
  {
    Vector v = new Vector();
    if (args.length == 1 && args[0].equals("mapexit"))
      {
        mapexit();
        return;
      }
    boolean check = args.length > 0 && args[0].equals("check");
    if (check)
      {
        String[] rest = new String[args.length - 1];
        System.arraycopy(args, 1, rest, 0, rest.length);
        args = rest;
      }
    String what = args.length == 0 ? "all" : args[0];
    if (what.equals("all") || what.equals("offline") || what.equals("single"))
      {
        v.addAll(Arrays.asList(SINGLE));
        if (! what.equals("single"))
          v.addAll(Arrays.asList(THREADS));
        if (what.equals("all"))
          v.addAll(Arrays.asList(NET));
      }
    else
      v.addAll(Arrays.asList(args));
    if (check)
      {
        check(v);
        System.exit(0);
      }
    int failed = 0;
    for (int i = 0; i < v.size(); i++)
      {
        System.out.println("--- " + v.get(i));
        try
          {
            NioTest.class.getDeclaredMethod((String) v.get(i), new Class[0]).invoke(null, new Object[0]);
          }
        catch (java.lang.reflect.InvocationTargetException e)
          {
            System.out.println("FAILED: " + e.getTargetException());
            e.getTargetException().printStackTrace();
            failed++;
          }
      }
    System.out.println("--- end, " + failed + " failed");
    System.exit(0);
  }

  /* Runs the tests with System.out in memory */
  static void check(Vector tests) throws Exception
  {
    Hashtable expected = new Hashtable();
    BufferedReader in = new BufferedReader(new InputStreamReader(NioTest.class.getResourceAsStream("/NioTest.txt")));
    String line, name = null;
    StringBuffer part = new StringBuffer();
    while ((line = in.readLine()) != null)
      {
        if (line.startsWith("--- "))
          {
            if (name != null)
              expected.put(name, part.toString());
            name = line.substring(4);
            part.setLength(0);
          }
        else
          part.append(line).append('\n');
      }
    in.close();
    PrintStream screen = System.out;
    int wrong = 0, left = 0;
    for (int i = 0; i < tests.size(); i++)
      {
        name = (String) tests.get(i);
        if (Arrays.asList(NET).contains(name) && ! hasNet())
          {
            screen.println("left out: " + name + " (no TCP/IP stack)");
            left++;
            continue;
          }
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        Throwable error = null;
        System.setOut(new PrintStream(bytes, true));
        long start = System.currentTimeMillis();
        try
          {
            NioTest.class.getDeclaredMethod(name, new Class[0]).invoke(null, new Object[0]);
          }
        catch (java.lang.reflect.InvocationTargetException e)
          {
            error = e.getTargetException();
          }
        System.out.flush();
        System.setOut(screen);
        BufferedReader is = new BufferedReader(new StringReader(bytes.toString()));
        BufferedReader should = new BufferedReader(new StringReader((String) expected.get(name)));
        String a, b;
        do
          {
            a = is.readLine();
            b = should.readLine();
          }
        while (a != null && a.equals(b));
        if (a == null && b == null && error == null)
          System.out.println("ok     " + name + ", " + (System.currentTimeMillis() - start) + " ms");
        else
          {
            wrong++;
            System.out.println("ERROR  " + name);
            System.out.println("  is:        " + a);
            System.out.println("  should be: " + b);
            if (error != null)
              error.printStackTrace();
          }
      }
    System.out.println(wrong > 0 ? wrong + " WRONG" : left > 0 ? "ALL OK, but " + left + " left out" : "ALL OK");
  }

  static boolean hasNet()
  {
    try
      {
        new ServerSocket(0).close();
        return true;
      }
    catch (IOException e)
      {
        return false;
      }
  }

  // --- Help ---

  static String show(Buffer b)
  {
    return b.position() + "/" + b.limit() + "/" + b.capacity();
  }

  static String name(Throwable t)
  {
    return t.getClass().getName();
  }

  static String hex(ByteBuffer b)
  {
    StringBuffer s = new StringBuffer();
    b = b.duplicate();
    while (b.hasRemaining())
      {
        int x = b.get() & 255;
        s.append(Character.forDigit(x >> 4, 16)).append(Character.forDigit(x & 15, 16));
      }
    return s.toString();
  }

  static ByteBuffer text(String s) throws IOException
  {
    return ByteBuffer.wrap(s.getBytes("ISO-8859-1"));
  }

  static String text(ByteBuffer b) throws IOException
  {
    byte[] x = new byte[b.remaining()];
    b.get(x);
    return new String(x, "ISO-8859-1");
  }

  static int sign(int x)
  {
    return x < 0 ? -1 : x > 0 ? 1 : 0;
  }

  interface Try
  {
    void run() throws Exception;
  }

  static void wrong(String what, Try t)
  {
    try
      {
        t.run();
        System.out.println(what + ": nothing");
      }
    catch (Exception e)
      {
        System.out.println(what + ": " + name(e));
      }
  }

  static File write(String name, String text) throws IOException
  {
    File f = new File(name);
    FileOutputStream out = new FileOutputStream(f);
    out.write(text.getBytes("ISO-8859-1"));
    out.close();
    return f;
  }

  static String read(File f) throws IOException
  {
    byte[] b = new byte[(int) f.length()];
    DataInputStream in = new DataInputStream(new FileInputStream(f));
    in.readFully(b);
    in.close();
    return new String(b, "ISO-8859-1").replace('\0', '.');
  }

  // --- Buffers ---

  static void bytes() throws Exception
  {
    for (int kind = 0; kind < 3; kind++)
      {
        ByteBuffer b = kind == 0 ? ByteBuffer.allocate(40) : kind == 1 ? ByteBuffer.allocateDirect(40)
          : ByteBuffer.wrap(new byte[60], 5, 40);
        System.out.println(show(b) + " " + b.isDirect() + " " + b.hasArray() + " " + b.isReadOnly() + " " + b.order());
        b.put((byte) 1).putShort((short) 0x203).putInt(0x4050607).putLong(0x1112131415161718L);
        b.order(ByteOrder.LITTLE_ENDIAN);
        b.putChar('A').putInt(-2).putFloat(1.5f).putDouble(-0.1);
        System.out.println(show(b) + " " + hex((ByteBuffer) b.duplicate().flip()));
        b.flip();
        if (kind == 2)
          b.position(5);
        else
          System.out.println(b.get());
        ByteBuffer d = b.duplicate();
        System.out.println(d.order() + " " + b.order() + " " + d.getShort() + " " + b.getShort() + " " + b.order(ByteOrder.BIG_ENDIAN).getInt());
        ByteBuffer s = b.slice();
        System.out.println(show(s) + " " + s.order() + " " + Long.toHexString(s.getLong()));
        if (s.hasArray())
          System.out.println(s.arrayOffset() + " " + s.array().length);
        s.order(ByteOrder.LITTLE_ENDIAN);
        System.out.println((int) s.getChar() + " " + s.getInt() + " " + s.getFloat() + " " + s.getDouble() + " " + show(s));
        s.put(0, (byte) 77).putInt(1, 0x01020304);
        System.out.println(b.get(b.position()) + " " + b.getInt(b.position() + 1));
        b.compact();
        System.out.println(show(b) + " " + hex((ByteBuffer) b.duplicate().flip()));
        b.mark();
        b.put(b.asReadOnlyBuffer().rewind() == null ? null : new byte[] { 9, 8, 7 });
        b.reset();
        System.out.println(show(b) + " " + b.get());
        ByteBuffer r = b.asReadOnlyBuffer();
        System.out.println(r.isReadOnly() + " " + r.hasArray() + " " + r.equals(b) + " " + r.compareTo(b) + " " + (r.hashCode() == b.hashCode()) + " " + show(r));
      }
    ByteBuffer x = ByteBuffer.wrap(new byte[] { 1, 2, 3, -4 }), y = ByteBuffer.wrap(new byte[] { 0, 1, 2, 3, -4 }, 1, 4);
    System.out.println(x.equals(y) + " " + x.hashCode() + " " + y.hashCode() + " " + x.compareTo(y));
    y.put(4, (byte) 4);
    System.out.println(x.equals(y) + " " + sign(x.compareTo(y)) + " " + sign(y.compareTo(x)) + " " + x.equals("x"));
    y.limit(3);
    System.out.println(x.compareTo(y) + " " + y.compareTo(x));
    x.clear();
    x.put(ByteBuffer.wrap(new byte[] { 5, 6 }));
    System.out.println(hex((ByteBuffer) x.rewind()) + " " + show(x));
    // moves within one array
    byte[] same = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
    ByteBuffer to = ByteBuffer.wrap(same, 2, 6), from = ByteBuffer.wrap(same, 0, 6);
    to.put(from);
    System.out.println(hex(ByteBuffer.wrap(same)));
  }

  /* The same random calls give the same results with every Java */
  static void random() throws Exception
  {
    Random r = new Random(14);
    long sum = 0;
    for (int round = 0; round < 60; round++)
      {
        int n = 16 + r.nextInt(80);
        ByteBuffer b = r.nextBoolean() ? ByteBuffer.allocate(n) : ByteBuffer.allocateDirect(n);
        ByteBuffer first = b;
        for (int i = 0; i < 60; i++)
          {
            int value = r.nextInt();
            int at = r.nextInt(n + 4) - 2;
            try
              {
                switch (r.nextInt(26))
                  {
                  case 0: b.put((byte) value); break;
                  case 1: b.putShort((short) value); break;
                  case 2: b.putInt(value); break;
                  case 3: b.putLong(value * 0x123456789L); break;
                  case 4: b.putDouble(value / 7.0); break;
                  case 5: b.putFloat(value / 7.0f); break;
                  case 6: b.putChar(at, (char) value); break;
                  case 7: b.putLong(at, value * 0x987654321L); break;
                  case 8: sum = sum * 31 + b.get(); break;
                  case 9: sum = sum * 31 + b.getShort(); break;
                  case 10: sum = sum * 31 + b.getInt(at); break;
                  case 11: sum = sum * 31 + b.getLong(); break;
                  case 12: sum = sum * 31 + b.getLong(at); break;
                  case 13: b.flip(); break;
                  case 14: b.clear(); break;
                  case 15: b.compact(); break;
                  case 16: b.position(at); break;
                  case 17: b.limit(at); break;
                  case 18: b.order(value < 0 ? ByteOrder.LITTLE_ENDIAN : ByteOrder.BIG_ENDIAN); break;
                  case 19: if (b.remaining() > 8) b = b.slice(); break;
                  case 20: b = b.duplicate(); break;
                  case 21: b.asIntBuffer().put(value).put(~value); break;
                  case 22: b.asShortBuffer().put(new short[] { 1, 2, (short) value }); break;
                  case 23: sum = sum * 31 + b.asLongBuffer().slice().get(); break;
                  case 24: b.asCharBuffer().put("Hallo"); break;
                  case 25: b.mark(); b.get(); b.get(); b.reset(); break;
                  }
              }
            catch (RuntimeException e)
              {
                sum = sum * 31 + name(e).hashCode();
              }
            sum = sum * 31 + b.position() * 65536 + b.limit() * 256 + b.capacity();
          }
        first.clear();
        sum = sum * 31 + first.hashCode() + b.hashCode();
        if (round % 10 == 9)
          System.out.println(round + ": " + Long.toHexString(sum));
      }
  }

  static void views() throws Exception
  {
    ByteOrder[] orders = { ByteOrder.BIG_ENDIAN, ByteOrder.LITTLE_ENDIAN };
    for (int i = 0; i < 2; i++)
      {
        ByteBuffer b = i == 0 ? ByteBuffer.allocate(43) : ByteBuffer.allocateDirect(43);
        b.order(orders[i]).position(3);
        IntBuffer in = b.asIntBuffer();
        in.put(1).put(new int[] { 2, 3, 4 }).put(5, -6);
        System.out.println(show(in) + " " + in.order() + " " + in.isDirect() + " " + in.hasArray() + " " + hex(b));
        in.position(1);
        IntBuffer t = in.slice();
        System.out.println(show(t) + " " + t.get() + " " + t.get(1) + " " + t.order());
        t.compact();
        System.out.println(show(t) + " " + hex(b));
        ShortBuffer sh = b.asShortBuffer();
        sh.put(ShortBuffer.wrap(new short[] { 1, -1, 300 }, 1, 2));
        LongBuffer lo = b.asLongBuffer();
        lo.put(1, 0x0102030405060708L);
        FloatBuffer fl = b.asFloatBuffer();
        fl.put(6, 0.25f);
        DoubleBuffer dbl = b.asDoubleBuffer();
        dbl.put(4, Math.PI);
        CharBuffer ch = b.asCharBuffer();
        System.out.println(show(sh) + " " + show(lo) + " " + show(fl) + " " + show(dbl) + " " + show(ch));
        System.out.println(hex(b) + " " + sh.get(1) + " " + lo.get(0) + " " + fl.get(6) + " " + dbl.get(4));
        System.out.println(b.asReadOnlyBuffer().order(orders[i]).asIntBuffer().isReadOnly() + " " + b.asReadOnlyBuffer().asIntBuffer().order());
      }
    int[] a = { 10, 20, 30, 40, 50 };
    IntBuffer w = IntBuffer.wrap(a, 1, 3);
    System.out.println(show(w) + " " + w.get() + " " + w.arrayOffset() + " " + w.slice().arrayOffset() + " " + w.slice().get(0));
    w.slice().put(0, 99);
    System.out.println(a[2] + " " + w.asReadOnlyBuffer().get(2) + " " + w.hashCode() + " " + w.equals(IntBuffer.wrap(new int[] { 99, 40 })));
    DoubleBuffer q = DoubleBuffer.wrap(new double[] { 1, Double.NaN, 0.0 });
    System.out.println(q.compareTo(DoubleBuffer.wrap(new double[] { 1, 2 })) + " " + q.equals(q.duplicate()) + " " + q.hashCode());
    FloatBuffer f = FloatBuffer.allocate(4);
    f.put(1).put(2).flip();
    System.out.println(show(f) + " " + f.get(1) + " " + f.hashCode() + " " + f.compact().position());
    LongBuffer l = LongBuffer.wrap(new long[] { Long.MIN_VALUE, 5 });
    System.out.println(l.hashCode() + " " + l.compareTo(LongBuffer.wrap(new long[] { 0 })));
  }

  static void chars() throws Exception
  {
    CharBuffer c = CharBuffer.wrap("Hallo Amiga");
    System.out.println(show(c) + " " + c.isReadOnly() + " " + c.hasArray() + " " + c + " " + c.length() + " " + c.charAt(1));
    c.position(6);
    System.out.println(c + " " + c.length() + " " + c.charAt(1) + " " + c.subSequence(1, 3) + " " + c.slice() + " " + c.hashCode());
    c = CharBuffer.wrap("Hallo Amiga", 2, 5);
    System.out.println(show(c) + " " + c + " " + c.get());
    c = CharBuffer.wrap(new char[] { 'a', 'b', 'c', 'd', 'e' }, 1, 3);
    CharSequence s = c.subSequence(1, 3);
    System.out.println(s + " " + s.length() + " " + show(c) + " " + show((CharBuffer) s));
    c.put("XY").put('Z');
    System.out.println(new String(c.array()) + " " + c.hasRemaining());
    c = CharBuffer.allocate(10);
    c.put("abcdef", 2, 5).flip();
    System.out.println(c + "|" + c.equals(CharBuffer.wrap("cde")) + " " + sign(c.compareTo(CharBuffer.wrap("cdx"))));
    ByteBuffer b = ByteBuffer.allocate(8).order(ByteOrder.LITTLE_ENDIAN);
    b.asCharBuffer().put("Ab\u20ac");
    System.out.println(hex(b) + " " + b.asCharBuffer().subSequence(0, 2) + " " + b.asCharBuffer().toString().substring(0, 2));
    Charset latin = Charset.forName("ISO-8859-1"), utf = Charset.forName("UTF-8");
    System.out.println(hex(latin.encode("\u00e4\u20ac!")) + " " + hex(utf.encode("\u00e4\u20ac!")));
    System.out.println(utf.decode(utf.encode("Gr\u00f6\u00dfe")).equals(CharBuffer.wrap("Gr\u00f6\u00dfe")));
  }

  static void wrong() throws Exception
  {
    final ByteBuffer b = ByteBuffer.allocate(6), r = b.asReadOnlyBuffer(), d = ByteBuffer.allocateDirect(4);
    final IntBuffer v = b.asIntBuffer();
    wrong("getLong", new Try() { public void run() { b.getLong(); } });
    wrong("putLong", new Try() { public void run() { b.putLong(1); } });
    wrong("getInt(3)", new Try() { public void run() { b.getInt(3); } });
    wrong("get(-1)", new Try() { public void run() { b.get(-1); } });
    wrong("get(6)", new Try() { public void run() { b.get(6); } });
    wrong("get array", new Try() { public void run() { b.get(new byte[7]); } });
    wrong("get array 2", new Try() { public void run() { b.get(new byte[7], 5, 3); } });
    wrong("put array", new Try() { public void run() { b.put(new byte[7]); } });
    wrong("put itself", new Try() { public void run() { b.put(b); } });
    wrong("put large", new Try() { public void run() { b.put(ByteBuffer.allocate(7)); } });
    System.out.println(show(b));
    wrong("position", new Try() { public void run() { b.position(7); } });
    wrong("limit", new Try() { public void run() { b.limit(-1); } });
    wrong("reset", new Try() { public void run() { b.reset(); } });
    wrong("mark", new Try() { public void run() { b.position(4); b.mark(); b.position(2); b.reset(); } });
    b.clear();
    wrong("read only", new Try() { public void run() { r.put((byte) 1); } });
    wrong("read only 2", new Try() { public void run() { r.putInt(0, 1); } });
    wrong("read only 3", new Try() { public void run() { r.array(); } });
    wrong("read only 4", new Try() { public void run() { r.compact(); } });
    wrong("read only 5", new Try() { public void run() { r.asCharBuffer().put('x'); } });
    wrong("view array", new Try() { public void run() { v.array(); } });
    wrong("view get", new Try() { public void run() { v.get(); v.get(); } });
    wrong("view put", new Try() { public void run() { v.put(1, 1); } });
    wrong("char wrap", new Try() { public void run() { CharBuffer.wrap("abc", 2, 4); } });
    wrong("char put", new Try() { public void run() { CharBuffer.wrap("abc").put('x'); } });
    wrong("char put 2", new Try() { public void run() { CharBuffer.allocate(2).put("abc"); } });
    wrong("subSequence", new Try() { public void run() { CharBuffer.wrap("abc").subSequence(2, 4); } });
    wrong("allocate", new Try() { public void run() { ByteBuffer.allocate(-1); } });
    wrong("wrap", new Try() { public void run() { ByteBuffer.wrap(new byte[3], 2, 2); } });
  }

  // --- Files ---

  static void file() throws Exception
  {
    File f = new File("niotest.tmp");
    f.delete();
    RandomAccessFile raf = new RandomAccessFile(f, "rw");
    final FileChannel c = raf.getChannel();
    System.out.println((c == raf.getChannel()) + " " + c.isOpen() + " " + c.size() + " " + c.position());
    System.out.println(c.write(text("0123456789")) + " " + c.position() + " " + raf.getFilePointer());
    raf.seek(3);
    ByteBuffer b = ByteBuffer.allocate(4);
    System.out.println(c.position() + " " + c.read(b) + " " + text((ByteBuffer) b.flip()) + " " + raf.getFilePointer());
    b.clear();
    System.out.println(c.read(b, 8) + " " + c.position() + " " + c.read(b, 10) + " " + c.read(b, 100));
    System.out.println(c.write(text("ab"), 1) + " " + c.position() + " " + c.size());
    System.out.println(c.write(text("Z"), 12) + " " + c.size());
    ByteBuffer d = ByteBuffer.allocateDirect(5);
    c.position(0);
    ByteBuffer[] some = { ByteBuffer.allocate(2), d, ByteBuffer.allocate(20) };
    System.out.println(c.read(some) + " " + show(some[0]) + " " + show(some[1]) + " " + show(some[2]) + " " + c.read(some));
    d.flip();
    System.out.println(text(d));
    d.rewind();
    c.position(20);
    System.out.println(c.size() + " " + c.read(ByteBuffer.allocate(1)) + " " + c.write(new ByteBuffer[] { text("x"), d, text("yz") }) + " " + c.size());
    System.out.println(c.write(new ByteBuffer[] { text("no"), text("only"), text("no") }, 1, 1) + " " + c.size());
    c.truncate(25);
    System.out.println(c.size() + " " + c.position());
    c.truncate(100);
    System.out.println(c.size() + " " + c.position());
    raf.writeInt(0x41424344);
    c.force(true);
    System.out.println(c.position());
    raf.close();
    System.out.println(c.isOpen() + " " + read(f));
    wrong("closed", new Try() { public void run() throws Exception { c.size(); } });
    wrong("closed 2", new Try() { public void run() throws Exception { c.read(ByteBuffer.allocate(1)); } });
    c.close();

    FileInputStream in = new FileInputStream(f);
    final FileChannel rc = in.getChannel();
    in.read();
    in.skip(2);
    System.out.println(rc.position() + " " + rc.size());
    wrong("not for writing", new Try() { public void run() throws Exception { rc.write(text("x")); } });
    wrong("not for writing 2", new Try() { public void run() throws Exception { rc.truncate(1); } });
    wrong("position", new Try() { public void run() throws Exception { rc.position(-1); } });
    rc.position(5);
    System.out.println((char) in.read() + " " + in.available());

    File g = new File("niotest2.tmp");
    FileOutputStream out = new FileOutputStream(g);
    final FileChannel wc = out.getChannel();
    wrong("not for reading", new Try() { public void run() throws Exception { wc.read(ByteBuffer.allocate(1)); } });
    out.write('<');
    System.out.println(rc.transferTo(0, 10, wc) + " " + rc.position() + " " + wc.position());
    System.out.println(wc.transferFrom(rc, 11, 4) + " " + rc.position() + " " + wc.position() + " " + wc.size());
    System.out.println(wc.transferFrom(rc, 100, 4) + " " + rc.transferTo(1000, 4, wc) + " " + rc.transferTo(27, 100, wc));
    wc.close();
    wrong("stream", new Try() { public void run() throws Exception { new FileInputStream("niotest4.tmp"); } });
    try
      {
        out.write(1);
        System.out.println("written");
      }
    catch (IOException e)
      {
        System.out.println("closed with the channel");
      }
    in.close();
    System.out.println(rc.isOpen() + " " + read(g));
    out = new FileOutputStream("niotest2.tmp", true);
    System.out.println(out.getChannel().write(text("END")) + " " + out.getChannel().size());
    out.close();
    System.out.println(read(g));
    System.out.println(f.delete() + " " + g.delete());
  }

  static void map() throws Exception
  {
    File f = write("niotest.tmp", "The quick brown fox jumps over the lazy dog");
    RandomAccessFile raf = new RandomAccessFile(f, "rw");
    final FileChannel c = raf.getChannel();
    MappedByteBuffer m = c.map(FileChannel.MapMode.READ_WRITE, 4, 15);
    System.out.println(show(m) + " " + m.isDirect() + " " + m.isReadOnly() + " " + m.order() + " " + c.position());
    byte[] w = new byte[5];
    m.get(w);
    System.out.println(new String(w) + " " + show(m) + " " + (m.load() == m));
    m.put((byte) '-').put(0, (byte) 'Q');
    m.slice().put(text("BROWN"));
    m.force();
    byte[] all = new byte[(int) c.size()];
    raf.readFully(all);
    raf.seek(0);
    System.out.println(new String(all, "ISO-8859-1"));
    // changes can be seen by the channel, and those of the channel by the buffer
    m.putInt(11, 0x2a2a2a2a);
    ByteBuffer b = ByteBuffer.allocate(8);
    c.read(b, 14);
    System.out.println(text((ByteBuffer) b.flip()));
    // private: only here
    MappedByteBuffer p = c.map(FileChannel.MapMode.PRIVATE, 0, 3);
    p.put(text("xyz")).flip();
    System.out.println(text(p) + " " + p.isReadOnly());
    p.force();
    // read only
    final MappedByteBuffer r = c.map(FileChannel.MapMode.READ_ONLY, 35, 8);
    System.out.println(r.isReadOnly() + " " + text(r) + " " + show(r));
    wrong("read only", new Try() { public void run() { r.put(0, (byte) 1); } });
    // larger than the file
    MappedByteBuffer l = c.map(FileChannel.MapMode.READ_WRITE, 40, 10);
    System.out.println(c.size() + " " + hex(l));
    l.position(8);
    l.put((byte) '!');
    // still works after the channel is closed
    raf.close();
    m.put(1, (byte) 'U');
    m.force();
    l.put(9, (byte) '?');
    l.force();
    System.out.println(read(f));
    System.out.println((char) m.get(1) + " " + (char) l.get(0));
    wrong("closed", new Try() { public void run() throws Exception { c.map(FileChannel.MapMode.READ_ONLY, 0, 1); } });

    final FileInputStream in = new FileInputStream(f);
    MappedByteBuffer whole = in.getChannel().map(FileChannel.MapMode.READ_ONLY, 0, f.length());
    System.out.println(show(whole) + " " + Charset.forName("ISO-8859-1").decode(whole).toString().substring(0, 20));
    wrong("not for writing", new Try() { public void run() throws Exception { in.getChannel().map(FileChannel.MapMode.READ_WRITE, 0, 1); } });
    wrong("position", new Try() { public void run() throws Exception { in.getChannel().map(FileChannel.MapMode.READ_ONLY, -1, 1); } });
    wrong("size", new Try() { public void run() throws Exception { in.getChannel().map(FileChannel.MapMode.READ_ONLY, 0, -1); } });
    System.out.println(show(in.getChannel().map(FileChannel.MapMode.READ_ONLY, 3, 0)));
    in.close();
    whole.rewind();
    IntBuffer ints = whole.order(ByteOrder.BIG_ENDIAN).asIntBuffer();
    System.out.println(show(ints) + " " + Integer.toHexString(ints.get(1)));
    System.out.println(FileChannel.MapMode.READ_ONLY + " " + FileChannel.MapMode.READ_WRITE + " " + FileChannel.MapMode.PRIVATE);
  }

  /* What is written into a mapped file is there when the program has ended.
     Runs with "mapexit" as a program of its own, "mapend" looks at a file
     that such a program has left, if there is one */
  static void mapexit() throws Exception
  {
    File f = write("niotest3.tmp", "................");
    RandomAccessFile raf = new RandomAccessFile(f, "rw");
    MappedByteBuffer m = raf.getChannel().map(FileChannel.MapMode.READ_WRITE, 0, 16);
    raf.close();
    m.position(6);
    m.put(text("mapped"));
  }

  static void mapend() throws Exception
  {
    File f = new File("niotest3.tmp");
    if (f.exists())
      {
        String s = read(f);
        if (! s.equals("......mapped...."))
          System.out.println("wrong: " + s);
        f.delete();
      }
    new File("niotest.tmp").delete();
    System.out.println("ok");
  }

  static void locks() throws Exception
  {
    File f = write("niotest.tmp", "0123456789");
    RandomAccessFile raf = new RandomAccessFile(f, "rw");
    final FileChannel c = raf.getChannel();
    final FileLock l = c.lock();
    System.out.println(l.isValid() + " " + l.isShared() + " " + l.position() + " " + (l.size() == Long.MAX_VALUE) + " " + (l.channel() == c));
    wrong("again", new Try() { public void run() throws Exception { c.lock(2, 3, false); } });
    wrong("try again", new Try() { public void run() throws Exception { c.tryLock(); } });
    l.release();
    System.out.println(l.isValid());
    FileLock a = c.tryLock(0, 5, false), b = c.lock(5, 5, true);
    System.out.println(a.isValid() + " " + a.isShared() + " " + b.isShared() + " " + b.overlaps(4, 1) + " " + b.overlaps(4, 2) + " " + b.overlaps(10, 1));
    a.release();
    a.release();
    raf.close();
    System.out.println(b.isValid());
    wrong("release", new Try() { public void run() throws Exception { l.release(); } });
    FileInputStream in = new FileInputStream(f);
    final FileChannel rc = in.getChannel();
    wrong("exclusive", new Try() { public void run() throws Exception { rc.lock(); } });
    System.out.println(rc.lock(0, 3, true).isShared());
    in.close();
    f.delete();
  }

  // --- Channels and streams ---

  static void streams() throws Exception
  {
    ByteArrayOutputStream bytes = new ByteArrayOutputStream();
    WritableByteChannel w = Channels.newChannel(bytes);
    System.out.println(w.write(text("some text")) + " " + w.isOpen() + " " + bytes);
    ByteBuffer d = ByteBuffer.allocateDirect(3000);
    for (int i = 0; i < 3000; i++)
      d.put((byte) i);
    d.flip();
    System.out.println(w.write(d) + " " + bytes.size() + " " + show(d));
    w.close();
    System.out.println(w.isOpen());
    ReadableByteChannel r = Channels.newChannel(new ByteArrayInputStream(bytes.toByteArray()));
    ByteBuffer b = ByteBuffer.allocate(9);
    System.out.println(r.read(b) + " " + text((ByteBuffer) b.flip()));
    int n, sum = 0, all = 0;
    d.clear();
    while ((n = r.read(d)) >= 0)
      {
        all += n;
        d.flip();
        while (d.hasRemaining())
          sum += d.get();
        d.clear();
      }
    System.out.println(all + " " + sum);
    r.close();
    final ReadableByteChannel closed = r;
    try
      {
        closed.read(ByteBuffer.allocate(1));
      }
    catch (ClosedChannelException e)
      {
        System.out.println("closed");
      }

    File f = new File("niotest.tmp");
    FileChannel c = new FileOutputStream(f).getChannel();
    OutputStream out = Channels.newOutputStream(c);
    out.write(text("line 1\nline 2\n").array());
    out.write('x');
    out.close();
    System.out.println(c.isOpen() + " " + f.length());
    c = new FileInputStream(f).getChannel();
    InputStream in = Channels.newInputStream(c);
    System.out.println((char) in.read() + " " + in.read(new byte[5]) + " " + in.available());
    BufferedReader br = new BufferedReader(new InputStreamReader(in));
    System.out.println("[" + br.readLine() + "] " + br.readLine() + " " + br.readLine() + " " + br.readLine());
    br.close();
    System.out.println(c.isOpen());
    f.delete();
  }

  static void readers() throws Exception
  {
    File f = new File("niotest.tmp");
    Writer w = Channels.newWriter(new FileOutputStream(f).getChannel(), "UTF-8");
    w.write("Gr\u00f6\u00dfe 5 \u20ac\n");
    for (int i = 0; i < 700; i++)
      w.write("Zeile " + i + "\n");
    w.close();
    System.out.println(f.length());
    Reader r = Channels.newReader(new FileInputStream(f).getChannel(), "UTF-8");
    BufferedReader b = new BufferedReader(r);
    System.out.println(b.readLine().equals("Gr\u00f6\u00dfe 5 \u20ac"));
    String s, last = null;
    int n = 0;
    while ((s = b.readLine()) != null)
      {
        n++;
        last = s;
      }
    b.close();
    System.out.println(n + " " + last);
    Charset utf = Charset.forName("UTF-8");
    Reader x = new InputStreamReader(new FileInputStream(f), utf);
    char[] c = new char[10];
    System.out.println(x.read(c) + " " + new String(c).equals("Gr\u00f6\u00dfe 5 \u20ac\n"));
    x.close();
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    Writer o = new OutputStreamWriter(out, Charset.forName("ISO-8859-1").newEncoder());
    o.write("\u00fc\u00f6!");
    o.close();
    System.out.println(hex(ByteBuffer.wrap(out.toByteArray())));
    x = new InputStreamReader(new ByteArrayInputStream(out.toByteArray()), Charset.forName("ISO-8859-1").newDecoder());
    System.out.println(x.read() + " " + x.read() + " " + x.read() + " " + x.read());
    f.delete();
  }

  // --- Pipes and selectors ---

  static void pipe() throws Exception
  {
    final Pipe p = Pipe.open();
    Pipe.SinkChannel sink = p.sink();
    Pipe.SourceChannel source = p.source();
    System.out.println(sink.isOpen() + " " + sink.isBlocking() + " " + source.isBlocking() + " " + sink.validOps() + " " + source.validOps());
    System.out.println(sink.write(text("through the pipe")));
    ByteBuffer b = ByteBuffer.allocateDirect(100);
    System.out.println(source.read(b) + " " + text((ByteBuffer) b.flip()));
    source.configureBlocking(false);
    b.clear();
    System.out.println(source.isBlocking() + " " + source.read(b));
    System.out.println(sink.write(new ByteBuffer[] { text("ab"), text(""), text("cde") }));
    ByteBuffer[] two = { ByteBuffer.allocate(3), ByteBuffer.allocate(3) };
    System.out.println(source.read(two) + " " + show(two[0]) + " " + show(two[1]) + " " + source.read(two));
    // a full pipe
    sink.configureBlocking(false);
    int n, full = 0;
    while ((n = sink.write(ByteBuffer.allocate(1000))) > 0)
      full += n;
    System.out.println((full >= 4096) + " " + n);
    b = ByteBuffer.allocate(5000);
    int back = 0;
    while ((n = source.read(b)) > 0)
      {
        back += n;
        b.clear();
      }
    System.out.println((back == full) + " " + n);
    sink.write(text("last"));
    sink.close();
    System.out.println(source.read(b) + " " + source.read(b) + " " + sink.isOpen());
    source.close();
    wrong("closed", new Try() { public void run() throws Exception { p.source().read(ByteBuffer.allocate(1)); } });
    wrong("closed 2", new Try() { public void run() throws Exception { p.sink().write(ByteBuffer.allocate(1)); } });
    final Pipe q = Pipe.open();
    q.source().close();
    wrong("broken", new Try() { public void run() throws Exception { q.sink().write(ByteBuffer.allocate(1)); } });
  }

  static void selector() throws Exception
  {
    final Selector s = Selector.open();
    System.out.println(s.isOpen() + " " + s.keys().size() + " " + s.selectedKeys().size() + " " + s.selectNow());
    Pipe a = Pipe.open(), b = Pipe.open();
    final Pipe.SourceChannel source = a.source();
    wrong("blocking", new Try() { public void run() throws Exception { source.register(s, SelectionKey.OP_READ); } });
    source.configureBlocking(false);
    b.source().configureBlocking(false);
    b.sink().configureBlocking(false);
    wrong("wrong ops", new Try() { public void run() throws Exception { source.register(s, SelectionKey.OP_WRITE); } });
    SelectionKey ka = source.register(s, SelectionKey.OP_READ, "a"), kb = b.source().register(s, SelectionKey.OP_READ);
    System.out.println(ka.attachment() + " " + kb.attachment() + " " + ka.interestOps() + " " + ka.isValid() + " " + (ka.channel() == source) + " " + (ka.selector() == s) + " " + source.isRegistered() + " " + (source.keyFor(s) == ka));
    kb.attach("b");
    wrong("blocking again", new Try() { public void run() throws Exception { source.configureBlocking(true); } });
    System.out.println(s.keys().size() + " " + s.selectNow() + " " + s.select(20));
    a.sink().write(text("1"));
    System.out.println(s.select() + " " + s.selectedKeys().size() + " " + ((SelectionKey) s.selectedKeys().iterator().next()).attachment() + " " + ka.isReadable() + " " + ka.readyOps());
    // the same is no news
    System.out.println(s.selectNow() + " " + s.selectedKeys().size());
    b.sink().write(text("22"));
    System.out.println(s.select(1000) + " " + s.selectedKeys().size() + " " + kb.isReadable() + " " + kb.isWritable());
    source.read(ByteBuffer.allocate(4));
    s.selectedKeys().clear();
    System.out.println(s.select() + " " + s.selectedKeys().contains(kb) + " " + s.selectedKeys().contains(ka));
    s.selectedKeys().remove(kb);
    kb.interestOps(0);
    System.out.println(s.selectNow());
    SelectionKey ks = b.sink().register(s, SelectionKey.OP_WRITE);
    System.out.println(s.select() + " " + ks.isWritable() + " " + s.keys().size());
    s.selectedKeys().clear();
    while (b.sink().write(ByteBuffer.allocate(999)) > 0) ;
    System.out.println(s.selectNow());
    b.source().read(ByteBuffer.allocate(100000));
    System.out.println(s.selectNow());
    wrong("add", new Try() { public void run() throws Exception { s.selectedKeys().add("x"); } });
    wrong("remove", new Try() { public void run() throws Exception { s.keys().clear(); } });
    // cancel
    s.selectedKeys().clear();
    ks.cancel();
    System.out.println(ks.isValid() + " " + s.keys().size() + " " + s.selectNow() + " " + s.keys().size() + " " + b.sink().isRegistered());
    final SelectionKey gone = ks;
    wrong("cancelled", new Try() { public void run() throws Exception { gone.interestOps(); } });
    ks = b.sink().register(s, 0);
    System.out.println(ks.isValid() + " " + s.keys().size());
    // a closed channel, and the end of the other side
    b.sink().close();
    System.out.println(ks.isValid() + " " + s.selectNow() + " " + s.keys().size());
    a.sink().close();
    System.out.println(s.select() + " " + source.read(ByteBuffer.allocate(1)));
    // wakeup() before select()
    s.selectedKeys().clear();
    ka.interestOps(0);
    s.wakeup();
    System.out.println(s.select() + " " + s.select(10));
    s.close();
    s.close();
    System.out.println(s.isOpen() + " " + ka.isValid() + " " + source.isRegistered() + " " + source.isOpen());
    wrong("closed", new Try() { public void run() throws Exception { s.select(); } });
    source.configureBlocking(true);
    System.out.println(source.read(ByteBuffer.allocate(1)));
  }

  static void pipethreads() throws Exception
  {
    final Pipe p = Pipe.open();
    Thread t = new Thread()
      {
        public void run()
        {
          try
            {
              ByteBuffer b = ByteBuffer.allocate(777);
              for (int i = 0; i < 100; i++)
                {
                  b.clear();
                  for (int j = 0; j < 777; j++)
                    b.put((byte) (i + j));
                  b.flip();
                  if (p.sink().write(b) != 777)
                    System.out.println("short");
                }
              p.sink().close();
            }
          catch (IOException e)
            {
              System.out.println("writer: " + e);
            }
        }
      };
    t.start();
    ByteBuffer b = ByteBuffer.allocateDirect(1000);
    int all = 0, wrong = 0, n;
    while ((n = p.source().read(b)) >= 0)
      {
        b.flip();
        while (b.hasRemaining())
          {
            if (b.get() != (byte) (all / 777 + all % 777))
              wrong++;
            all++;
          }
        b.clear();
      }
    t.join();
    System.out.println(all + " " + wrong);
  }

  static void wakeup() throws Exception
  {
    final Selector s = Selector.open();
    final Pipe p = Pipe.open();
    p.source().configureBlocking(false);
    p.source().register(s, SelectionKey.OP_READ);
    Thread t = new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(200);
              s.wakeup();
              Thread.sleep(200);
              p.sink().write(text("x"));
              Thread.sleep(400);
              s.close();
            }
          catch (Exception e)
            {
              System.out.println("thread: " + e);
            }
        }
      };
    t.start();
    long start = System.currentTimeMillis();
    System.out.println("woken: " + s.select() + " " + (System.currentTimeMillis() - start < 5000));
    System.out.println("data: " + s.select(10000) + " " + s.selectedKeys().size());
    p.source().read(ByteBuffer.allocate(10));
    s.selectedKeys().clear();
    try
      {
        System.out.println("closed: " + s.select());
      }
    catch (ClosedSelectorException e)
      {
        System.out.println("closed: 0");
      }
    t.join();
    System.out.println(s.isOpen());
    Selector e = Selector.open();
    start = System.currentTimeMillis();
    int n = e.select(300);
    long time = System.currentTimeMillis() - start;
    System.out.println(n + " " + (time >= 280) + " " + (time < 3000));
    e.close();
  }

  static void interruptMe()
  {
    final Thread me = Thread.currentThread();
    new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(300);
            }
          catch (InterruptedException e)
            {
            }
          me.interrupt();
        }
      }.start();
  }

  static void interrupt() throws Exception
  {
    final Pipe p = Pipe.open();
    interruptMe();
    wrong("read", new Try() { public void run() throws Exception { p.source().read(ByteBuffer.allocate(1)); } });
    System.out.println(Thread.interrupted() + " " + p.source().isOpen() + " " + p.sink().isOpen());
    final Pipe q = Pipe.open();
    Thread.currentThread().interrupt();
    wrong("interrupted before", new Try() { public void run() throws Exception { q.source().read(ByteBuffer.allocate(1)); } });
    System.out.println(Thread.interrupted() + " " + q.source().isOpen());
    final Pipe o = Pipe.open();
    new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(300);
              o.source().close();
            }
          catch (Exception e)
            {
              System.out.println(e);
            }
        }
      }.start();
    wrong("closed", new Try() { public void run() throws Exception { o.source().read(ByteBuffer.allocate(1)); } });
    Selector s = Selector.open();
    interruptMe();
    System.out.println(s.select() + " " + Thread.interrupted() + " " + s.isOpen());
    Thread.currentThread().interrupt();
    System.out.println(s.select() + " " + Thread.interrupted());
    s.close();
    File f = write("niotest.tmp", "abc");
    final FileChannel c = new FileInputStream(f).getChannel();
    Thread.currentThread().interrupt();
    wrong("file", new Try() { public void run() throws Exception { c.read(ByteBuffer.allocate(1)); } });
    System.out.println(Thread.interrupted() + " " + c.isOpen());
    f.delete();
  }

  /* One thread serves five others through pipes */
  static void echo() throws Exception
  {
    final Selector s = Selector.open();
    final Pipe[] there = new Pipe[5], back = new Pipe[5];
    final int[] good = new int[5];
    Thread[] t = new Thread[5];
    for (int i = 0; i < 5; i++)
      {
        there[i] = Pipe.open();
        back[i] = Pipe.open();
        there[i].source().configureBlocking(false);
        there[i].source().register(s, SelectionKey.OP_READ, back[i].sink());
        final int me = i;
        t[i] = new Thread()
          {
            public void run()
            {
              try
                {
                  for (int j = 0; j < 20; j++)
                    {
                      there[me].sink().write(text("thread " + me + " " + j));
                      ByteBuffer b = ByteBuffer.allocate(50);
                      back[me].source().read(b);
                      b.flip();
                      if (text(b).equals("THREAD " + me + " " + j))
                        good[me]++;
                    }
                  there[me].sink().close();
                }
              catch (IOException e)
                {
                  System.out.println(e);
                }
            }
          };
      }
    for (int i = 0; i < 5; i++)
      t[i].start();
    int open = 5;
    ByteBuffer b = ByteBuffer.allocate(100);
    while (open > 0)
      {
        s.select();
        for (Iterator it = s.selectedKeys().iterator(); it.hasNext(); )
          {
            SelectionKey k = (SelectionKey) it.next();
            it.remove();
            b.clear();
            if (((ReadableByteChannel) k.channel()).read(b) < 0)
              {
                k.cancel();
                open--;
                continue;
              }
            b.flip();
            ((WritableByteChannel) k.attachment()).write(text(text(b).toUpperCase()));
          }
      }
    s.close();
    for (int i = 0; i < 5; i++)
      {
        t[i].join();
        System.out.print(good[i] + " ");
      }
    System.out.println();
  }

  // --- Sockets ---

  static InetAddress local() throws IOException
  {
    if (local == null)
      local = InetAddress.getByName("127.0.0.1");
    return local;
  }

  static ServerSocketChannel serve() throws IOException
  {
    local();
    ServerSocketChannel c = ServerSocketChannel.open();
    c.socket().bind(null);
    return c;
  }

  static SocketAddress address(ServerSocketChannel c) throws IOException
  {
    return new InetSocketAddress(local(), c.socket().getLocalPort());
  }

  /* Blocking channels, one thread */
  static void tcp() throws Exception
  {
    final ServerSocketChannel server = serve();
    System.out.println(server.isOpen() + " " + server.isBlocking() + " " + server.validOps() + " " + (server.socket().getChannel() == server) + " " + server.socket().isBound());
    SocketChannel a = SocketChannel.open();
    System.out.println(a.isConnected() + " " + a.isConnectionPending() + " " + a.validOps() + " " + a.isOpen());
    final SocketChannel fresh = a;
    wrong("not connected", new Try() { public void run() throws Exception { fresh.read(ByteBuffer.allocate(1)); } });
    wrong("not connected 2", new Try() { public void run() throws Exception { fresh.write(ByteBuffer.allocate(1)); } });
    wrong("finish", new Try() { public void run() throws Exception { fresh.finishConnect(); } });
    System.out.println(a.connect(address(server)) + " " + a.isConnected() + " " + a.finishConnect());
    wrong("again", new Try() { public void run() throws Exception { fresh.connect(address(server)); } });
    SocketChannel b = server.accept();
    System.out.println(b.isConnected() + " " + b.isBlocking() + " " + (b.socket().getChannel() == b) + " " + (b.socket().getPort() == a.socket().getLocalPort()) + " " + b.socket().getInetAddress());
    System.out.println(a.write(text("hello")) + " " + a.write(new ByteBuffer[] { text(" "), text("world") }));
    ByteBuffer in = ByteBuffer.allocateDirect(11);
    while (in.hasRemaining() && b.read(in) >= 0) ;
    System.out.println(text((ByteBuffer) in.flip()));
    b.write(text("12345678"));
    ByteBuffer[] parts = { ByteBuffer.allocate(3), ByteBuffer.allocate(5) };
    long n = 0;
    while (n < 8)
      n += a.read(parts);
    System.out.println(n + " " + show(parts[0]) + " " + text((ByteBuffer) parts[1].flip()));
    // streams of a socket with a channel
    b.socket().getOutputStream().write(text("stream").array());
    byte[] six = new byte[6];
    new DataInputStream(a.socket().getInputStream()).readFully(six);
    System.out.println(new String(six));
    b.configureBlocking(false);
    System.out.println(b.read(ByteBuffer.allocate(5)));
    final SocketChannel nonblocking = b;
    wrong("stream", new Try() { public void run() throws Exception { nonblocking.socket().getInputStream().read(); } });
    b.configureBlocking(true);
    a.socket().shutdownOutput();
    System.out.println(b.read(ByteBuffer.allocate(5)));
    b.close();
    System.out.println(a.read(ByteBuffer.allocate(5)) + " " + b.isOpen() + " " + b.socket().isClosed());
    a.socket().close();
    System.out.println(a.isOpen());
    server.close();
    System.out.println(server.socket().isClosed());
    wrong("closed", new Try() { public void run() throws Exception { server.accept(); } });
  }

  static void connect() throws Exception
  {
    ServerSocketChannel server = serve();
    server.configureBlocking(false);
    System.out.println(server.accept() == null);
    Selector s = Selector.open();
    SelectionKey ks = server.register(s, SelectionKey.OP_ACCEPT);
    System.out.println(s.selectNow() + " " + s.select(50));
    SocketChannel a = SocketChannel.open();
    a.configureBlocking(false);
    if (! a.connect(address(server)))
      {
        SelectionKey ka = a.register(s, SelectionKey.OP_CONNECT);
        while (! ka.isConnectable())
          s.select();
        a.finishConnect();
        ka.interestOps(SelectionKey.OP_READ);
      }
    else
      a.register(s, SelectionKey.OP_READ);
    System.out.println(a.isConnected() + " " + a.isConnectionPending());
    while (! ks.isAcceptable())
      s.select();
    SocketChannel b = server.accept();
    System.out.println((b != null) + " " + (server.accept() == null));
    s.selectedKeys().clear();
    System.out.println(s.select(50) + " " + a.read(ByteBuffer.allocate(4)));
    b.write(text("abc"));
    ByteBuffer in = ByteBuffer.allocate(10);
    System.out.println(s.select() + " " + a.read(in) + " " + text((ByteBuffer) in.flip()));
    // as much as fits, then read it all
    a.keyFor(s).interestOps(SelectionKey.OP_WRITE);
    long sent = 0, got = 0;
    int n;
    ByteBuffer big = ByteBuffer.allocate(20000);
    while (sent < 20000000 && (n = a.write(big)) > 0)
      {
        sent += n;
        if (! big.hasRemaining())
          big.clear();
      }
    s.selectedKeys().clear();
    System.out.println((sent > 0) + " " + s.selectNow());
    a.socket().shutdownOutput();
    ByteBuffer drain = ByteBuffer.allocate(20000);
    while ((n = b.read(drain)) >= 0)
      {
        got += n;
        drain.clear();
      }
    System.out.println(got == sent);
    b.close();
    a.close();
    System.out.println(s.selectNow() + " " + s.keys().size());
    int port = server.socket().getLocalPort();
    server.close();
    // nobody there
    final SocketChannel c = SocketChannel.open();
    final SocketAddress nobody = new InetSocketAddress(local(), port);
    wrong("refused", new Try() { public void run() throws Exception { c.connect(nobody); } });
    System.out.println(c.isOpen());
    final SocketChannel d = SocketChannel.open();
    d.configureBlocking(false);
    try
      {
        if (! d.connect(nobody))
          {
            d.register(s, SelectionKey.OP_CONNECT);
            System.out.println(s.select() + " " + d.isConnectionPending());
          }
        d.finishConnect();
        System.out.println("connected?");
      }
    catch (ConnectException e)
      {
        System.out.println("refused " + d.isOpen());
      }
    s.close();
  }

  /* A server with one thread for all, and clients that use streams */
  static void server() throws Exception
  {
    final ServerSocketChannel server = serve();
    server.configureBlocking(false);
    Selector s = Selector.open();
    server.register(s, SelectionKey.OP_ACCEPT);
    final int port = server.socket().getLocalPort();
    final String[] results = new String[6];
    Thread[] t = new Thread[6];
    for (int i = 0; i < 6; i++)
      {
        final int me = i;
        t[i] = new Thread()
          {
            public void run()
            {
              try
                {
                  Socket x = new Socket(local, port);
                  x.setSoTimeout(60000);
                  BufferedReader in = new BufferedReader(new InputStreamReader(x.getInputStream()));
                  Writer out = new OutputStreamWriter(x.getOutputStream());
                  int good = 0;
                  for (int j = 0; j < 10; j++)
                    {
                      out.write("client " + me + "." + j + "\n");
                      out.flush();
                      if (("CLIENT " + me + "." + j).equals(in.readLine()))
                        good++;
                    }
                  x.close();
                  results[me] = good + " good";
                }
              catch (IOException e)
                {
                  results[me] = e.toString();
                }
            }
          };
        t[i].start();
      }
    int closed = 0, accepted = 0;
    ByteBuffer b = ByteBuffer.allocateDirect(200);
    while (closed < 6)
      {
        if (s.select(60000) == 0)
          {
            System.out.println("nothing for a minute");
            break;
          }
        for (Iterator it = s.selectedKeys().iterator(); it.hasNext(); )
          {
            SelectionKey k = (SelectionKey) it.next();
            it.remove();
            if (k.isAcceptable())
              {
                SocketChannel c = server.accept();
                if (c == null)
                  continue;
                c.configureBlocking(false);
                c.register(s, SelectionKey.OP_READ);
                accepted++;
              }
            else if (k.isReadable())
              {
                SocketChannel c = (SocketChannel) k.channel();
                b.clear();
                if (c.read(b) < 0)
                  {
                    c.close();
                    closed++;
                    continue;
                  }
                b.flip();
                ByteBuffer answer = text(text(b).toUpperCase());
                while (answer.hasRemaining())
                  c.write(answer);
              }
          }
      }
    for (int i = 0; i < 6; i++)
      {
        t[i].join();
        System.out.println(results[i]);
      }
    System.out.println(accepted + " " + closed);
    s.close();
    server.close();
  }

  /* Threads that wait in blocking calls */
  static void blocking() throws Exception
  {
    final ServerSocketChannel server = serve();
    Thread t = new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(200);
              SocketChannel c = SocketChannel.open(address(server));
              Thread.sleep(200);
              c.write(text("late"));
              ByteBuffer b = ByteBuffer.allocate(10);
              c.read(b);
              b.flip();
              System.out.println("thread got " + text(b));
              c.close();
            }
          catch (Exception e)
            {
              System.out.println("thread: " + e);
            }
        }
      };
    t.start();
    SocketChannel c = server.accept();
    ByteBuffer b = ByteBuffer.allocate(10);
    System.out.println(c.read(b) + " " + text((ByteBuffer) b.flip()));
    c.write(text("answer"));
    t.join();
    b.clear();
    System.out.println(c.read(b));
    c.close();
    // a selector that waits for a socket, woken up twice
    final Selector s = Selector.open();
    server.configureBlocking(false);
    server.register(s, SelectionKey.OP_ACCEPT);
    t = new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(200);
              s.wakeup();
              Thread.sleep(300);
              server.close();
              s.wakeup();
            }
          catch (Exception e)
            {
              System.out.println("thread: " + e);
            }
        }
      };
    t.start();
    System.out.println(s.select() + " " + s.keys().size());
    System.out.println(s.select() + " " + server.isOpen());
    t.join();
    System.out.println(s.selectNow() + " " + s.keys().size());
    // pipes and sockets in one selector
    final Pipe p = Pipe.open();
    p.source().configureBlocking(false);
    p.source().register(s, SelectionKey.OP_READ);
    DatagramChannel u = DatagramChannel.open();
    u.configureBlocking(false);
    u.socket().bind(new InetSocketAddress(local(), 0));
    u.register(s, SelectionKey.OP_READ);
    new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(200);
              p.sink().write(text("x"));
            }
          catch (Exception e)
            {
              System.out.println("thread: " + e);
            }
        }
      }.start();
    System.out.println(s.select(20000) + " " + (s.selectedKeys().contains(p.source().keyFor(s))));
    u.close();
    s.close();
  }

  static void udp() throws Exception
  {
    DatagramChannel a = DatagramChannel.open(), b = DatagramChannel.open();
    System.out.println(a.isOpen() + " " + a.isConnected() + " " + a.validOps() + " " + (a.socket().getChannel() == a));
    b.socket().bind(new InetSocketAddress(local(), 0));
    a.socket().bind(null);
    SocketAddress to = new InetSocketAddress(local(), b.socket().getLocalPort());
    SocketAddress from = new InetSocketAddress(local(), a.socket().getLocalPort());
    System.out.println(a.send(text("datagram"), to));
    ByteBuffer in = ByteBuffer.allocateDirect(4);
    System.out.println(b.receive(in).equals(from) + " " + text((ByteBuffer) in.flip()));
    b.configureBlocking(false);
    in.clear();
    System.out.println(b.receive(in) + " " + show(in));
    final DatagramChannel x = b;
    wrong("not connected", new Try() { public void run() throws Exception { x.read(ByteBuffer.allocate(1)); } });
    wrong("not connected 2", new Try() { public void run() throws Exception { x.write(ByteBuffer.allocate(1)); } });
    a.connect(to);
    b.connect(from);
    System.out.println(a.isConnected() + " " + b.read(in));
    Selector s = Selector.open();
    b.register(s, SelectionKey.OP_READ);
    System.out.println(s.select(50));
    System.out.println(a.write(text("one")) + " " + a.write(new ByteBuffer[] { text("t"), text("wo") }));
    System.out.println(s.select() + " " + b.read(in) + " " + text((ByteBuffer) in.flip()));
    in.clear();
    s.selectedKeys().clear();
    s.select();
    System.out.println(b.read(in) + " " + text((ByteBuffer) in.flip()));
    a.disconnect();
    System.out.println(a.isConnected());
    s.close();
    a.close();
    b.close();
    System.out.println(a.isOpen() + " " + a.socket().isClosed());
  }

  static void netinterrupt() throws Exception
  {
    final ServerSocketChannel server = serve();
    interruptMe();
    wrong("accept", new Try() { public void run() throws Exception { server.accept(); } });
    System.out.println(Thread.interrupted() + " " + server.isOpen());
    ServerSocketChannel other = serve();
    final SocketChannel c = SocketChannel.open(address(other));
    interruptMe();
    wrong("read", new Try() { public void run() throws Exception { c.read(ByteBuffer.allocate(1)); } });
    System.out.println(Thread.interrupted() + " " + c.isOpen());
    final SocketChannel d = SocketChannel.open(address(other));
    new Thread()
      {
        public void run()
        {
          try
            {
              Thread.sleep(300);
              d.close();
            }
          catch (Exception e)
            {
              System.out.println(e);
            }
        }
      }.start();
    wrong("closed", new Try() { public void run() throws Exception { d.read(ByteBuffer.allocate(1)); } });
    Selector s = Selector.open();
    other.configureBlocking(false);
    other.register(s, SelectionKey.OP_ACCEPT);
    other.accept().close();
    other.accept().close();
    interruptMe();
    System.out.println(s.select() + " " + Thread.interrupted());
    s.close();
    other.close();
  }
}

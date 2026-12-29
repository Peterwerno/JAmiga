import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;

/**
 * Stack traces: must print the same as with the JDK (run by
 * .github/workflows/cross-build.yml), except in the frames of the class library.
 * Each case runs often enough that the JIT translates it.
 */
public class TraceTest
{
  static int zero = 0;
  static int[] small = new int[2];
  static Object text = "text";
  static TraceTest nobody = null;
  int field;

  public interface Case
  {
    void run(int n);
  }

  public static class Deep implements Case
  {
    public void run(int n)
    {
      if (n % 5 != 4)
        run(n + 1);
      else
        throw new IllegalStateException(
          "deep " +
          n);
    }
  }

  static class Failing
  {
    static int value;

    static
    {
      value = 1;
      value = value / zero;
    }
  }

  static int divide(int a)
  {
    int b = a + 1;

    return b
      / zero;
  }

  /** (small enough to become a part of its caller) */
  static int element(int[] a, int i)
  {
    return a[i];
  }

  private int get()
  {
    return field;
  }

  static long loop(int n)
  {
    long sum = 0;
    for (int i = 0;
         i < 10;
         i++)
      {
        if (i == 7)
          sum += small[i];
        sum += i;
      }
    return sum;
  }

  static synchronized void locked()
  {
    synchronized (text)
      {
        Integer i =
          (Integer) text;
        i.intValue();
      }
  }

  static void finallyBlock()
  {
    try
      {
        divide(3);
      }
    finally
      {
        zero = 0;
      }
  }

  static void wrapped()
  {
    try
      {
        divide(4);
      }
    catch (ArithmeticException e)
      {
        throw new RuntimeException("wrapped", e);
      }
  }

  static void rethrown()
  {
    RuntimeException e = new RuntimeException("made here");
    zero = 0;
    throw e;
  }

  static void calls(int n)
  {
    small[0] = n; divide(n);
    small[1] = n;
  }

  static final Case[] CASES = {
    new Deep(),
    new Case() { public void run(int n) { divide(n); } },
    new Case() { public void run(int n) {
      small[0] = element(small, 0);
      small[1] = element(small,
                         2);
    } },
    new Case() { public void run(int n) { nobody.get(); } },
    new Case() { public void run(int n) { nobody.field = 3; } },
    new Case() { public void run(int n) { loop(n); } },
    new Case() { public void run(int n) { locked(); } },
    new Case() { public void run(int n) { finallyBlock(); } },
    new Case() { public void run(int n) { wrapped(); } },
    new Case() { public void run(int n) { rethrown(); } },
    new Case() { public void run(int n) { calls(n); } },
    new Case() { public void run(int n) { small = small; Object o = new int[-1]; } },
    new Case() { public void run(int n) { throw null; } },
    new Case() { public void run(int n) { long l = n; l = l % zero; } },
    new Case() { public void run(int n) { synchronized ((Object) nobody) { zero = 0; } } },
  };

  /** Without the frames of the library, whose lines are others */
  static void print(Throwable t)
  {
    for (; t != null; t = t.getCause())
      {
        System.out.println(t.getClass().getName());
        StackTraceElement[] s = t.getStackTrace();
        for (int i = 0; i < s.length; i++)
          if (s[i].getClassName().startsWith("TraceTest"))
            System.out.println("  " + s[i]);
          else
            System.out.println("  library");
      }
  }

  static String trace(Throwable t)
  {
    StringBuffer sb = new StringBuffer();
    for (; t != null; t = t.getCause())
      {
        StackTraceElement[] s = t.getStackTrace();
        for (int i = 0; i < s.length; i++)
          sb.append(s[i].getMethodName()).append(s[i].getLineNumber()).append(' ');
      }
    return sb.toString();
  }

  static void cases()
  {
    for (int c = 0; c < CASES.length; c++)
      {
        String first = null;
        for (int n = 0; n < 40; n++)
          try
            {
              CASES[c].run(0);
              System.out.println("case " + c + ": no exception");
            }
          catch (Throwable t)
            {
              String s = trace(t);
              if (first == null)
                {
                  System.out.println("case " + c);
                  print(t);
                  first = s;
                }
              else if (! s.equals(first))
                {
                  System.out.println("case " + c + ", call " + n + " is different");
                  print(t);
                  first = s;
                }
            }
      }
  }

  /** The class library calls the program, and throws exceptions itself */
  static void library()
  {
    List list = new ArrayList();
    list.add("a");
    list.add("b");
    try
      {
        Collections.sort(list, new Comparator()
          {
            public int compare(Object a, Object b)
            {
              return divide(1);
            }
          });
      }
    catch (ArithmeticException e)
      {
        StackTraceElement[] s = e.getStackTrace();
        System.out.println(s[0] + " " + s[1] + " " + s[s.length - 1]);
      }
    try
      {
        list.get(5);
      }
    catch (IndexOutOfBoundsException e)
      {
        StackTraceElement[] s = e.getStackTrace();
        int mine = 0;
        while (! s[mine].getClassName().equals("TraceTest"))
          mine++;
        System.out.println(s[mine]);
        System.out.println(mine > 0 && s[mine - 1].getLineNumber() > 0
                           && "ArrayList.java".equals(s[mine - 1].getFileName()));
      }
    try
      {
        System.arraycopy(small, 0, small, 1, 2);
      }
    catch (IndexOutOfBoundsException e)
      {
        StackTraceElement[] s = e.getStackTrace();
        int mine = 0;
        while (! s[mine].getClassName().equals("TraceTest"))
          mine++;
        System.out.println(s[0].isNativeMethod() + " " + s[0].toString().endsWith(".arraycopy(Native Method)")
                           + " " + s[mine]);
      }
  }

  /** Classes that a class loader of the program defines */
  static class Loader extends ClassLoader
  {
    protected Class findClass(String name) throws ClassNotFoundException
    {
      try
        {
          java.io.InputStream in = TraceTest.class.getResourceAsStream("TraceTest$Deep.class");
          byte[] b = new byte[10000];
          int n = 0, got;
          while ((got = in.read(b, n, b.length - n)) > 0)
            n += got;
          return defineClass("TraceTest$Deep", b, 0, n);
        }
      catch (java.io.IOException e)
        {
          throw new ClassNotFoundException(name);
        }
    }
  }

  static void depth(int n)
  {
    if (n == 0)
      throw new IllegalArgumentException();
    depth(n - 1);
  }

  static class Lines
  {
    Object made = new Object();
    RuntimeException e = new RuntimeException();

    Lines()
    {
      zero = 0;
    }
  }

  public static void main(String[] args) throws Exception
  {
    if (args.length > 0 && args[0].equals("uncaught"))
      wrapped();
    if (args.length > 0 && args[0].equals("time"))
      {
        time();
        return;
      }
    cases();
    library();
    try
      {
        System.out.println(Failing.value);
      }
    catch (ExceptionInInitializerError e)
      {
        System.out.println(e.getCause().getStackTrace()[0]);
      }
    print(new Lines().e);
    try
      {
        Class c = new Loader().loadClass("mine");
        System.out.println(c != Deep.class);
        ((Case) c.newInstance()).run(3);
      }
    catch (IllegalStateException e)
      {
        print(e);
      }
    try
      {
        depth(200);
      }
    catch (IllegalArgumentException e)
      {
        System.out.println(e.getStackTrace().length + " " + e.getStackTrace()[200] + " " + e.getStackTrace()[201]);
      }
    try
      {
        TraceTest.class.getDeclaredMethod("wrapped", null).invoke(null, null);
      }
    catch (java.lang.reflect.InvocationTargetException e)
      {
        System.out.println(e.getTargetException().getStackTrace()[0]);
      }
    java.lang.reflect.Method[] m = TraceTest.class.getDeclaredMethods();
    int modifiers = 0;
    for (int i = 0; i < m.length; i++)
      modifiers |= m[i].getModifiers();
    System.out.println("modifiers " + (modifiers & ~0x1000));
    System.out.println("DONE");
  }

  static void time()
  {
    long start = System.currentTimeMillis();
    for (int i = 0; i < 1000; i++)
      try
        {
          depth(10);
        }
      catch (IllegalArgumentException e)
        {
        }
    long end = System.currentTimeMillis();
    System.out.println("time throw " + (end - start) + " us");
    Throwable t = null;
    try
      {
        new ArrayList().get(3);
      }
    catch (IndexOutOfBoundsException e)
      {
        t = e;
      }
    start = System.currentTimeMillis();
    t.getStackTrace();
    end = System.currentTimeMillis();
    System.out.println("time first getStackTrace " + (end - start) + " ms");
    for (int i = 0; i < 100; i++)
      t.getStackTrace();
    System.out.println("time next ones " + (System.currentTimeMillis() - end) * 10 + " us");
  }
}

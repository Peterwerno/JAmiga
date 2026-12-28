/* ExecTest.java: Runtime.exec(), run in FS-UAE. Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later */
import java.io.*;

public class ExecTest
{
  private static int bad;

  private static void check(String name, boolean ok)
  {
    System.out.println((ok ? "ok    " : "WRONG ") + name);
    if (! ok)
      bad++;
  }

  private static String read(InputStream in) throws IOException
  {
    StringBuffer s = new StringBuffer();
    for (int c; (c = in.read()) >= 0;)
      s.append((char) c);
    return s.toString();
  }

  /** The commands that the test starts */
  private static void child(String[] args) throws IOException
  {
    if (args[0].equals("args"))
      for (int i = 1; i < args.length; i++)
        System.out.println("[" + args[i] + "]");
    else if (args[0].equals("exit"))
      System.exit(7);
    else if (args[0].equals("copy"))
      System.out.print(read(System.in).toUpperCase());
    else if (args[0].equals("ask"))
      {
        System.out.print("Name? ");
        System.out.println("Hello " + (char) System.in.read());
      }
    else if (args[0].equals("sleep"))
      try
        {
          Thread.sleep(1000000);
        }
      catch (InterruptedException e)
        {
        }
    else if (args[0].equals("much"))
      for (int i = 0; i < 20000; i++)
        System.out.println("line " + i);
    else if (args[0].equals("endless"))
      for (;;)
        System.out.println("endless");
  }

  public static void main(String[] args) throws Exception
  {
    if (args.length > 0)
      {
        child(args);
        return;
      }
    String java = System.getProperty("java.home") + "/bin/java";
    String cp = System.getProperty("java.class.path");
    String[] me = { java, "-cp", cp, "ExecTest" };
    Runtime r = Runtime.getRuntime();

    Process p = r.exec("Echo Hallo");
    check("output", read(p.getInputStream()).equals("Hallo\n"));
    check("return code 0", p.waitFor() == 0);
    check("no error output", p.getErrorStream().read() == -1);

    String[] odd = { "a b", "", "x*y", "\"q\"", "k=v", "a;b" };
    p = r.exec(join(me, "args", odd));
    String s = read(p.getInputStream());
    check("arguments " + s.replace('\n', ' '), s.equals("[a b]\n[]\n[x*y]\n[\"q\"]\n[k=v]\n[a;b]\n"));

    p = r.exec(join(me, "exit", new String[0]));
    check("return code 7", p.waitFor() == 7 && p.exitValue() == 7);

    p = r.exec(join(me, "copy", new String[0]));
    Writer w = new OutputStreamWriter(p.getOutputStream());
    w.write("some\ninput\n");
    w.close();
    s = read(p.getInputStream());
    check("input", s.equals("SOME\nINPUT\n"));

    // The question has to come before the answer
    p = r.exec(join(me, "ask", new String[0]));
    byte[] b = new byte[6];
    new DataInputStream(p.getInputStream()).readFully(b);
    p.getOutputStream().write("J\n".getBytes());
    s = new String(b) + read(p.getInputStream());
    check("question and answer: " + s.trim(), s.equals("Name? Hello J\n"));

    // Also while the program is still starting
    for (int i = 0; i < 4; i++)
      {
        p = r.exec(join(me, "sleep", new String[0]));
        Thread.sleep(200 * i);
        p.destroy();
        p.waitFor();
      }
    check("destroy early", true);

    p = r.exec(join(me, "much", new String[0]));
    Thread.sleep(3000);
    s = read(p.getInputStream());
    check("much output " + s.length(), s.length() == 208890 && s.endsWith("line 19999\n"));

    p = r.exec(join(me, "endless", new String[0]));
    p.getInputStream().read();
    try
      {
        p.exitValue();
        check("still running", false);
      }
    catch (IllegalThreadStateException e)
      {
        check("still running", true);
      }
    p.destroy();
    check("destroy, " + p.waitFor(), true);

    try
      {
        r.exec("NoSuchCommand");
        check("unknown command", false);
      }
    catch (IOException e)
      {
        check("unknown command: " + e.getMessage(), true);
      }

    String[] big = new String[60];
    for (int i = 0; i < big.length; i++)
      big[i] = "argument" + i;
    p = r.exec(join(me, "args", big));
    s = read(p.getInputStream());
    check("long line " + s.length(), s.endsWith("[argument59]\n"));

    File dir = new File(cp);
    p = r.exec(new String[] { "Echo", "$ExecVar" }, new String[] { "ExecVar=value" }, dir);
    s = read(p.getInputStream());
    check("variable " + s.trim(), s.equals("value\n"));

    // The VM ends although this one still runs
    r.exec(join(me, "endless", new String[0]));
    Thread.sleep(2000);
    System.out.println(bad == 0 ? "ALL OK" : bad + " WRONG");
    System.exit(bad == 0 ? 0 : 5);
  }

  private static String[] join(String[] a, String b, String[] c)
  {
    String[] all = new String[a.length + 1 + c.length];
    System.arraycopy(a, 0, all, 0, a.length);
    all[a.length] = b;
    System.arraycopy(c, 0, all, a.length + 1, c.length);
    return all;
  }
}

/*
 * VMProcess.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */
package java.lang;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * An AmigaDOS command started by Runtime.exec(). One thread runs it (it is
 * in dos.library's System() until the command has ended), another one
 * answers what the command reads and writes, see
 * src/java_lang_VMProcess.c.
 *
 * AmigaDOS commands have one output only, so getErrorStream() is empty.
 */
final class VMProcess extends Process
{
  /** The command waits when so much of its output has not been read */
  private static final int LIMIT = 65536;

  /** The native part, 0 when the command has closed its input and output */
  private int child;
  private boolean ended;
  private int result;

  /** Output that nobody has read yet: length bytes from start (a ring) */
  private byte[] data = new byte[1024];
  private int start;
  private int length;
  private boolean held;
  private boolean outputClosed;

  private final InputStream output = new Output();
  private final OutputStream input = new Input();
  private final InputStream error = new Empty();

  static Process exec(String[] cmd, String[] env, File dir) throws IOException
  {
    String path = dir == null ? null : dir.getPath();
    if (cmd.length == 0)
      throw new IndexOutOfBoundsException();
    if (dir != null && ! dir.isDirectory())
      throw new IOException(path + ": no such directory");
    String name = find(cmd[0], path);
    if (name == null)
      throw new IOException(cmd[0] + ": not found");

    StringBuffer line = new StringBuffer();
    quote(line, name);
    for (int i = 1; i < cmd.length; i++)
      {
        line.append(' ');
        quote(line, cmd[i]);
      }
    return new VMProcess(line.toString(), env, path);
  }

  private static String find(String command, String dir)
  {
    // "Work:" + "/" + "x" (to AmigaDOS that is the parent of Work:)
    int colon = command.indexOf(":/");
    if (colon >= 0)
      command = command.substring(0, colon + 1) + command.substring(colon + 2);
    String name = nativeFind(command, dir);
    // Programs start java and javac as in a JDK, but our commands are not in
    // a drawer "bin"
    if (name == null && (command.endsWith("bin/java") || command.endsWith("bin/javac")))
      name = nativeFind(command.substring(0, command.lastIndexOf("bin/")) + command.substring(command.lastIndexOf('/') + 1), dir);
    return name;
  }

  /** An argument as the Shell and ReadArgs() want it */
  private static void quote(StringBuffer line, String arg)
  {
    boolean plain = arg.length() > 0;
    for (int i = 0; plain && i < arg.length(); i++)
      plain = " \t\n\"*;=<>|`+".indexOf(arg.charAt(i)) < 0;
    if (plain)
      {
        line.append(arg);
        return;
      }
    line.append('"');
    for (int i = 0; i < arg.length(); i++)
      {
        char c = arg.charAt(i);
        if (c == '\n')
          line.append("*N");
        else
          {
            if (c == '"' || c == '*')
              line.append('*');
            line.append(c);
          }
      }
    line.append('"');
  }

  private VMProcess(final String line, final String[] env, final String dir) throws IOException
  {
    final int c = nativeOpen();
    if (c == 0)
      throw new IOException("not enough memory");
    child = c;

    // Not in the group of the calling thread, which may wait for its end
    ThreadGroup group = Thread.currentThread().getThreadGroup();
    while (group.getParent() != null)
      group = group.getParent();
    Thread serve = new Thread(group, "Runtime.exec I/O")
      {
        public void run()
        {
          byte[] buffer = new byte[4096];
          for (;;)
            {
              int n = nativeServe(c, buffer);
              if (! add(buffer, n))
                break;
            }
        }
      };
    Thread run = new Thread(group, "Runtime.exec")
      {
        public void run()
        {
          end(nativeRun(c, line, dir, env));
        }
      };
    serve.setDaemon(true);
    run.setDaemon(true);
    serve.start();
    run.start();
  }

  private synchronized void end(int code)
  {
    result = code;
    ended = true;
    notifyAll();
  }

  /** Output of the command, or (-1) its end */
  private synchronized boolean add(byte[] buffer, int n)
  {
    if (n < 0)
      {
        nativeFree(child);
        child = 0;
      }
    else if (! outputClosed)
      {
        if (length + n > data.length)
          {
            byte[] more = new byte[Math.max(2 * data.length, length + n)];
            int first = Math.min(length, data.length - start);
            System.arraycopy(data, start, more, 0, first);
            System.arraycopy(data, 0, more, first, length - first);
            data = more;
            start = 0;
          }
        int end = (start + length) % data.length;
        int first = Math.min(n, data.length - end);
        System.arraycopy(buffer, 0, data, end, first);
        System.arraycopy(buffer, first, data, 0, n - first);
        length += n;
        if (length >= LIMIT && ! held)
          hold(true);
      }
    notifyAll();
    return n >= 0;
  }

  private void hold(boolean on)
  {
    held = on;
    if (child != 0)
      nativeHold(child, on);
  }

  private synchronized int read(byte[] buffer, int offset, int count) throws IOException
  {
    if (offset < 0 || count < 0 || count > buffer.length - offset)
      throw new IndexOutOfBoundsException();
    if (count == 0)
      return 0;
    while (length == 0)
      {
        if (outputClosed)
          throw new IOException("stream closed");
        if (child == 0)
          return -1;
        try
          {
            wait();
          }
        catch (InterruptedException e)
          {
            Thread.currentThread().interrupt();
            throw new java.io.InterruptedIOException();
          }
      }
    int n = Math.min(count, Math.min(length, data.length - start));
    System.arraycopy(data, start, buffer, offset, n);
    start = (start + n) % data.length;
    length -= n;
    if (held && length < LIMIT / 2)
      hold(false);
    return n;
  }

  private synchronized void closeOutput()
  {
    outputClosed = true;
    length = 0;
    if (held)
      hold(false);
    notifyAll();
  }

  private synchronized void feed(byte[] buffer, int offset, int count) throws IOException
  {
    if (child == 0)
      {
        if (count == 0)
          return;
        throw new IOException("the command has ended");
      }
    if (! nativeFeed(child, buffer, offset, count))
      throw new IOException("not enough memory");
  }

  public OutputStream getOutputStream()
  {
    return input;
  }

  public InputStream getInputStream()
  {
    return output;
  }

  public InputStream getErrorStream()
  {
    return error;
  }

  public synchronized int waitFor() throws InterruptedException
  {
    while (! ended)
      wait();
    return result;
  }

  public synchronized int exitValue()
  {
    if (! ended)
      throw new IllegalThreadStateException("process has not exited");
    return result;
  }

  /** Sends the command a Ctrl-C; AmigaDOS cannot end it by force */
  public synchronized void destroy()
  {
    if (ended)
      return;
    closeOutput();
    if (child != 0)
      {
        nativeFeed(child, null, 0, 0);
        nativeBreak(child);
      }
  }

  private final class Output extends InputStream
  {
    public int read() throws IOException
    {
      byte[] b = new byte[1];
      return VMProcess.this.read(b, 0, 1) < 0 ? -1 : b[0] & 255;
    }

    public int read(byte[] buffer, int offset, int count) throws IOException
    {
      return VMProcess.this.read(buffer, offset, count);
    }

    public int available()
    {
      synchronized (VMProcess.this)
        {
          return length;
        }
    }

    public void close()
    {
      closeOutput();
    }
  }

  private final class Input extends OutputStream
  {
    private boolean closed;

    public void write(int b) throws IOException
    {
      write(new byte[] { (byte) b }, 0, 1);
    }

    public void write(byte[] buffer, int offset, int count) throws IOException
    {
      if (offset < 0 || count < 0 || count > buffer.length - offset)
        throw new IndexOutOfBoundsException();
      if (closed)
        throw new IOException("stream closed");
      if (count > 0)
        feed(buffer, offset, count);
    }

    public void close() throws IOException
    {
      if (closed)
        return;
      closed = true;
      feed(null, 0, 0);
    }
  }

  private static final class Empty extends InputStream
  {
    public int read()
    {
      return -1;
    }
  }

  private static native int nativeOpen();

  private static native int nativeServe(int child, byte[] buffer);

  private static native void nativeFree(int child);

  private static native boolean nativeFeed(int child, byte[] buffer, int offset, int length);

  private static native void nativeHold(int child, boolean on);

  private static native void nativeBreak(int child);

  private static native int nativeRun(int child, String command, String dir, String[] env);

  private static native String nativeFind(String command, String dir);
}

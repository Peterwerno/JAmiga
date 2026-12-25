import java.io.*;
import java.net.*;
import java.util.*;

/**
 * Tests java.net with servers in the program itself, so it needs a TCP/IP
 * stack (bsdsocket.library), but no connection to the outside. Must print
 * the same as with the JDK.
 *
 *   java NetTest [name of a test ...]
 */
public class NetTest
{
  static final String[] TESTS = { "address", "tcp", "data", "timeout", "close", "many", "udp", "url", "http" };

  static InetAddress local;

  public static void main(String[] args) throws Exception
  {
    if (args.length == 0)
      args = TESTS;
    if (System.getProperty("nettest") != null)
      System.out.println("nettest: " + System.getProperty("nettest"));
    local = InetAddress.getByName("127.0.0.1");
    for (int i = 0; i < args.length; i++)
      {
        System.out.println("--- " + args[i]);
        try
          {
            NetTest.class.getDeclaredMethod(args[i], new Class[0]).invoke(null, new Object[0]);
          }
        catch (java.lang.reflect.InvocationTargetException e)
          {
            System.out.println("FAILED: " + e.getTargetException());
            e.getTargetException().printStackTrace();
          }
      }
    System.out.println("--- end");
    System.exit(0);
  }

  static String name(Throwable t)
  {
    return t.getClass().getName();
  }

  // --- Addresses, without a name server ---

  static void address() throws Exception
  {
    InetAddress a = InetAddress.getByName("192.168.1.20");
    System.out.println(a + " " + a.getHostAddress() + " " + a.isSiteLocalAddress() + " " + a.isLoopbackAddress());
    a = InetAddress.getByAddress(new byte[] { (byte) 172, 16, 0, (byte) 255 });
    System.out.println(a + " " + a.isSiteLocalAddress());
    a = InetAddress.getByAddress("amiga", new byte[] { (byte) 224, 0, 0, 1 });
    System.out.println(a + " " + a.getHostName() + " " + a.isMulticastAddress());
    a = InetAddress.getByName("localhost");
    System.out.println(a + " " + a.isLoopbackAddress() + " " + a.equals(local));
    System.out.println(new InetSocketAddress(local, 80) + " " + new InetSocketAddress(8080));
    System.out.println(new InetSocketAddress(local, 80).equals(new InetSocketAddress("127.0.0.1", 80)));
    try
      {
        System.out.println(InetAddress.getByAddress(new byte[3]));
      }
    catch (UnknownHostException e)
      {
        System.out.println(name(e));
      }
    System.out.println(new Socket().isConnected() + " " + new Socket().isClosed() + " " + new Socket().getPort());
  }

  // --- One connection ---

  static void tcp() throws Exception
  {
    final ServerSocket server = new ServerSocket(0);
    System.out.println("port " + (server.getLocalPort() > 0) + " bound " + server.isBound());
    Thread t = new Thread()
    {
      public void run()
      {
        try
          {
            Socket s = server.accept();
            BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream()));
            PrintWriter out = new PrintWriter(s.getOutputStream(), true);
            String line = in.readLine();
            System.out.println("server: port " + (s.getLocalPort() == server.getLocalPort())
                               + " from " + s.getInetAddress());
            for (; line != null; line = in.readLine())
              out.println("echo " + line);
            out.println("end of input");
            s.close();
          }
        catch (IOException e)
          {
            e.printStackTrace();
          }
      }
    };
    t.start();
    Socket s = new Socket(local, server.getLocalPort());
    System.out.println(s.isConnected() + " " + s.isBound() + " " + s.isClosed() + " " + s.getInetAddress()
                       + " " + (s.getPort() == server.getLocalPort()) + " " + (s.getLocalPort() > 0));
    s.setTcpNoDelay(true);
    s.setKeepAlive(true);
    s.setSoLinger(true, 5);
    s.setSoTimeout(20000);
    System.out.println(s.getTcpNoDelay() + " " + s.getKeepAlive() + " " + (s.getSoLinger() >= 0) + " " + s.getSoTimeout()
                       + " " + (s.getReceiveBufferSize() > 0) + " " + (s.getSendBufferSize() > 0));
    BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream()));
    PrintWriter out = new PrintWriter(s.getOutputStream(), true);
    out.println("one");
    System.out.println(in.readLine());
    out.println("two");
    System.out.println(in.readLine());
    s.shutdownOutput();
    System.out.println(in.readLine());
    System.out.println(in.readLine());
    s.close();
    System.out.println(s.isClosed() + " " + s.isConnected());
    t.join();
    server.close();
    System.out.println(server.isClosed());
    try
      {
        server.accept();
      }
    catch (SocketException e)
      {
        System.out.println(name(e));
      }
    try
      {
        s.getOutputStream();
      }
    catch (SocketException e)
      {
        System.out.println(name(e));
      }
  }

  // --- 200 KB in both directions at the same time ---

  static byte value(int i)
  {
    return (byte) (i * 7 + (i >> 8));
  }

  static class Sender extends Thread
  {
    OutputStream out;
    int size;

    Sender(OutputStream out, int size)
    {
      this.out = out;
      this.size = size;
    }

    public void run()
    {
      byte[] buf = new byte[5000];
      try
        {
          for (int i = 0; i < size;)
            {
              int n = Math.min(buf.length, size - i);
              for (int j = 0; j < n; j++)
                buf[j] = value(i + j);
              out.write(buf, 0, n);
              i += n;
            }
        }
      catch (IOException e)
        {
          e.printStackTrace();
        }
    }
  }

  static String receive(InputStream in, int size) throws IOException
  {
    byte[] buf = new byte[3001];
    int all = 0, wrong = 0;
    while (all < size)
      {
        int n = in.read(buf, 1, 3000);
        if (n < 0)
          break;
        for (int j = 0; j < n; j++)
          if (buf[j + 1] != value(all + j))
            wrong++;
        all += n;
      }
    return all + " bytes, " + wrong + " wrong";
  }

  static void data() throws Exception
  {
    ServerSocket server = new ServerSocket(0, 5, local);
    Socket a = new Socket("127.0.0.1", server.getLocalPort());
    final Socket b = server.accept();
    Sender s1 = new Sender(a.getOutputStream(), 100000);
    Sender s2 = new Sender(b.getOutputStream(), 100000);
    final String[] result = new String[1];
    Thread r = new Thread()
    {
      public void run()
      {
        try
          {
            result[0] = receive(b.getInputStream(), 100000);
          }
        catch (IOException e)
          {
            result[0] = e.toString();
          }
      }
    };
    s1.start();
    s2.start();
    r.start();
    System.out.println("a: " + receive(a.getInputStream(), 100000));
    r.join();
    System.out.println("b: " + result[0]);
    s1.join();
    s2.join();
    a.getOutputStream().write(255);
    a.getOutputStream().write(0);
    System.out.println(b.getInputStream().read() + " " + b.getInputStream().read());
    System.out.println("available " + b.getInputStream().available());
    a.getOutputStream().write(new byte[] { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 });
    for (int i = 0; i < 50 && b.getInputStream().available() < 10; i++)
      Thread.sleep(100);
    System.out.println("available " + b.getInputStream().available());
    System.out.println("nothing to read: " + b.getInputStream().read(new byte[0]));
    a.close();
    System.out.println("one " + b.getInputStream().read() + ", available " + b.getInputStream().available());
    byte[] part = new byte[4];
    System.out.println("part " + b.getInputStream().read(part, 1, 3) + ": " + part[1] + " " + part[3]);
    System.out.println("rest " + b.getInputStream().read(new byte[100]) + " " + b.getInputStream().read());
    b.close();
    server.close();
  }

  // --- Timeouts ---

  static String time(long start, int least)
  {
    long t = System.currentTimeMillis() - start;
    return t >= least - 60 && t < least + 8000 ? "in time" : "after " + t + " ms";
  }

  static void timeout() throws Exception
  {
    ServerSocket server = new ServerSocket(0);
    server.setSoTimeout(700);
    long start = System.currentTimeMillis();
    try
      {
        server.accept();
      }
    catch (SocketTimeoutException e)
      {
        System.out.println("accept: " + name(e) + " " + time(start, 700));
      }
    Socket a = new Socket();
    a.connect(new InetSocketAddress(local, server.getLocalPort()), 5000);
    Socket b = server.accept();
    b.setSoTimeout(500);
    start = System.currentTimeMillis();
    try
      {
        b.getInputStream().read();
      }
    catch (SocketTimeoutException e)
      {
        System.out.println("read: " + name(e) + " " + time(start, 500));
      }
    // the socket can still be used
    a.getOutputStream().write(42);
    System.out.println(b.getInputStream().read());
    a.close();
    b.close();
    int port = server.getLocalPort();
    server.close();
    try
      {
        new Socket(local, port);
      }
    catch (ConnectException e)
      {
        System.out.println("closed port: " + name(e));
      }
    // the port can be used again at once
    server = new ServerSocket(port);
    System.out.println("again: " + (server.getLocalPort() == port));
    try
      {
        new ServerSocket(port);
      }
    catch (BindException e)
      {
        System.out.println("in use: " + name(e));
      }
    server.close();
  }

  // --- close() while another thread waits ---

  static void close() throws Exception
  {
    final ServerSocket server = new ServerSocket(0);
    Thread t = new Thread()
    {
      public void run()
      {
        try
          {
            server.accept();
          }
        catch (IOException e)
          {
            System.out.println("accept: " + name(e));
          }
      }
    };
    t.start();
    Thread.sleep(500);
    server.close();
    t.join(10000);
    System.out.println("ended " + !t.isAlive());

    final ServerSocket server2 = new ServerSocket(0);
    final Socket a = new Socket(local, server2.getLocalPort());
    Socket b = server2.accept();
    t = new Thread()
    {
      public void run()
      {
        try
          {
            System.out.println("read: " + a.getInputStream().read());
          }
        catch (IOException e)
          {
            System.out.println("read: " + name(e));
          }
      }
    };
    t.start();
    Thread.sleep(500);
    a.close();
    t.join(10000);
    System.out.println("ended " + !t.isAlive() + ", other side " + b.getInputStream().read());
    b.close();
    server2.close();
  }

  // --- A server with a thread for each client ---

  static void many() throws Exception
  {
    final ServerSocket server = new ServerSocket(0);
    Thread t = new Thread()
    {
      public void run()
      {
        try
          {
            for (;;)
              {
                final Socket s = server.accept();
                new Thread()
                {
                  public void run()
                  {
                    try
                      {
                        int c;
                        while ((c = s.getInputStream().read()) >= 0)
                          s.getOutputStream().write(c + 1);
                        s.close();
                      }
                    catch (IOException e)
                      {
                        e.printStackTrace();
                      }
                  }
                }.start();
              }
          }
        catch (IOException e)
          {
            System.out.println("server ends");
          }
      }
    };
    t.start();
    int sum = 0;
    for (int round = 0; round < 3; round++)
      {
        Socket[] s = new Socket[8];
        for (int i = 0; i < s.length; i++)
          s[i] = new Socket(local, server.getLocalPort());
        for (int i = 0; i < s.length; i++)
          s[i].getOutputStream().write(i * 10);
        for (int i = s.length - 1; i >= 0; i--)
          sum += s[i].getInputStream().read();
        for (int i = 0; i < s.length; i++)
          s[i].close();
      }
    System.out.println("sum " + sum);
    server.close();
    t.join();
  }

  // --- Datagrams ---

  static void udp() throws Exception
  {
    DatagramSocket a = new DatagramSocket(0, local);
    DatagramSocket b = new DatagramSocket(0, local);
    b.setSoTimeout(5000);
    a.setSoTimeout(400);
    byte[] text = "Hello by UDP".getBytes();
    a.send(new DatagramPacket(text, text.length, local, b.getLocalPort()));
    DatagramPacket p = new DatagramPacket(new byte[100], 100);
    b.receive(p);
    System.out.println(new String(p.getData(), 0, p.getLength()) + " from " + p.getAddress() + " "
                       + (p.getPort() == a.getLocalPort()));
    // the answer, and the end of a long one is lost
    b.send(new DatagramPacket(text, 6, 2, p.getAddress(), p.getPort()));
    p = new DatagramPacket(new byte[10], 4, 3);
    a.receive(p);
    System.out.println(p.getLength() + " " + p.getOffset() + " " + new String(p.getData(), 4, p.getLength()));
    long start = System.currentTimeMillis();
    try
      {
        a.receive(p);
      }
    catch (SocketTimeoutException e)
      {
        System.out.println("receive: " + name(e) + " " + time(start, 400));
      }
    a.connect(local, b.getLocalPort());
    System.out.println(a.isConnected() + " " + a.getInetAddress());
    a.send(new DatagramPacket(new byte[0], 0));
    p = new DatagramPacket(new byte[100], 100);
    b.receive(p);
    System.out.println("empty: " + p.getLength());
    a.close();
    b.close();
    System.out.println(a.isClosed());
  }

  // --- URL and URI ---

  static void url() throws Exception
  {
    URL u = new URL("http://user@www.example.org:8080/dir/file.html?a=b&c#part");
    System.out.println(u.getProtocol() + " " + u.getHost() + " " + u.getPort() + " " + u.getDefaultPort() + " "
                       + u.getPath() + " " + u.getQuery() + " " + u.getRef() + " " + u.getUserInfo() + " " + u.getFile());
    System.out.println(new URL(u, "../other.txt") + " " + new URL(u, "/top") + " " + new URL(u, "x?y=z"));
    System.out.println(URLEncoder.encode("a b&c=\u00e4/\u20ac", "UTF-8") + " "
                       + URLDecoder.decode("a+b%26c%3D%2F", "UTF-8"));
    URI i = new URI("http://www.example.org/a/./b/../c");
    System.out.println(i.normalize() + " " + i.resolve("d") + " " + i.getHost());
    try
      {
        System.out.println(new URL("nothing://www.example.org/"));
      }
    catch (MalformedURLException e)
      {
        System.out.println(e);
      }
  }

  // --- HTTP ---

  /** A small web server that answers one request per connection */
  static class Web extends Thread
  {
    ServerSocket server;

    Web() throws IOException
    {
      server = new ServerSocket(0, 5, local);
    }

    public void run()
    {
      try
        {
          for (;;)
            {
              final Socket s = server.accept();
              new Thread()
              {
                public void run()
                {
                  try
                    {
                      answer(s);
                      s.close();
                    }
                  catch (IOException e)
                    {
                      e.printStackTrace();
                    }
                }
              }.start();
            }
        }
      catch (IOException e)
        {
          if (!server.isClosed())
            e.printStackTrace();
        }
    }

    void answer(Socket s) throws IOException
    {
      InputStream in = new BufferedInputStream(s.getInputStream());
      OutputStream out = new BufferedOutputStream(s.getOutputStream());
      String request = line(in);
      // (the JDK makes a connection without a request after too many redirects)
      if (request.length() == 0)
        return;
      int length = 0;
      String test = "none", type = "none";
      for (String l; (l = line(in)).length() > 0;)
        {
          String low = l.toLowerCase();
          if (low.startsWith("content-length:"))
            length = Integer.parseInt(l.substring(15).trim());
          if (low.startsWith("x-test:"))
            test = l.substring(7).trim();
          if (low.startsWith("content-type:"))
            type = l.substring(13).trim();
        }
      StringBuffer body = new StringBuffer();
      while (length-- > 0)
        body.append((char) in.read());
      String[] parts = split(request);
      String path = parts[1];
      String text = parts[0] + " " + path + " " + parts[2] + " test=" + test + "\n";
      if (path.equals("/moved"))
        reply(out, "302 Found", "Location: /plain?after=moved\r\n", "gone");
      else if (path.equals("/loop"))
        reply(out, "301 Moved Permanently", "Location: http://127.0.0.1:" + server.getLocalPort() + "/loop\r\n", "");
      else if (path.equals("/none"))
        reply(out, "404 Not Found", "", "no such page\n");
      else if (path.equals("/post"))
        reply(out, "200 OK", "", text + type + ": " + body + "\n");
      else if (path.equals("/chunks"))
        {
          write(out, "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nContent-Type: text/plain\r\n\r\n");
          write(out, "6\r\nfirst \r\nA;x=y\r\nand second\r\n1\r\n\n\r\n0\r\nEnd: yes\r\n\r\n");
        }
      else if (path.equals("/old"))
        write(out, "HTTP/1.0 200 OK\r\n\r\nno length\nat all\n");
      else if (path.equals("/big"))
        {
          write(out, "HTTP/1.1 200 OK\r\nContent-Length: 50000\r\n\r\n");
          for (int i = 0; i < 50000; i++)
            out.write(value(i));
        }
      else
        reply(out, "200 OK", "Last-Modified: Fri, 25 Dec 2026 12:00:00 GMT\r\nX-Two: a\r\nX-Two: b\r\n", text);
      out.flush();
    }

    static String[] split(String s)
    {
      StringTokenizer t = new StringTokenizer(s);
      return new String[] { t.nextToken(), t.nextToken(), t.nextToken() };
    }

    static void reply(OutputStream out, String status, String head, String text) throws IOException
    {
      write(out, "HTTP/1.1 " + status + "\r\nContent-Type: text/plain\r\nContent-Length: " + text.length()
            + "\r\n" + head + "Connection: close\r\n\r\n" + text);
    }

    static void write(OutputStream out, String s) throws IOException
    {
      out.write(s.getBytes("ISO-8859-1"));
    }

    static String line(InputStream in) throws IOException
    {
      StringBuffer b = new StringBuffer();
      for (int c; (c = in.read()) >= 0 && c != '\n';)
        if (c != '\r')
          b.append((char) c);
      return b.toString();
    }
  }

  static void print(InputStream in) throws IOException
  {
    BufferedReader r = new BufferedReader(new InputStreamReader(in));
    for (String l; (l = r.readLine()) != null;)
      System.out.println("  " + l);
    r.close();
  }

  static void http() throws Exception
  {
    Web web = new Web();
    web.start();
    String base = "http://127.0.0.1:" + web.server.getLocalPort();
    print(new URL(base + "/plain").openStream());
    HttpURLConnection c = (HttpURLConnection) new URL(base + "/plain?x=1").openConnection();
    c.setRequestProperty("X-Test", "yes");
    c.setUseCaches(false);
    System.out.println(c.getResponseCode() + " " + c.getResponseMessage() + " " + c.getContentType() + " "
                       + c.getContentLength() + " " + c.getLastModified() + " " + c.getHeaderField("x-two")
                       + " " + c.getHeaderField(0) + " " + c.getHeaderField("nothing"));
    print(c.getInputStream());

    c = (HttpURLConnection) new URL(base + "/moved").openConnection();
    print(c.getInputStream());
    System.out.println(c.getResponseCode() + " " + c.getURL().getFile());

    c = (HttpURLConnection) new URL(base + "/moved").openConnection();
    c.setInstanceFollowRedirects(false);
    System.out.println(c.getResponseCode() + " " + c.getHeaderField("Location"));

    try
      {
        new URL(base + "/loop").openStream();
      }
    catch (ProtocolException e)
      {
        System.out.println("loop: " + name(e));
      }

    c = (HttpURLConnection) new URL(base + "/none").openConnection();
    try
      {
        c.getInputStream();
      }
    catch (FileNotFoundException e)
      {
        System.out.println(name(e) + " " + c.getResponseCode());
        print(c.getErrorStream());
      }

    c = (HttpURLConnection) new URL(base + "/post").openConnection();
    c.setDoOutput(true);
    OutputStream out = c.getOutputStream();
    out.write("name=JAmiga&n=1".getBytes());
    out.close();
    print(c.getInputStream());

    c = (HttpURLConnection) new URL(base + "/head").openConnection();
    c.setRequestMethod("HEAD");
    System.out.println("HEAD " + c.getResponseCode() + " " + c.getInputStream().read());

    print(new URL(base + "/chunks").openStream());
    print(new URL(base + "/old").openStream());
    System.out.println("big: " + receive(new URL(base + "/big").openStream(), 60000));

    web.server.close();
    web.join();
    try
      {
        new URL(base + "/plain").openStream();
      }
    catch (ConnectException e)
      {
        System.out.println("no server: " + name(e));
      }
  }
}

import java.io.*;
import java.net.*;
import java.security.MessageDigest;
import java.security.cert.*;
import java.util.*;
import javax.net.ssl.*;

/**
 * Tests https and SSLSocket with the servers of ci/tlsserver.py on this
 * computer, so it needs a TCP/IP stack, but no connection to the outside.
 * Each line begins with "ok" or "FAILED".
 *
 *   java -Dde.jamiga.ssl.roots=root.pem [-Dport=4430] SslTest [name of a test ...]
 */
public class SslTest
{
  static final String[] TESTS = { "https", "bad", "modern", "again", "redirect", "post", "proxy", "sockets", "context", "session" };

  static int port;

  public static void main(String[] args) throws Exception
  {
    port = Integer.getInteger("port", 4430).intValue();
    if (args.length == 0)
      args = TESTS;
    long all = System.currentTimeMillis();
    for (int i = 0; i < args.length; i++)
      {
        long start = System.currentTimeMillis();
        try
          {
            SslTest.class.getDeclaredMethod(args[i], new Class[0]).invoke(null, new Object[0]);
          }
        catch (java.lang.reflect.InvocationTargetException e)
          {
            System.out.println("FAILED " + args[i] + ": " + e.getTargetException());
            e.getTargetException().printStackTrace(System.out);
          }
        System.out.println("--- " + args[i] + ": " + (System.currentTimeMillis() - start) + " ms");
      }
    System.out.println("--- end, " + (System.currentTimeMillis() - all) + " ms");
    System.exit(0);
  }

  static void check(String what, Object got, Object wanted)
  {
    if (wanted.equals(got) || got != null && wanted instanceof String && ((String) wanted).endsWith("*")
        && got.toString().startsWith(((String) wanted).substring(0, ((String) wanted).length() - 1)))
      System.out.println("ok " + what);
    else
      System.out.println("FAILED " + what + ": " + got + " instead of " + wanted);
  }

  static byte[] pattern(int n)
  {
    byte[] b = new byte[n];
    for (int i = 0; i < n; i++)
      b[i] = (byte) (i * 7 + (i >> 8));
    return b;
  }

  static HttpURLConnection open(int server, String path) throws IOException
  {
    return (HttpURLConnection) new URL((server == 40 ? "http" : "https") + "://localhost:" + (port + server) + path)
      .openConnection();
  }

  static byte[] bytes(InputStream in) throws IOException
  {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    byte[] b = new byte[3000];
    int n;
    while ((n = in.read(b)) >= 0)
      out.write(b, 0, n);
    in.close();
    return out.toByteArray();
  }

  static String text(URLConnection c)
  {
    try
      {
        return new String(bytes(c.getInputStream()), "ISO-8859-1");
      }
    catch (IOException e)
      {
        return e.toString();
      }
  }

  static String get(int server, String path) throws IOException
  {
    return text(open(server, path));
  }

  // --- the tests ---

  static void https() throws Exception
  {
    String[] suites = {
      "TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256", "TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256",
      "TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384", "TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256",
      "TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA384", "TLS_RSA_WITH_AES_128_GCM_SHA256",
      "TLS_RSA_WITH_AES_256_CBC_SHA256", "TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384",
      "TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256"
    };
    for (int i = 0; i < suites.length; i++)
      {
        HttpsURLConnection c = (HttpsURLConnection) open(i, "/data?40000");
        byte[] b = bytes(c.getInputStream());
        check("data " + i, Boolean.valueOf(Arrays.equals(b, pattern(40000))), Boolean.TRUE);
        check("suite " + i, c.getCipherSuite(), suites[i]);
      }
    HttpsURLConnection c = (HttpsURLConnection) open(1, "/missing");
    check("missing", text(c), "java.io.FileNotFoundException: https://localhost:*");
    check("code", new Integer(c.getResponseCode()), new Integer(404));
    check("error stream", new String(bytes(c.getErrorStream())), "hello TLSv1.2");
    check("type", c.getContentType(), "text/plain");
    java.security.cert.Certificate[] chain = c.getServerCertificates();
    X509Certificate x = (X509Certificate) chain[0];
    check("chain", new Integer(chain.length), new Integer(2));
    check("subject", x.getSubjectDN().toString(), "O=JAmiga*");
    check("key", x.getPublicKey().getAlgorithm(), "EC");
    check("signature", x.getSigAlgName(), "SHA384withECDSA");
    check("names", x.getSubjectAlternativeNames().toString(), "[[2, localhost], [2, *.test.example], [7, 127.0.0.1]]");
    chain[1].getEncoded();
    check("cut", new Integer(bytes(open(1, "/cut").getInputStream()).length), new Integer(5000));
    c = (HttpsURLConnection) open(1, "/data?100000");
    c.getInputStream().close();
    check("after a part", get(1, "/hello"), "hello TLSv1.2");
    c = (HttpsURLConnection) open(1, "/hello");
    c.setRequestMethod("HEAD");
    check("HEAD", text(c) + c.getContentLength(), "13");
  }

  static void bad() throws Exception
  {
    String handshake = "javax.net.ssl.SSLHandshakeException: ";
    String unknown = handshake + "The certificate of the server is not signed by an authority that is known here";
    check("unknown authority", get(10, "/hello"), unknown);
    check("expired", get(11, "/hello"), handshake + "The certificate of the server has expired*");
    check("not yet valid", get(12, "/hello"), handshake + "The certificate of the server has expired or is not valid yet*");
    check("other name", get(13, "/hello"), "java.io.IOException: HTTPS hostname wrong:  should be <localhost>");
    check("no authority", get(14, "/hello"), handshake + "A certificate was signed by one that may not do that");
    check("forged", get(15, "/hello"), handshake + "The signature of a certificate is wrong");
    check("self-signed", get(16, "/hello"), unknown);
    check("weak", get(17, "/hello"), handshake + "The key of a certificate is too short");
    check("usage", get(18, "/hello"), handshake + "The certificate of the server is not meant for this");
    check("common name", get(19, "/hello"), "java.io.IOException: HTTPS hostname wrong:  should be <localhost>");
    check("ends at once", get(21, "/hello"), "java*");
    check("no TLS", get(22, "/hello"), handshake + "Unsupported or unrecognized SSL message*");
    check("https to http", get(40, "/hello"), "hello plain");
  }

  /** TLS 1.3 */
  static void modern() throws Exception
  {
    String handshake = "javax.net.ssl.SSLHandshakeException: ";
    int[] servers = { 23, 24, 25 };
    String[] suites = { "TLS_CHACHA20_POLY1305_SHA256", "TLS_AES_128_GCM_SHA256", "TLS_AES_256_GCM_SHA384" };
    for (int i = 0; i < servers.length; i++)
      {
        HttpsURLConnection c = (HttpsURLConnection) open(servers[i], "/data?40000");
        byte[] b = bytes(c.getInputStream());
        check("data " + servers[i], Boolean.valueOf(Arrays.equals(b, pattern(40000))), Boolean.TRUE);
        check("suite " + servers[i], c.getCipherSuite(), suites[i]);
      }
    HttpURLConnection c = open(24, "/echo");
    c.setDoOutput(true);
    c.getOutputStream().write(pattern(30000));
    check("post", text(c), "POST 30000 bytes ok");
    check("only TLS 1.3", get(20, "/hello"), "hello TLSv1.3");
    check("both versions", get(26, "/hello"), "hello TLSv1.3");
    check("P-256", get(27, "/hello"), "hello TLSv1.3");
    check("P-384", get(28, "/hello"), "hello TLSv1.3");
    check("cut", new Integer(bytes(open(24, "/cut").getInputStream()).length), new Integer(5000));
    get(24, "/stale");
    String next = get(24, "/connection");
    check("a new one with the ticket", next.substring(next.indexOf(' ') + 1), "resumed");
    check("downgrade", get(29, "/hello"), handshake + "The server chose TLS 1.2, but knows TLS 1.3*");
    c = open(30, "/data?60000");
    c.getInputStream();
    try
      {
        bytes(c.getInputStream());
        System.out.println("FAILED damage");
      }
    catch (IOException e)
      {
        check("damage", e.toString(), "javax.net.ssl.SSLException: Damaged data from the server");
      }

    SSLSocketFactory f = (SSLSocketFactory) SSLSocketFactory.getDefault();
    SSLSocket s = (SSLSocket) f.createSocket("localhost", port + 26);
    check("protocols", Arrays.asList(s.getSupportedProtocols()).toString(), "[TLSv1.3, TLSv1.2]");
    s.startHandshake();
    check("protocol", s.getSession().getProtocol(), "TLSv1.3");
    check("talk", talk(s, "/hello"), "hello TLSv1.3");
    s = (SSLSocket) f.createSocket("localhost", port + 26);
    s.setEnabledProtocols(new String[] { "TLSv1.2" });
    check("only TLS 1.2 enabled", talk(s, "/hello"), "hello TLSv1.2");
    s = (SSLSocket) f.createSocket("localhost", port);
    s.setEnabledProtocols(new String[] { "TLSv1.3" });
    try
      {
        s.startHandshake();
        System.out.println("FAILED only TLS 1.3 enabled");
      }
    catch (SSLHandshakeException e)
      {
        check("only TLS 1.3 enabled", e.getMessage(), "Received fatal alert: protocol_version*");
      }
    s = (SSLSocket) f.createSocket("localhost", port);
    s.setEnabledProtocols(new String[] { "TLSv1.3" });
    s.setEnabledCipherSuites(new String[] { "TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256" });
    try
      {
        s.startHandshake();
        System.out.println("FAILED nothing enabled");
      }
    catch (SSLHandshakeException e)
      {
        check("nothing enabled", e.getMessage(), "No appropriate protocol*");
      }
    System.setProperty("https.protocols", "SSLv3,TLSv1.2");
    // (not the connection that is still there)
    c = open(26, "/hello");
    ((HttpsURLConnection) c).setSSLSocketFactory(new de.jamiga.ssl.TlsContext().getSocketFactory());
    check("https.protocols", text(c), "hello TLSv1.2");
    System.getProperties().remove("https.protocols");
  }

  /** The second request takes the same connection, another program's a session */
  static void again() throws Exception
  {
    String first = get(1, "/connection");
    check("first", first, "*");
    check("the same connection", get(1, "/connection"), first);
    get(1, "/data?20000");
    check("after chunks", get(1, "/connection"), first);
    get(1, "/stale");
    String next = get(1, "/connection");
    check("a new one with the old keys", next.substring(next.indexOf(' ') + 1), "resumed");
    HttpURLConnection c = open(1, "/connection");
    c.setRequestProperty("Connection", "close");
    check("the last request there", text(c), next);
    check("new one", Boolean.valueOf(! get(1, "/connection").equals(next)), Boolean.TRUE);
  }

  static void redirect() throws Exception
  {
    HttpURLConnection c = open(0, "/redirect?1");
    check("redirect", text(c), "hello TLSv1.2");
    check("new address", c.getURL().toString(), "https://localhost:" + port + "/hello?1");
    c = open(40, "/up");
    check("http to https", text(c), "*");
    check("its address", c.getURL().toString(), "https://localhost:" + (port + 1) + "/connection");
    c = open(0, "/down");
    check("https to http", new Integer(c.getResponseCode()), new Integer(302));
    c = open(0, "/redirect?2");
    c.setInstanceFollowRedirects(false);
    check("not followed", new Integer(c.getResponseCode()), new Integer(302));
  }

  static void post() throws Exception
  {
    for (int i = 0; i < 2; i++)
      {
        HttpURLConnection c = open(i, "/echo");
        c.setDoOutput(true);
        if (i == 1)
          c.connect();
        c.getOutputStream().write(pattern(30000));
        check("post " + i, text(c), "POST 30000 bytes ok");
      }
  }

  static void proxy() throws Exception
  {
    System.setProperty("https.proxyHost", "localhost");
    System.setProperty("https.proxyPort", String.valueOf(port + 41));
    HttpURLConnection c = open(3, "/hello");
    check("proxy", text(c), "hello TLSv1.2");
    check("usingProxy", Boolean.valueOf(c.usingProxy()), Boolean.TRUE);
    c = (HttpURLConnection) new URL("https://127.0.0.1:" + port + "/hello").openConnection();
    check("refused", text(c), "java.io.IOException: Unable to tunnel through proxy. Proxy returns \"HTTP/1.1 403 Forbidden\"");
    System.setProperty("https.proxyHost", "");
    c = (HttpURLConnection) new URL("https://127.0.0.1:" + port + "/hello").openConnection();
    check("address", text(c), "hello TLSv1.2");
  }

  static String talk(Socket s, String path) throws IOException
  {
    s.getOutputStream().write(("GET " + path + " HTTP/1.1\r\nHost: localhost\r\n\r\n").getBytes());
    BufferedReader in = new BufferedReader(new InputStreamReader(s.getInputStream(), "ISO-8859-1"));
    String line, last = null;
    while ((line = in.readLine()) != null)
      last = line;
    s.close();
    return last;
  }

  static void sockets() throws Exception
  {
    SSLSocketFactory f = (SSLSocketFactory) SSLSocketFactory.getDefault();
    check("createSocket", talk(f.createSocket("localhost", port + 1), "/hello"), "hello TLSv1.2");
    check("address", talk(f.createSocket(InetAddress.getByName("127.0.0.1"), port), "/hello"), "hello TLSv1.2");
    Socket plain = new Socket("localhost", port + 1);
    SSLSocket s = (SSLSocket) f.createSocket(plain, "localhost", port + 1, true);
    check("on top", talk(s, "/hello"), "hello TLSv1.2");
    check("closed", Boolean.valueOf(plain.isClosed() && s.isClosed()), Boolean.TRUE);
    try
      {
        s.getInputStream();
        System.out.println("FAILED closed socket");
      }
    catch (SocketException e)
      {
        check("closed socket", e.getMessage(), "Socket is closed");
      }

    s = (SSLSocket) f.createSocket();
    s.connect(new InetSocketAddress("localhost", port), 5000);
    final int[] events = new int[1];
    s.addHandshakeCompletedListener(new HandshakeCompletedListener()
      {
        public void handshakeCompleted(HandshakeCompletedEvent e)
        {
          events[0]++;
        }
      });
    s.startHandshake();
    check("listener", new Integer(events[0]), new Integer(1));
    check("protocol", s.getSession().getProtocol(), "TLSv1.2");
    s.setSoTimeout(300);
    try
      {
        s.getInputStream().read();
        System.out.println("FAILED timeout");
      }
    catch (SocketTimeoutException e)
      {
        check("timeout", e.getMessage(), "Read timed out");
      }
    s.setSoTimeout(0);
    check("available", new Integer(s.getInputStream().available()), new Integer(0));
    check("after the timeout", talk(s, "/hello"), "hello TLSv1.2");

    // close() ends the read() of another thread
    final SSLSocket w = (SSLSocket) f.createSocket("localhost", port);
    w.startHandshake();
    final String[] result = new String[1];
    Thread t = new Thread()
      {
        public void run()
        {
          try
            {
              result[0] = "read " + w.getInputStream().read();
            }
          catch (IOException e)
            {
              result[0] = e.toString();
            }
        }
      };
    t.start();
    Thread.sleep(300);
    w.close();
    t.join(5000);
    check("close while reading", result[0], "java.net.SocketException: Socket closed");

    try
      {
        s = (SSLSocket) f.createSocket("localhost", port + 10);
        s.startHandshake();
        System.out.println("FAILED unknown authority");
      }
    catch (SSLHandshakeException e)
      {
        check("unknown authority", e.getMessage(), "The certificate of the server is not signed*");
      }
    s = (SSLSocket) f.createSocket("localhost", port + 10);
    check("no session", s.getSession().getCipherSuite(), "SSL_NULL_WITH_NULL_NULL");
    s = (SSLSocket) f.createSocket("localhost", port + 3);
    s.setEnabledCipherSuites(new String[] { "TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256" });
    try
      {
        s.startHandshake();
        System.out.println("FAILED suite");
      }
    catch (SSLHandshakeException e)
      {
        check("suite not enabled", e.getMessage(), "The server wants TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA256*");
      }
  }

  /** Trusts one certificate */
  static class Pinned implements X509TrustManager
  {
    int count;
    String type;

    public void checkClientTrusted(X509Certificate[] chain, String type)
    {
    }

    public void checkServerTrusted(X509Certificate[] chain, String type) throws CertificateException
    {
      count++;
      this.type = type;
      if (chain[0].getSubjectDN().toString().indexOf("unknown") < 0)
        throw new CertificateException("not the one");
    }

    public X509Certificate[] getAcceptedIssuers()
    {
      return new X509Certificate[0];
    }
  }

  static void context() throws Exception
  {
    Pinned pinned = new Pinned();
    SSLContext own = SSLContext.getInstance("TLS");
    own.init(null, new TrustManager[] { pinned }, new java.security.SecureRandom());
    HttpsURLConnection c = (HttpsURLConnection) open(10, "/hello");
    c.setSSLSocketFactory(own.getSocketFactory());
    check("own trust manager", text(c), "hello TLSv1.2");
    check("type", pinned.count + pinned.type, "1ECDHE_ECDSA");
    c = (HttpsURLConnection) open(1, "/hello");
    c.setSSLSocketFactory(own.getSocketFactory());
    check("refused", text(c), "javax.net.ssl.SSLHandshakeException: java.security.cert.CertificateException: not the one");
    check("others do not trust it", get(10, "/hello"), "javax.net.ssl.SSLHandshakeException*");

    final String[] asked = new String[1];
    c = (HttpsURLConnection) open(13, "/hello");
    c.setHostnameVerifier(new HostnameVerifier()
      {
        public boolean verify(String host, SSLSession session)
        {
          asked[0] = host + " " + session.getPeerHost();
          return true;
        }
      });
    check("own verifier", text(c), "hello TLSv1.2");
    check("asked", asked[0], "localhost localhost");
    check("others ask again", get(13, "/hello"), "java.io.IOException: HTTPS hostname wrong*");

    TrustManagerFactory f = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm());
    f.init((java.security.KeyStore) null);
    X509TrustManager usual = (X509TrustManager) f.getTrustManagers()[0];
    CertificateFactory certificates = CertificateFactory.getInstance("X.509");
    c = (HttpsURLConnection) open(1, "/hello");
    text(c);
    X509Certificate[] chain = new X509Certificate[2];
    System.arraycopy(c.getServerCertificates(), 0, chain, 0, 2);
    usual.checkServerTrusted(chain, "ECDHE_ECDSA");
    System.out.println("ok checkServerTrusted");
    try
      {
        usual.checkServerTrusted(new X509Certificate[] { chain[0] }, "ECDHE_ECDSA");
        System.out.println("FAILED half a chain");
      }
    catch (CertificateException e)
      {
        check("half a chain", e.getMessage(), "The certificate of the server is not signed*");
      }
  }

  static void session() throws Exception
  {
    SSLContext own = SSLContext.getInstance("SSL");
    own.init(null, null, null);
    for (int i = 0; i < 2; i++)
      {
        SSLSocket s = (SSLSocket) own.getSocketFactory().createSocket("localhost", port + 5);
        String answer = talk(s, "/connection");
        check("session " + i, answer.substring(answer.indexOf(' ') + 1), i == 0 ? "new" : "resumed");
        check("certificates " + i, new Integer(s.getSession().getPeerCertificates().length), new Integer(2));
      }
    Enumeration ids = own.getClientSessionContext().getIds();
    byte[] id = (byte[]) ids.nextElement();
    SSLSession s = own.getClientSessionContext().getSession(id);
    check("host", s.getPeerHost(), "localhost");
    s.invalidate();
    String answer = talk(own.getSocketFactory().createSocket("localhost", port + 5), "/connection");
    check("after invalidate()", answer.substring(answer.indexOf(' ') + 1), "new");
  }
}

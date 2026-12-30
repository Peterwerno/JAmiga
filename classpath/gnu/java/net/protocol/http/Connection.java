/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package gnu.java.net.protocol.http;

import java.io.BufferedInputStream;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.ProtocolException;
import java.net.Socket;
import java.net.SocketException;
import java.net.URL;
import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/**
 * URLs with "http:". One connection per request (HTTP/1.1 with
 * "Connection: close"), redirections, chunked replies, POST and a proxy
 * (system properties http.proxyHost, http.proxyPort, http.nonProxyHosts).
 *
 * It also does the work for "https:" (gnu.java.net.protocol.https, in
 * extra.zip; https.proxyHost, https.proxyPort). A connection with TLS takes
 * seconds to open, so it is kept for the next request to the same server.
 * A redirection from http to https is followed, unlike in the JDK: many
 * servers only have this one answer for http.
 */
public class Connection extends HttpURLConnection
{
  private static final int MAX_REDIRECTS = 20;
  /** Longest line of a reply */
  private static final int MAX_LINE = 65536;

  private Socket socket;
  private InputStream in;
  private OutputStream socketOut;
  /** The content for the server */
  private ByteArrayOutputStream content;
  private boolean contentStarted;
  private boolean proxy;
  /** Makes the sockets for https, null: not needed so far */
  private Secure secure;
  /** The socket was used before, so the server may have ended it already */
  private boolean reused;
  /** Whether it can be used once more */
  private boolean keep;
  /** Of the socket, with what was read ahead */
  private InputStream replies;
  /** Why connect() failed, for later calls */
  private IOException failure;

  /** What the program has set: names as given, values are Lists */
  private final LinkedHashMap request = new LinkedHashMap();

  /** The reply: names (null for the first line) and values in turn */
  private ArrayList reply = new ArrayList();

  protected Connection(URL url)
  {
    super(url);
  }

  /** For https */
  public Connection(URL url, Secure secure)
  {
    super(url);
    this.secure = secure;
  }

  private static String property(String name)
  {
    try
      {
        String value = System.getProperty(name);
        return value == null || value.length() == 0 ? null : value;
      }
    catch (SecurityException e)
      {
        return null;
      }
  }

  // --- the request ---

  private void checkRequest(String key)
  {
    if (connected)
      throw new IllegalStateException("Already connected");
    if (key == null)
      throw new NullPointerException("key is null");
  }

  private static void checkText(String s)
  {
    if (s != null && (s.indexOf('\n') >= 0 || s.indexOf('\r') >= 0))
      throw new IllegalArgumentException("Illegal character(s) in message header");
  }

  /** The key as it is in the map, whatever its case, or null */
  private String findKey(String key)
  {
    for (java.util.Iterator i = request.keySet().iterator(); i.hasNext();)
      {
        String k = (String) i.next();
        if (k.equalsIgnoreCase(key))
          return k;
      }
    return null;
  }

  public void setRequestProperty(String key, String value)
  {
    checkRequest(key);
    checkText(key);
    checkText(value);
    String old = findKey(key);
    if (old != null)
      request.remove(old);
    ArrayList values = new ArrayList(1);
    values.add(value);
    request.put(key, values);
  }

  public void addRequestProperty(String key, String value)
  {
    checkRequest(key);
    checkText(key);
    checkText(value);
    String old = findKey(key);
    if (old == null)
      setRequestProperty(key, value);
    else
      ((List) request.get(old)).add(value);
  }

  public String getRequestProperty(String key)
  {
    String k = key == null ? null : findKey(key);
    if (k == null)
      return null;
    List values = (List) request.get(k);
    return (String) values.get(values.size() - 1);
  }

  public Map getRequestProperties()
  {
    if (connected)
      throw new IllegalStateException("Already connected");
    return Collections.unmodifiableMap(request);
  }

  public OutputStream getOutputStream() throws IOException
  {
    if (! doOutput)
      throw new ProtocolException("cannot write to a URLConnection if doOutput=false - call setDoOutput(true)");
    if (contentStarted && content == null || in != null)
      throw new ProtocolException("Cannot write output after reading input.");
    if (method.equals("GET"))
      method = "POST";
    else if (method.equals("HEAD") || method.equals("TRACE"))
      throw new ProtocolException("HTTP method " + method + " doesn't support output");
    contentStarted = true;
    if (content == null)
      content = new ByteArrayOutputStream(512);
    return content;
  }

  // --- the connection ---

  /**
   * Opens the connection. The request is sent when the program asks for the
   * reply, until then it may write the content.
   */
  public void connect() throws IOException
  {
    if (connected)
      return;
    open(true);
    connected = true;
  }

  private boolean useProxy(String host)
  {
    String list = property("http.nonProxyHosts");
    if (list == null)
      return true;
    java.util.StringTokenizer t = new java.util.StringTokenizer(list.toLowerCase(java.util.Locale.ENGLISH), "|");
    host = host.toLowerCase(java.util.Locale.ENGLISH);
    while (t.hasMoreTokens())
      {
        String s = t.nextToken();
        if (s.startsWith("*") ? host.endsWith(s.substring(1))
            : s.endsWith("*") ? host.startsWith(s.substring(0, s.length() - 1)) : host.equals(s))
          return false;
      }
    return true;
  }

  private boolean isSecure()
  {
    return url.getProtocol().equals("https");
  }

  /** again: with a connection that is still open, if there is one */
  private void open(boolean again) throws IOException
  {
    String host = url.getHost();
    if (host == null || host.length() == 0)
      throw new java.net.UnknownHostException("no host in " + url);
    boolean tls = isSecure();
    int usual = tls ? 443 : 80;
    int port = url.getPort() < 0 ? usual : url.getPort();
    String kind = tls ? "https" : "http";
    String proxyHost = property(kind + ".proxyHost");
    proxy = proxyHost != null && useProxy(host);
    int proxyPort = usual;
    if (proxy)
      {
        String s = property(kind + ".proxyPort");
        try
          {
            if (s != null)
              proxyPort = Integer.parseInt(s.trim());
          }
        catch (NumberFormatException e)
          {
            // the usual one
          }
      }
    reused = false;
    replies = null;
    if (! tls)
      socket = proxy ? new Socket(proxyHost, proxyPort) : new Socket(host, port);
    else
      {
        if (secure == null)
          secure = Secure.getDefault();
        Idle idle = again && canRepeat() ? Idle.take(host, port, secure) : null;
        if (idle != null)
          {
            reused = true;
            socket = idle.socket;
            replies = idle.in;
            secure.use(socket);
          }
        else
          socket = secure.open(host, port, proxy ? proxyHost : null, proxyPort);
      }
    socketOut = socket.getOutputStream();
  }

  private boolean canRepeat()
  {
    return method.equals("GET") || method.equals("HEAD");
  }

  /** The reply is complete */
  private void release()
  {
    Socket s = socket;
    if (s == null || ! keep)
      {
        disconnect();
        return;
      }
    socket = null;
    int port = url.getPort() < 0 ? 443 : url.getPort();
    int seconds = 30;
    String field = field("Keep-Alive");
    int i = field == null ? -1 : field.toLowerCase(java.util.Locale.ENGLISH).indexOf("timeout=");
    if (i >= 0)
      {
        int end = i += 8;
        while (end < field.length() && end < i + 5 && Character.isDigit(field.charAt(end)))
          end++;
        if (end > i)
          seconds = Math.min(seconds, Integer.parseInt(field.substring(i, end)) - 1);
      }
    new Idle(url.getHost(), port, secure, s, replies, seconds).put();
  }

  public void disconnect()
  {
    Socket s = socket;
    socket = null;
    try
      {
        if (s != null)
          s.close();
      }
    catch (IOException e)
      {
        // it is gone anyway
      }
  }

  public boolean usingProxy()
  {
    return proxy;
  }

  private static void header(StringBuffer b, String key, String value)
  {
    b.append(key).append(": ").append(value).append("\r\n");
  }

  private void sendRequest() throws IOException
  {
    StringBuffer b = new StringBuffer(256);
    String file = url.getFile();
    if (file == null || ! file.startsWith("/"))
      file = "/" + (file == null ? "" : file);
    String host = url.getHost();
    boolean tls = isSecure();
    if (url.getPort() >= 0 && url.getPort() != (tls ? 443 : 80))
      host += ":" + url.getPort();
    b.append(method).append(' ');
    if (proxy && ! tls)
      b.append("http://").append(host);
    b.append(file).append(" HTTP/1.1\r\n");

    if (findKey("User-Agent") == null)
      {
        String agent = property("http.agent");
        String version = "Java/" + property("java.version");
        header(b, "User-Agent", agent == null ? version : agent + " " + version);
      }
    if (findKey("Host") == null)
      header(b, "Host", host);
    if (findKey("Accept") == null)
      header(b, "Accept", "text/html, image/gif, image/jpeg, *; q=.2, */*; q=.2");
    if (ifModifiedSince != 0 && findKey("If-Modified-Since") == null)
      header(b, "If-Modified-Since", HttpDate.format(ifModifiedSince));
    for (java.util.Iterator i = request.entrySet().iterator(); i.hasNext();)
      {
        Map.Entry e = (Map.Entry) i.next();
        String key = (String) e.getKey();
        // these two are ours
        if (key.equalsIgnoreCase("Connection") || key.equalsIgnoreCase("Content-Length"))
          continue;
        List values = (List) e.getValue();
        for (int j = 0; j < values.size(); j++)
          header(b, key, String.valueOf(values.get(j)));
      }
    if (content != null)
      {
        if (findKey("Content-Type") == null)
          header(b, "Content-Type", "application/x-www-form-urlencoded");
        header(b, "Content-Length", String.valueOf(content.size()));
      }
    String wish = findKey("Connection") == null ? null : getRequestProperty("Connection");
    keep = tls && ! "close".equalsIgnoreCase(wish) && ! "false".equals(property("http.keepAlive"));
    header(b, "Connection", keep ? "keep-alive" : "close");
    b.append("\r\n");

    // In one piece if it is short: that saves a packet
    byte[] head = b.toString().getBytes("ISO-8859-1");
    if (content != null && content.size() <= 1024)
      {
        ByteArrayOutputStream all = new ByteArrayOutputStream(head.length + content.size());
        all.write(head, 0, head.length);
        content.writeTo(all);
        all.writeTo(socketOut);
      }
    else
      {
        socketOut.write(head);
        if (content != null)
          content.writeTo(socketOut);
      }
    socketOut.flush();
  }

  // --- the reply ---

  /** A line without its end, null at the end of the stream */
  static String readLine(InputStream in) throws IOException
  {
    StringBuffer b = new StringBuffer(80);
    int c;
    while ((c = in.read()) != '\n')
      {
        if (c < 0)
          {
            if (b.length() == 0)
              return null;
            break;
          }
        if (b.length() >= MAX_LINE)
          throw new IOException("Line too long in the reply of the server");
        b.append((char) c);
      }
    int n = b.length();
    if (n > 0 && b.charAt(n - 1) == '\r')
      b.setLength(n - 1);
    return b.toString();
  }

  /** The lines "key: value" up to the empty one */
  static void readHeaders(InputStream in, List list) throws IOException
  {
    String line;
    while ((line = readLine(in)) != null && line.length() > 0)
      {
        char first = line.charAt(0);
        if (first == ' ' || first == '\t')
          {
            // goes on with the last value
            int last = list.size() - 1;
            if (last > 0)
              list.set(last, list.get(last) + " " + line.trim());
            continue;
          }
        int colon = line.indexOf(':');
        if (colon <= 0)
          continue;
        list.add(line.substring(0, colon).trim());
        list.add(line.substring(colon + 1).trim());
      }
  }

  private void readReply() throws IOException
  {
    if (replies == null)
      replies = new BufferedInputStream(socket.getInputStream(), 2048);
    InputStream s = replies;
    String line;
    // "100 Continue" and others may come before the real one
    do
      {
        reply = new ArrayList();
        line = readLine(s);
        if (line == null)
          throw new SocketException("Unexpected end of file from server");
        reused = false;
        if (! line.startsWith("HTTP/"))
          throw new IOException("Invalid Http response");
        reply.add(null);
        reply.add(line);
        int space = line.indexOf(' ');
        try
          {
            String rest = line.substring(space + 1).trim();
            int end = rest.indexOf(' ');
            responseCode = Integer.parseInt(end < 0 ? rest : rest.substring(0, end));
            responseMessage = end < 0 ? null : rest.substring(end + 1).trim();
          }
        catch (NumberFormatException e)
          {
            throw new IOException("Invalid Http response");
          }
        readHeaders(s, reply);
      }
    while (responseCode >= 100 && responseCode < 200);

    String connection = field("Connection");
    if (! ((String) reply.get(1)).startsWith("HTTP/1.1")
        || connection != null && connection.toLowerCase(java.util.Locale.ENGLISH).indexOf("close") >= 0)
      keep = false;
    String encoding = field("Transfer-Encoding");
    String length = field("Content-Length");
    long n = -1;
    if (method.equals("HEAD") || responseCode == 204 || responseCode == 304)
      n = 0;
    else if (encoding != null && ! encoding.equalsIgnoreCase("identity"))
      n = -2;
    else if (length != null)
      try
        {
          n = Long.parseLong(length.trim());
        }
      catch (NumberFormatException e)
        {
          // up to the end of the connection
        }
    if (n == 0)
      {
        release();
        in = new ByteArrayInputStream(new byte[0]);
      }
    else
      in = new Body(s, n);
  }

  /** The content of a reply */
  private final class Body extends InputStream
  {
    private final InputStream from;
    private final boolean chunked;
    /** Bytes left (of the chunk), -1: up to the end of the connection */
    private long left;
    private boolean first = true;
    private boolean end;
    private boolean closed;

    /** length -2: in chunks, -1: unknown */
    Body(InputStream from, long length)
    {
      this.from = from;
      chunked = length == -2;
      left = chunked ? 0 : length;
    }

    private void nextChunk() throws IOException
    {
      if (! first)
        readLine(from);     // the end of the last one
      first = false;
      String line = readLine(from);
      if (line == null)
        throw new IOException("Premature EOF");
      int semicolon = line.indexOf(';');
      try
        {
          left = Long.parseLong((semicolon < 0 ? line : line.substring(0, semicolon)).trim(), 16);
        }
      catch (NumberFormatException e)
        {
          throw new IOException("Bad chunk size: " + line);
        }
      if (left < 0)
        throw new IOException("Bad chunk size: " + line);
      if (left == 0)
        {
          readHeaders(from, new ArrayList());
          end = true;
          release();
        }
    }

    public int read() throws IOException
    {
      byte[] b = new byte[1];
      return read(b, 0, 1) < 0 ? -1 : b[0] & 0xff;
    }

    public int read(byte[] b, int offset, int length) throws IOException
    {
      if (closed)
        throw new IOException("stream is closed");
      if (length == 0)
        return 0;
      if (! end && chunked && left == 0)
        nextChunk();
      if (end)
        return -1;
      if (left >= 0 && length > left)
        length = (int) left;
      int n = from.read(b, offset, length);
      if (n < 0)
        {
          end = true;
          disconnect();
          if (left > 0)
            throw new IOException("Premature EOF");
          return -1;
        }
      if (left >= 0)
        {
          left -= n;
          if (left == 0 && ! chunked)
            {
              end = true;
              release();
            }
        }
      return n;
    }

    public int available() throws IOException
    {
      if (closed)
        throw new IOException("stream is closed");
      if (end)
        return 0;
      int n = from.available();
      return left >= 0 && n > left ? (int) left : n;
    }

    public void close()
    {
      if (! end && keep && (chunked || left <= 4096))
        // A short rest is read, for the next request
        try
          {
            byte[] b = new byte[512];
            for (int i = 0; i < 8 && read(b, 0, b.length) >= 0; i++)
              ;
          }
        catch (IOException e)
          {
            // then without
          }
      closed = true;
      if (! end)
        {
          end = true;
          disconnect();
        }
    }
  }

  /** Sends the request, if not done yet, and follows redirections */
  private void getReply() throws IOException
  {
    if (in != null)
      return;
    if (failure != null)
      {
        IOException e = new IOException(failure.getMessage());
        e.initCause(failure);
        throw e;
      }
    try
      {
        connect();
        for (int i = 0; ; i++)
          {
            ask();
            URL next = instanceFollowRedirects ? redirection() : null;
            if (next == null)
              return;
            if (i == MAX_REDIRECTS)
              throw new ProtocolException("Server redirected too many times (" + MAX_REDIRECTS + ")");
            in.close();
            disconnect();
            in = null;
            url = next;
            // As all browsers do, and unlike what RFC 1945 says
            if (method.equals("POST") && responseCode != 307 && responseCode != 308)
              {
                method = "GET";
                content = null;
              }
            responseCode = -1;
            open(true);
          }
      }
    catch (IOException e)
      {
        disconnect();
        in = null;
        failure = e;
        throw e;
      }
  }

  private void ask() throws IOException
  {
    if (reused && ! canRepeat())
      {
        // connect() came before the program wrote something
        disconnect();
        open(false);
      }
    try
      {
        sendRequest();
        readReply();
        return;
      }
    catch (IOException e)
      {
        if (! reused)
          throw e;
        // The server did not wait any longer for this second request
      }
    disconnect();
    open(false);
    sendRequest();
    readReply();
  }

  /** Where to look instead, or null */
  private URL redirection()
  {
    if (responseCode < 300 || responseCode > 308 || responseCode == 304 || responseCode == 305 || responseCode == 306
        || responseCode == 300 && field("Location") == null)
      return null;
    // the program has to decide whether to send its data to somebody else
    if (responseCode >= 307 && ! method.equals("GET") && ! method.equals("HEAD"))
      return null;
    String location = field("Location");
    if (location == null)
      return null;
    try
      {
        URL next = new URL(url, location);
        String protocol = next.getProtocol();
        return protocol.equals("https") || protocol.equals("http") && ! isSecure() ? next : null;
      }
    catch (java.net.MalformedURLException e)
      {
        // the program gets the reply with the address
        return null;
      }
  }

  public int getResponseCode() throws IOException
  {
    getReply();
    return responseCode;
  }

  public String getResponseMessage() throws IOException
  {
    getReply();
    return responseMessage;
  }

  public InputStream getInputStream() throws IOException
  {
    if (! doInput)
      throw new ProtocolException("Cannot read from URLConnection if doInput=false (call setDoInput(true))");
    getReply();
    if (responseCode == 404 || responseCode == 410)
      throw new FileNotFoundException(url.toString());
    if (responseCode >= 400)
      throw new IOException("Server returned HTTP response code: " + responseCode + " for URL: " + url);
    return in;
  }

  public InputStream getErrorStream()
  {
    return in != null && responseCode >= 400 ? in : null;
  }

  /** The last value with this name */
  private String field(String name)
  {
    for (int i = reply.size() - 2; i >= 0; i -= 2)
      {
        String key = (String) reply.get(i);
        if (key == null ? name == null : key.equalsIgnoreCase(name))
          return (String) reply.get(i + 1);
      }
    return null;
  }

  private boolean haveReply()
  {
    try
      {
        getReply();
      }
    catch (IOException e)
      {
        // these methods cannot tell; getInputStream() will
        return false;
      }
    return true;
  }

  public String getHeaderField(String name)
  {
    return haveReply() ? field(name) : null;
  }

  public String getHeaderField(int n)
  {
    return haveReply() && n >= 0 && 2 * n < reply.size() ? (String) reply.get(2 * n + 1) : null;
  }

  public String getHeaderFieldKey(int n)
  {
    return haveReply() && n >= 0 && 2 * n < reply.size() ? (String) reply.get(2 * n) : null;
  }

  public Map getHeaderFields()
  {
    if (! haveReply())
      return Collections.EMPTY_MAP;
    HashMap map = new HashMap();
    for (int i = 0; i < reply.size(); i += 2)
      {
        List values = (List) map.get(reply.get(i));
        if (values == null)
          map.put(reply.get(i), values = new ArrayList());
        values.add(0, reply.get(i + 1));
      }
    return Collections.unmodifiableMap(map);
  }

  public long getHeaderFieldDate(String name, long value)
  {
    String s = getHeaderField(name);
    return s == null ? value : HttpDate.parse(s, value);
  }
}

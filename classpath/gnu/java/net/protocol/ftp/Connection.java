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
package gnu.java.net.protocol.ftp;

import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.FileNotFoundException;
import java.io.FilterInputStream;
import java.io.FilterOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.ProtocolException;
import java.net.Socket;
import java.net.URL;
import java.net.URLConnection;
import java.util.StringTokenizer;

/**
 * A file or a directory of an FTP server. The data comes over a connection
 * that we open (PASV), as nearly all servers and routers want it. Without a
 * name in the URL the user is "anonymous". A directory gives its listing, as
 * the server writes it.
 */
public final class Connection extends URLConnection
{
  private Talk talk;
  private String directory;
  private String file;
  private char type = 'i';
  private String contentType;
  private long length = -1;
  private InputStream in;
  private OutputStream out;

  Connection(URL url)
  {
    super(url);
  }

  // As text (";type=a") a line ends with CR LF on the way and with LF here

  /** The bytes that %xx stand for; unlike URLDecoder with "+" as it is */
  public static String decode(String s) throws IOException
  {
    if (s.indexOf('%') >= 0)
      {
        byte[] b = new byte[s.length()];
        int n = 0;
        for (int i = 0; i < s.length(); i++)
          {
            char c = s.charAt(i);
            int high = c == '%' && i + 2 < s.length() ? Character.digit(s.charAt(i + 1), 16) : -1;
            int low = high >= 0 ? Character.digit(s.charAt(i + 2), 16) : -1;
            if (low >= 0)
              {
                c = (char) (high * 16 + low);
                i += 2;
              }
            b[n++] = (byte) c;
          }
        s = new String(b, 0, n, "ISO-8859-1");
      }
    // Nobody can bring in commands of his own
    if (s.indexOf('\n') >= 0 || s.indexOf('\r') >= 0)
      throw new ProtocolException("Illegal character in URL");
    return s;
  }

  public void connect() throws IOException
  {
    if (connected)
      return;
    String user = url.getUserInfo();
    String password = null;
    if (user == null)
      {
        user = "anonymous";
        password = "java@";
      }
    else
      {
        int i = user.indexOf(':');
        if (i >= 0)
          {
            password = decode(user.substring(i + 1));
            user = user.substring(0, i);
          }
        user = decode(user);
      }

    String path = url.getPath();
    int i = path.toLowerCase().lastIndexOf(";type=");
    if (i >= 0)
      {
        if (i + 6 < path.length())
          type = Character.toLowerCase(path.charAt(i + 6));
        path = path.substring(0, i);
      }
    if (path.startsWith("/"))
      path = path.substring(1);
    i = path.lastIndexOf('/');
    // (%2F at the beginning is the root of the server, the rest begins where
    // the server puts the user)
    directory = i < 0 ? "" : path.substring(0, i);
    file = decode(path.substring(i + 1));

    Talk t = new Talk(url.getHost(), url.getPort() < 0 ? url.getDefaultPort() : url.getPort());
    try
      {
        t.expect(2);
        if (t.send("USER " + user) / 100 == 3)
          t.send("PASS " + (password == null ? "" : password));
        if (t.code / 100 != 2)
          throw new IOException("Invalid username/password: " + t.line);
      }
    catch (IOException e)
      {
        t.close();
        throw e;
      }
    talk = t;
    connected = true;
  }

  private void changeTo(String path) throws IOException
  {
    StringTokenizer parts = new StringTokenizer(path, "/");
    while (parts.hasMoreTokens())
      if (talk.send("CWD " + decode(parts.nextToken())) / 100 != 2)
        throw new FileNotFoundException(url.getPath() + ": " + talk.line);
  }

  public InputStream getInputStream() throws IOException
  {
    if (in != null)
      return in;
    if (out != null)
      throw new IOException("Already opened for output");
    connect();
    try
      {
        changeTo(directory);
        boolean list = type == 'd' || file.length() == 0;
        if (! list)
          {
            talk.send(type == 'a' ? "TYPE A" : "TYPE I");
            // (not all servers know SIZE)
            if (type != 'a' && talk.send("SIZE " + file) == 213)
              try
                {
                  length = Long.parseLong(talk.line.substring(4).trim());
                }
              catch (NumberFormatException e)
                {
                }
          }
        Socket data = talk.data();
        if (! list && talk.send("RETR " + file) / 100 != 1)
          {
            // No file: perhaps a directory
            data.close();
            String answer = talk.line;
            if (talk.send("CWD " + file) / 100 != 2)
              throw new FileNotFoundException(url.getPath() + ": " + answer);
            list = true;
            length = -1;
            data = talk.data();
          }
        if (list)
          {
            talk.send("TYPE A");
            if (talk.send("LIST") / 100 != 1)
              {
                data.close();
                // (some servers say so when there is nothing in it)
                if (talk.code != 450 && talk.code != 550)
                  throw new IOException(talk.line);
              }
          }
        contentType = list ? "text/plain" : guessContentTypeFromName(file);
        in = new Input(new BufferedInputStream(data.getInputStream(), 4096), data, type == 'a' || list);
        if (contentType == null)
          contentType = guessContentTypeFromStream(in);
        return in;
      }
    catch (IOException e)
      {
        talk.close();
        throw e;
      }
  }

  public OutputStream getOutputStream() throws IOException
  {
    if (out != null)
      return out;
    if (in != null)
      throw new IOException("Already opened for input");
    connect();
    try
      {
        if (file.length() == 0)
          throw new IOException("illegal filename for a PUT");
        changeTo(directory);
        talk.send(type == 'a' ? "TYPE A" : "TYPE I");
        Socket data = talk.data();
        if (talk.send("STOR " + file) / 100 != 1)
          {
            data.close();
            throw new IOException(url.getPath() + ": " + talk.line);
          }
        return out = new Output(data.getOutputStream(), data);
      }
    catch (IOException e)
      {
        talk.close();
        throw e;
      }
  }

  // --- What http: has as header: the type and the length ---

  private void open()
  {
    if (in == null && out == null && ! doOutput)
      try
        {
          getInputStream();
        }
      catch (IOException e)
        {
        }
  }

  public String getHeaderField(String name)
  {
    open();
    if (name.equalsIgnoreCase("content-type"))
      return contentType;
    if (name.equalsIgnoreCase("content-length"))
      return length < 0 ? null : Long.toString(length);
    return null;
  }

  public String getHeaderFieldKey(int index)
  {
    open();
    if (contentType == null)
      index++;
    return index == 0 ? "content-type" : index == 1 && length >= 0 ? "content-length" : null;
  }

  public String getHeaderField(int index)
  {
    String key = getHeaderFieldKey(index);
    return key == null ? null : getHeaderField(key);
  }

  // --- The data ---

  private final class Input extends FilterInputStream
  {
    private final Socket data;
    private final boolean text;
    private boolean end;
    private int next = -1;

    Input(InputStream in, Socket data, boolean text)
    {
      super(in);
      this.data = data;
      this.text = text;
    }

    public int read() throws IOException
    {
      int b = next >= 0 ? next : in.read();
      next = -1;
      if (text && b == '\r' && (next = in.read()) == '\n')
        {
          b = next;
          next = -1;
        }
      if (b < 0)
        end = true;
      return b;
    }

    public boolean markSupported()
    {
      return ! text && in.markSupported();
    }

    public int read(byte[] b, int offset, int count) throws IOException
    {
      if (text)
        {
          int c = count > 0 ? read() : -1;
          if (c < 0)
            return count > 0 ? -1 : 0;
          int have = 0;
          do
            b[offset + have++] = (byte) c;
          while (have < count && in.available() > 0 && (c = read()) >= 0);
          return have;
        }
      int n = in.read(b, offset, count);
      if (n < 0)
        end = true;
      return n;
    }

    public void close() throws IOException
    {
      data.close();
      // Whoever stops early need not wait for the answer
      if (end)
        talk.quit();
      talk.close();
    }
  }

  private final class Output extends FilterOutputStream
  {
    private final Socket data;
    private boolean closed;
    private int last;

    Output(OutputStream out, Socket data)
    {
      super(new BufferedOutputStream(out, 4096));
      this.data = data;
    }

    public void write(int b) throws IOException
    {
      if (type == 'a' && b == '\n' && last != '\r')
        out.write('\r');
      out.write(last = b);
    }

    public void write(byte[] b, int offset, int count) throws IOException
    {
      if (type != 'a')
        out.write(b, offset, count);
      else
        for (int i = 0; i < count; i++)
          write(b[offset + i]);
    }

    public void close() throws IOException
    {
      if (closed)
        return;
      closed = true;
      try
        {
          out.flush();
          data.close();
          // Now the server tells if it has got all (disk full ...)
          if (talk.answer() / 100 != 2)
            throw new IOException(url.getPath() + ": " + talk.line);
          talk.quit();
        }
      finally
        {
          talk.close();
        }
    }
  }
}

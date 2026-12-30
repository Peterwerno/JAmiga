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
package gnu.java.net.protocol.mailto;

import gnu.java.net.protocol.ftp.Talk;
import java.io.IOException;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.URL;
import java.net.URLConnection;
import java.util.StringTokenizer;

/**
 * Sends a mail over SMTP, as in the JDK: what the program writes, headers
 * and text, goes to the server mail.host (a system property, default
 * localhost). The sender is the property user.fromaddr.
 */
final class Connection extends URLConnection
{
  private OutputStream mail;

  Connection(URL url)
  {
    super(url);
  }

  public void connect()
  {
    connected = true;
  }

  public synchronized OutputStream getOutputStream() throws IOException
  {
    if (mail != null)
      return mail;
    connect();
    String to = url.getFile();
    int i = to.indexOf('?');
    if (i >= 0)
      to = to.substring(0, i);
    to = gnu.java.net.protocol.ftp.Connection.decode(to);
    String host = System.getProperty("mail.host", "localhost");
    String name = InetAddress.getLocalHost().getHostName();
    String from = System.getProperty("user.fromaddr");
    if (from == null)
      from = System.getProperty("user.name") + "@" + System.getProperty("mail.host", name);
    Talk talk = new Talk(host, 25);
    try
      {
        talk.expect(2);
        talk.send("HELO " + name, 2);
        talk.send("MAIL FROM:<" + from + ">", 2);
        for (StringTokenizer t = new StringTokenizer(to, ","); t.hasMoreTokens(); )
          talk.send("RCPT TO:<" + t.nextToken().trim() + ">", 2);
        talk.send("DATA", 3);
      }
    catch (IOException e)
      {
        talk.close();
        throw e;
      }
    return mail = new Text(talk);
  }

  /** Lines end with CR LF, and a dot at their beginning is written twice */
  private static final class Text extends OutputStream
  {
    private final Talk talk;
    private final byte[] buffer = new byte[1024];
    private int count;
    private int last = '\n';
    private boolean closed;

    Text(Talk talk)
    {
      this.talk = talk;
    }

    private void put(int b) throws IOException
    {
      if (count == buffer.length)
        flush();
      buffer[count++] = (byte) b;
    }

    public synchronized void write(int b) throws IOException
    {
      if (closed)
        throw new IOException("closed");
      b &= 255;
      if (b == '\n' && last != '\r')
        put('\r');
      if (b == '.' && last == '\n')
        put('.');
      put(b);
      last = b;
    }

    public synchronized void write(byte[] b, int offset, int count) throws IOException
    {
      for (int i = 0; i < count; i++)
        write(b[offset + i]);
    }

    public synchronized void flush() throws IOException
    {
      if (count > 0)
        talk.getOutputStream().write(buffer, 0, count);
      count = 0;
    }

    public synchronized void close() throws IOException
    {
      if (closed)
        return;
      try
        {
          if (last != '\n')
            write('\n');
          closed = true;
          flush();
          talk.send(".", 2);
          talk.quit();
        }
      finally
        {
          closed = true;
          talk.close();
        }
    }
  }
}

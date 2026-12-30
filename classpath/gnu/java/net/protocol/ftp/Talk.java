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
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.ProtocolException;
import java.net.Socket;

/** The lines that go to a server for FTP or SMTP, and its answers */
public final class Talk
{
  private final Socket socket;
  private final InputStream in;
  private final OutputStream out;

  /** The last answer: its number and its (last) line */
  public int code;
  public String line;

  public Talk(String host, int port) throws IOException
  {
    socket = new Socket(host, port);
    in = new BufferedInputStream(socket.getInputStream(), 512);
    out = socket.getOutputStream();
  }

  /** Sends a line and reads the answer */
  public int send(String text) throws IOException
  {
    out.write((text + "\r\n").getBytes("ISO-8859-1"));
    return answer();
  }

  /** An answer has one line, or several with "-" behind the number */
  public int answer() throws IOException
  {
    String first = null;
    do
      {
        StringBuffer b = new StringBuffer();
        int c;
        while ((c = in.read()) != '\n')
          {
            if (c < 0)
              throw new EOFException("Connection closed by the server");
            if (c != '\r')
              b.append((char) c);
          }
        line = b.toString();
        if (first == null)
          {
            if (line.length() < 3 || ! isNumber(line))
              throw new ProtocolException(line);
            first = line.substring(0, 3);
            if (line.length() == 3 || line.charAt(3) != '-')
              break;
          }
      }
    while (! (line.startsWith(first) && (line.length() == 3 || line.charAt(3) == ' ')));
    return code = Integer.parseInt(first);
  }

  private static boolean isNumber(String s)
  {
    for (int i = 0; i < 3; i++)
      if (s.charAt(i) < '0' || s.charAt(i) > '9')
        return false;
    return true;
  }

  /** Reads an answer that must be of this kind (its first digit) */
  public void expect(int kind) throws IOException
  {
    if (answer() / 100 != kind)
      throw new IOException(line);
  }

  /** Sends a line; the answer must be of this kind */
  public void send(String text, int kind) throws IOException
  {
    if (send(text) / 100 != kind)
      throw new IOException(line);
  }

  /**
   * FTP: a connection for data. The server says the port; its address is
   * the one that we already have (some servers tell one of their own net).
   */
  Socket data() throws IOException
  {
    if (send("PASV") != 227)
      throw new IOException(line);
    // 227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)
    int[] n = new int[6];
    int have = 0;
    for (int i = 3; i < line.length() && have < 6; i++)
      if (Character.isDigit(line.charAt(i)))
        {
          int v = 0;
          for (; i < line.length() && Character.isDigit(line.charAt(i)); i++)
            v = v * 10 + line.charAt(i) - '0';
          n[have++] = v;
        }
    if (have < 6)
      throw new ProtocolException(line);
    return new Socket(socket.getInetAddress(), (n[4] << 8 | n[5]) & 0xFFFF);
  }

  /** For what is not a line */
  public OutputStream getOutputStream()
  {
    return out;
  }

  /** Says good bye. Errors do not matter any more */
  public void quit()
  {
    try
      {
        out.write("QUIT\r\n".getBytes("ISO-8859-1"));
      }
    catch (IOException e)
      {
      }
  }

  public void close()
  {
    try
      {
        socket.close();
      }
    catch (IOException e)
      {
      }
  }
}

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

import java.io.IOException;
import java.io.InputStream;
import java.net.Socket;
import java.util.ArrayList;

/** A connection that waits for the next request to the same server */
final class Idle
{
  /** Each takes about 40 KB */
  private static final int MOST = 3;
  /** The oldest first */
  private static final ArrayList waiting = new ArrayList();

  final Socket socket;
  final InputStream in;
  private final String host;
  private final int port;
  private final Secure secure;
  private final long start = System.currentTimeMillis();
  private final int seconds;

  Idle(String host, int port, Secure secure, Socket socket, InputStream in, int seconds)
  {
    this.host = host;
    this.port = port;
    this.secure = secure;
    this.socket = socket;
    this.in = in;
    this.seconds = seconds;
  }

  private boolean isOld()
  {
    long age = System.currentTimeMillis() - start;
    return age < 0 || age > seconds * 1000L;
  }

  private void close()
  {
    try
      {
        socket.close();
      }
    catch (IOException e)
      {
        // it is gone anyway
      }
  }

  void put()
  {
    Idle old = null;
    synchronized (waiting)
      {
        waiting.add(this);
        if (waiting.size() > MOST)
          old = (Idle) waiting.remove(0);
      }
    if (old != null)
      old.close();
  }

  /** The latest one for this server, or null */
  static Idle take(String host, int port, Secure secure)
  {
    ArrayList old = new ArrayList();
    Idle found = null;
    synchronized (waiting)
      {
        for (int i = waiting.size() - 1; i >= 0; i--)
          {
            Idle c = (Idle) waiting.get(i);
            if (c.isOld())
              old.add(c);
            else if (found == null && c.port == port && c.host.equalsIgnoreCase(host) && secure.isLike(c.secure))
              found = c;
            else
              continue;
            waiting.remove(i);
          }
      }
    for (int i = 0; i < old.size(); i++)
      ((Idle) old.get(i)).close();
    return found;
  }
}

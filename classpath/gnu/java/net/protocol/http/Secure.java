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
import java.net.Socket;

/** Makes the connections for "https:", see gnu.java.net.protocol.https.Opener */
public abstract class Secure
{
  /** A connection to host, which was checked. proxyHost: go this way, or null */
  protected abstract Socket open(String host, int port, String proxyHost, int proxyPort) throws IOException;

  /** This one, which was open already, is used once more */
  protected abstract void use(Socket socket);

  /** If a connection of the other one is as good */
  protected abstract boolean isLike(Secure other);

  /** For a redirection from http: extra.zip is only opened when it is needed */
  static Secure getDefault() throws IOException
  {
    try
      {
        return (Secure) Class.forName("gnu.java.net.protocol.https.Opener").newInstance();
      }
    catch (Exception e)
      {
        throw new IOException("No https: " + e);
      }
  }
}

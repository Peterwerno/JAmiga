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

import java.net.URL;
import java.net.URLConnection;
import java.net.URLStreamHandler;

/** URLs with "mailto:". All behind it is the file of the URL */
public final class Handler extends URLStreamHandler
{
  protected void parseURL(URL url, String spec, int start, int end)
  {
    String address = start < end ? spec.substring(start, end) : "";
    if (address.trim().length() == 0)
      throw new gnu.java.net.URLParseError("No email address");
    setURL(url, url.getProtocol(), "", url.getPort(), "", null, address, null, null);
  }

  protected String toExternalForm(URL url)
  {
    return url.getProtocol() + ":" + url.getFile() + (url.getRef() == null ? "" : "#" + url.getRef());
  }

  protected URLConnection openConnection(URL url)
  {
    return new Connection(url);
  }
}

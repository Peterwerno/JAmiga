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

package gnu.java.net.protocol.jres;

import java.io.ByteArrayInputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import java.net.URLConnection;
import java.net.URLStreamHandler;

import org.jamiga.io.Resources;

/** "jres:/name" URLs: resources on JAmiga's class path */
public class Handler extends URLStreamHandler
{
  protected URLConnection openConnection(URL url) throws IOException
  {
    return new Connection(url);
  }

  private static final class Connection extends URLConnection
  {
    private byte[] data;

    Connection(URL url)
    {
      super(url);
    }

    public void connect() throws IOException
    {
      if (data != null)
        return;
      data = Resources.read(url.getFile());
      if (data == null)
        throw new FileNotFoundException(url.toString());
      connected = true;
    }

    public InputStream getInputStream() throws IOException
    {
      connect();
      return new ByteArrayInputStream(data);
    }

    public int getContentLength()
    {
      try
        {
          connect();
        }
      catch (IOException e)
        {
          return -1;
        }
      return data.length;
    }
  }
}

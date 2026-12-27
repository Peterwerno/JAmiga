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

package gnu.java.net.content.image;

import java.awt.Toolkit;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.ContentHandler;
import java.net.URLConnection;

/**
 * What URL.getContent() returns for a picture: its ImageProducer, for
 * Toolkit.createImage(). Loaded by name, see URLConnection.
 */
public class gif extends ContentHandler
{
  public Object getContent(URLConnection connection) throws IOException
  {
    InputStream in = connection.getInputStream();
    ByteArrayOutputStream data = new ByteArrayOutputStream();
    byte[] buffer = new byte[4096];
    try
      {
        for (int n; (n = in.read(buffer)) > 0;)
          data.write(buffer, 0, n);
      }
    finally
      {
        in.close();
      }
    return Toolkit.getDefaultToolkit().createImage(data.toByteArray()).getSource();
  }
}

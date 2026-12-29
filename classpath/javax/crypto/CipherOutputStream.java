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

package javax.crypto;

import java.io.FilterOutputStream;
import java.io.IOException;
import java.io.OutputStream;

/** Writes through a cipher. Only close() writes the last block. */
public class CipherOutputStream extends FilterOutputStream
{
  private final Cipher cipher;
  private boolean closed;

  public CipherOutputStream(OutputStream out, Cipher cipher)
  {
    super(out);
    this.cipher = cipher;
  }

  protected CipherOutputStream(OutputStream out)
  {
    this(out, new NullCipher());
  }

  public void write(int b) throws IOException
  {
    write(new byte[] { (byte) b }, 0, 1);
  }

  public void write(byte[] b) throws IOException
  {
    write(b, 0, b.length);
  }

  public void write(byte[] b, int offset, int length) throws IOException
  {
    byte[] c = cipher.update(b, offset, length);
    if (c != null)
      out.write(c, 0, c.length);
  }

  public void flush() throws IOException
  {
    out.flush();
  }

  public void close() throws IOException
  {
    if (closed)
      return;
    closed = true;
    byte[] c = null;
    try
      {
        c = cipher.doFinal();
      }
    catch (IllegalBlockSizeException e)
      {
        // as with the JDK
      }
    catch (BadPaddingException e)
      {
        // as with the JDK
      }
    try
      {
        if (c != null)
          out.write(c, 0, c.length);
        out.flush();
      }
    finally
      {
        out.close();
      }
  }
}

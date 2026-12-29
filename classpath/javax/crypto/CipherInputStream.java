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

import java.io.FilterInputStream;
import java.io.IOException;
import java.io.InputStream;

/** Reads through a cipher */
public class CipherInputStream extends FilterInputStream
{
  private final Cipher cipher;
  private final byte[] input = new byte[512];
  private byte[] output;
  private int start;
  private int end;
  private boolean done;

  public CipherInputStream(InputStream in, Cipher cipher)
  {
    super(in);
    this.cipher = cipher;
  }

  protected CipherInputStream(InputStream in)
  {
    this(in, new NullCipher());
  }

  /** Gets at least one byte, or returns false at the end */
  private boolean more() throws IOException
  {
    while (start == end)
      {
        if (done)
          return false;
        int n = in.read(input);
        if (n < 0)
          {
            done = true;
            try
              {
                output = cipher.doFinal();
              }
            catch (IllegalBlockSizeException e)
              {
                throw new IOException(e.toString());
              }
            catch (BadPaddingException e)
              {
                throw new IOException(e.toString());
              }
          }
        else
          output = n == 0 ? null : cipher.update(input, 0, n);
        start = 0;
        end = output == null ? 0 : output.length;
      }
    return true;
  }

  public int read() throws IOException
  {
    return more() ? output[start++] & 255 : -1;
  }

  public int read(byte[] b) throws IOException
  {
    return read(b, 0, b.length);
  }

  public int read(byte[] b, int offset, int length) throws IOException
  {
    if (length <= 0)
      return 0;
    if (! more())
      return -1;
    int n = Math.min(length, end - start);
    if (b != null)
      System.arraycopy(output, start, b, offset, n);
    start += n;
    return n;
  }

  /** Only what is there already */
  public long skip(long n) throws IOException
  {
    int k = (int) Math.max(0, Math.min(n, end - start));
    start += k;
    return k;
  }

  public int available() throws IOException
  {
    return end - start;
  }

  public void close() throws IOException
  {
    in.close();
    if (! done)
      {
        // so that the cipher can be used again
        done = true;
        try
          {
            cipher.doFinal();
          }
        catch (IllegalBlockSizeException e)
          {
            // not all was read
          }
        catch (BadPaddingException e)
          {
            // not all was read
          }
      }
    start = end = 0;
  }

  public boolean markSupported()
  {
    return false;
  }
}

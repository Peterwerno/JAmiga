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

package javax.sound.sampled;

import java.io.IOException;
import java.io.InputStream;

/** Samples with their format. Only whole frames are read */
public class AudioInputStream extends InputStream
{
  protected AudioFormat format;
  protected long frameLength;
  protected int frameSize;
  protected long framePos;

  private final InputStream input;
  private long marked;

  public AudioInputStream(InputStream input, AudioFormat format, long length)
  {
    this.input = input;
    this.format = format;
    this.frameLength = length;
    this.frameSize = format.getFrameSize();
    if (frameSize <= 0)
      frameSize = 1;
  }

  public AudioInputStream(TargetDataLine line)
  {
    this(new LineInput(line), line.getFormat(), AudioSystem.NOT_SPECIFIED);
  }

  public AudioFormat getFormat()
  {
    return format;
  }

  public long getFrameLength()
  {
    return frameLength;
  }

  public int read() throws IOException
  {
    if (frameSize != 1)
      throw new IOException("cannot read a single byte if frame size > 1");
    if (frameLength >= 0 && framePos >= frameLength)
      return -1;
    int b = input.read();
    if (b >= 0)
      framePos++;
    return b;
  }

  public int read(byte[] b) throws IOException
  {
    return read(b, 0, b.length);
  }

  public int read(byte[] b, int offset, int length) throws IOException
  {
    length -= length % frameSize;
    if (length <= 0)
      return 0;
    if (frameLength >= 0)
      {
        long left = (frameLength - framePos) * frameSize;
        if (left <= 0)
          return -1;
        if (length > left)
          length = (int) left;
      }
    int done = 0;
    do
      {
        int n = input.read(b, offset + done, length - done);
        if (n < 0 || n == 0 && done == 0)
          break;
        done += n;
      }
    while (done % frameSize != 0);
    // (half a frame at the end of a broken file is lost)
    done -= done % frameSize;
    if (done == 0)
      return -1;
    framePos += done / frameSize;
    return done;
  }

  public long skip(long n) throws IOException
  {
    n -= n % frameSize;
    if (frameLength >= 0)
      n = Math.min(n, (frameLength - framePos) * frameSize);
    long done = 0;
    while (done < n)
      {
        long s = input.skip(n - done);
        if (s <= 0)
          {
            // Only whole frames
            if (done % frameSize == 0 || input.read() < 0)
              break;
            s = 1;
          }
        done += s;
      }
    framePos += done / frameSize;
    return done;
  }

  public int available() throws IOException
  {
    int n = input.available();
    if (frameLength >= 0)
      n = (int) Math.min(n, (frameLength - framePos) * frameSize);
    return n - n % frameSize;
  }

  public void close() throws IOException
  {
    input.close();
  }

  public void mark(int limit)
  {
    input.mark(limit);
    marked = framePos;
  }

  public void reset() throws IOException
  {
    input.reset();
    framePos = marked;
  }

  public boolean markSupported()
  {
    return input.markSupported();
  }

  private static class LineInput extends InputStream
  {
    private final TargetDataLine line;

    LineInput(TargetDataLine line)
    {
      this.line = line;
    }

    public int available()
    {
      return line.available();
    }

    public int read() throws IOException
    {
      byte[] b = new byte[1];
      return read(b, 0, 1) < 0 ? -1 : b[0] & 255;
    }

    public int read(byte[] b, int offset, int length) throws IOException
    {
      try
        {
          return line.read(b, offset, length);
        }
      catch (IllegalArgumentException e)
        {
          throw new IOException(e.getMessage());
        }
    }

    public void close()
    {
      line.close();
    }
  }
}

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

package de.jamiga.sound;

import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.LineUnavailableException;
import javax.sound.sampled.SourceDataLine;

/** A sound that a program writes piece by piece */
final class AmigaStream extends AmigaLine implements SourceDataLine
{
  private int bufferSize;

  AmigaStream(AudioFormat format, int bufferSize)
  {
    super(SourceDataLine.class, format);
    this.bufferSize = bufferSize;
  }

  public void open() throws LineUnavailableException
  {
    open(format, bufferSize);
  }

  public void open(AudioFormat f) throws LineUnavailableException
  {
    open(f, -1);
  }

  public void open(AudioFormat f, int size) throws LineUnavailableException
  {
    synchronized (this)
      {
        if (line != 0)
          {
            if (f.matches(format))
              return;
            throw new IllegalStateException("Line is already open with format " + format
                                            + " and bufferSize " + bufferSize);
          }
        // Half a second
        int address = make(f, size <= 0 ? (int) (f.getSampleRate() / 2) : size / Math.max(1, f.getFrameSize()), true);
        int n = Audio.check(Audio.ready(address));
        format = f;
        bufferSize = Audio.space(n) * f.getFrameSize();
        line = n;
        setVolume();
      }
    opened();
  }

  public int write(byte[] data, int offset, int length)
  {
    int frame = format == null ? 1 : format.getFrameSize();
    if (length % frame != 0)
      throw new IllegalArgumentException("illegal request to write non-integral number of frames ("
                                         + length + " bytes, frameSize = " + frame + " bytes)");
    if (length < 0)
      throw new IllegalArgumentException("illegal request to write negative number of bytes ("
                                         + length + ")");
    if (offset < 0 || length > data.length - offset)
      throw new ArrayIndexOutOfBoundsException(offset + length);
    int done = 0;
    synchronized (writing)
      {
        while (done < length)
          {
            int n = line;
            if (n == 0)
              break;
            n = Audio.write(n, data, offset + done, (length - done) / frame);
            // stop(), flush() or close() in another thread
            if (n <= 0)
              break;
            done += n * frame;
          }
      }
    return done;
  }

  public int available()
  {
    int n = line;
    if (n == 0)
      return 0;
    n = Audio.space(n);
    return n < 0 ? 0 : n * format.getFrameSize();
  }

  public int getBufferSize()
  {
    return bufferSize;
  }
}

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

import java.io.IOException;

import java.util.HashMap;

import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.Clip;
import javax.sound.sampled.LineEvent;
import javax.sound.sampled.LineListener;
import javax.sound.sampled.LineUnavailableException;

/**
 * A sound in memory. The samples are kept outside of the Java heap with 8
 * bits, as the hardware plays them: a quarter of the usual size for 44 kHz
 * and 16 bits.
 */
final class AmigaClip extends AmigaLine implements Clip
{
  /** Clips with listeners by number, for the thread that tells the end */
  private static final HashMap watched = new HashMap();
  private static Thread watcher;

  private int length;
  private int loopStart;
  /** The first frame behind the loop */
  private int loopEnd;

  AmigaClip(AudioFormat format)
  {
    super(Clip.class, format);
  }

  public void open() throws LineUnavailableException
  {
    throw new IllegalArgumentException("illegal call to open() in interface Clip");
  }

  public void open(AudioFormat f, byte[] data, int offset, int size) throws LineUnavailableException
  {
    if (offset < 0 || size < 0 || size > data.length - offset)
      throw new ArrayIndexOutOfBoundsException(offset + size);
    synchronized (this)
      {
        checkClosed();
        int address = make(f, size / Math.max(1, f.getFrameSize()), false);
        append(address, data, offset, size / f.getFrameSize());
        ready(address, f, size / f.getFrameSize());
      }
    opened();
  }

  public void open(AudioInputStream in) throws LineUnavailableException, IOException
  {
    synchronized (this)
      {
        checkClosed();
        AudioFormat f = in.getFormat();
        long expected = in.getFrameLength();
        int address = make(f, expected > 0 && expected < 0x1000000 ? (int) expected : 16384, false);
        int frame = f.getFrameSize();
        int frames = 0;
        boolean done = false;
        try
          {
            byte[] buffer = new byte[Math.max(1, 8192 / frame) * frame];
            int n;
            while ((n = in.read(buffer, 0, buffer.length)) > 0)
              {
                append(address, buffer, 0, n / frame);
                frames += n / frame;
              }
            done = true;
          }
        finally
          {
            // (after an error of the file; append() frees it itself)
            if (! done && address != failed)
              Audio.free(Audio.ready(address));
          }
        ready(address, f, frames);
      }
    opened();
  }

  /** The line that append() had to give up */
  private int failed;

  private void append(int address, byte[] data, int offset, int frames) throws LineUnavailableException
  {
    int attempt = 0;
    int n;
    while ((n = Audio.append(address, data, offset, frames)) < 0)
      if (! Audio.makeRoom(n, attempt++))
        {
          failed = address;
          Audio.free(Audio.ready(address));
          Audio.check(n);
        }
  }

  private void checkClosed()
  {
    if (line != 0)
      throw new IllegalStateException("Clip is already open with format " + format
                                      + " and frame lengh of " + length);
  }

  private void ready(int address, AudioFormat f, int frames) throws LineUnavailableException
  {
    int n = Audio.check(Audio.ready(address));
    format = f;
    length = frames;
    loopStart = 0;
    loopEnd = frames;
    line = n;
    setVolume();
    if (hasListeners())
      watch();
  }

  public int getFrameLength()
  {
    return line == 0 ? AudioSystem.NOT_SPECIFIED : length;
  }

  public long getMicrosecondLength()
  {
    return line == 0 ? AudioSystem.NOT_SPECIFIED : micros(length);
  }

  public synchronized void setFramePosition(int frame)
  {
    if (line != 0)
      Audio.setPosition(line, frame < 0 ? 0 : frame > length ? length : frame);
  }

  public void setMicrosecondPosition(long micros)
  {
    if (format != null)
      setFramePosition((int) (micros * (double) format.getSampleRate() / 1000000.0));
  }

  public synchronized void setLoopPoints(int start, int end)
  {
    if (start < 0 || start >= length)
      throw new IllegalArgumentException("illegal value for start: " + start);
    if (end >= length)
      throw new IllegalArgumentException("illegal value for end: " + end);
    if (end == -1)
      end = length - 1;
    if (end < start)
      throw new IllegalArgumentException("End position " + end + "  preceeds start position " + start);
    loopStart = start;
    loopEnd = end + 1;
  }

  public void loop(int count)
  {
    synchronized (this)
      {
        if (line == 0)
          return;
        Audio.loop(line, count < 0 ? -1 : count, loopStart, loopEnd);
      }
    start();
  }

  /** Data that is ready to be played: all */
  public int available()
  {
    return 0;
  }

  public int getBufferSize()
  {
    return format == null ? AudioSystem.NOT_SPECIFIED : length * format.getFrameSize();
  }

  // ----- the end -----

  public void addLineListener(LineListener listener)
  {
    super.addLineListener(listener);
    synchronized (this)
      {
        if (line != 0)
          watch();
      }
  }

  void closed(int number)
  {
    synchronized (watched)
      {
        watched.remove(new Integer(number));
      }
  }

  private void watch()
  {
    synchronized (watched)
      {
        watched.put(new Integer(line), this);
        if (watcher == null)
          {
            watcher = new Watcher();
            watcher.start();
          }
      }
    Audio.watch(line);
  }

  /** Waits for clips that have reached their end */
  private static final class Watcher extends Thread
  {
    Watcher()
    {
      super("Java Sound Event Dispatcher");
      setDaemon(true);
    }

    public void run()
    {
      int n;
      while ((n = Audio.nextEnd()) > 0)
        {
          AmigaClip clip;
          synchronized (watched)
            {
              clip = (AmigaClip) watched.get(new Integer(n));
            }
          if (clip == null)
            continue;
          try
            {
              clip.fire(LineEvent.Type.STOP, clip.getFramePosition());
            }
          catch (Exception e)
            {
              e.printStackTrace();
            }
        }
      synchronized (watched)
        {
          watcher = null;
        }
    }
  }
}

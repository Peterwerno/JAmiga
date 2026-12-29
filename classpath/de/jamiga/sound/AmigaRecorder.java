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
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.Control;
import javax.sound.sampled.LineEvent;
import javax.sound.sampled.LineUnavailableException;
import javax.sound.sampled.TargetDataLine;

/**
 * Records from a sampler at the parallel port. It has 8 bits and one channel;
 * other formats get the same sample more often.
 */
final class AmigaRecorder extends AmigaLine implements TargetDataLine
{
  /** Held by the thread that reads */
  private final Object reading = new Object();
  private int bufferSize;
  private int coding;
  private volatile boolean running;

  AmigaRecorder(AudioFormat format, int bufferSize)
  {
    super(TargetDataLine.class, format);
    this.bufferSize = bufferSize;
  }

  /** Can this be recorded? What is not known does not count */
  static boolean recordable(AudioFormat f)
  {
    AudioFormat.Encoding e = f.getEncoding();
    int bits = f.getSampleSizeInBits();
    int channels = f.getChannels();
    float rate = f.getSampleRate();
    return (e.equals(AudioFormat.Encoding.PCM_SIGNED) || e.equals(AudioFormat.Encoding.PCM_UNSIGNED))
      && (bits == AudioSystem.NOT_SPECIFIED || bits >= 8 && bits <= 32 && bits % 8 == 0)
      && (channels == AudioSystem.NOT_SPECIFIED || channels == 1 || channels == 2)
      && (rate == AudioSystem.NOT_SPECIFIED || rate >= 1000 && rate <= 96000);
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
        int channels = f.getChannels();
        int frame = f.getFrameSize();
        if (! recordable(f) || channels == AudioSystem.NOT_SPECIFIED || frame < channels || frame > 4 * channels
            || f.getSampleRate() == AudioSystem.NOT_SPECIFIED)
          throw new IllegalArgumentException("Line does not support format " + f);
        int rate = Math.round(f.getSampleRate());
        // Half a second, and at least a tenth: a garbage collection must fit in
        int frames = size <= 0 ? rate / 2 : Math.max(rate / 10, size / frame);
        int result = Recorder.open(rate, frames);
        if (result == Recorder.BUSY)
          throw new LineUnavailableException("another program has the parallel port");
        if (result == Audio.NO_DEVICE)
          throw new LineUnavailableException("there is no parallel port for a sampler");
        Audio.check(result);
        int bytes = frame / channels;
        coding = bytes | (f.isBigEndian() ? 0 : bytes - 1) << 8
          | (f.getEncoding().equals(AudioFormat.Encoding.PCM_UNSIGNED) ? 1 << 16 : 0);
        format = f;
        bufferSize = frames * frame;
        line = 1;
      }
    opened();
  }

  public void close()
  {
    int position;
    boolean wasRunning;
    synchronized (this)
      {
        if (line == 0)
          return;
        position = getFramePosition();
        wasRunning = running;
        running = false;
        line = 0;
        // (a thread in read() comes back first)
        Recorder.close();
      }
    if (wasRunning)
      fire(LineEvent.Type.STOP, position);
    fire(LineEvent.Type.CLOSE, position);
  }

  protected void finalize()
  {
    if (line != 0)
      Recorder.close();
    line = 0;
  }

  public void start()
  {
    int position;
    synchronized (this)
      {
        if (line == 0 || running)
          return;
        position = getFramePosition();
        running = true;
        Recorder.start();
      }
    fire(LineEvent.Type.START, position);
  }

  public void stop()
  {
    int position;
    synchronized (this)
      {
        if (line == 0 || ! running)
          return;
        running = false;
        Recorder.stop();
        position = getFramePosition();
      }
    fire(LineEvent.Type.STOP, position);
  }

  /** Nothing to wait for: what was recorded waits for the program */
  public void drain()
  {
  }

  public synchronized void flush()
  {
    if (line == 0)
      return;
    // Ends read() in another thread
    Recorder.stop();
    synchronized (reading)
      {
        Recorder.flush();
        if (running)
          Recorder.start();
      }
  }

  /** Returns early after stop(), flush() or close() */
  public int read(byte[] data, int offset, int length)
  {
    int frame = format == null ? 1 : format.getFrameSize();
    if (length % frame != 0)
      throw new IllegalArgumentException("illegal request to read non-integral number of frames ("
                                         + length + " bytes, frameSize = " + frame + " bytes)");
    if (length < 0)
      throw new IllegalArgumentException("illegal request to read negative number of bytes ("
                                         + length + ")");
    if (offset < 0 || length > data.length - offset)
      throw new ArrayIndexOutOfBoundsException(offset + length);
    int done = 0;
    synchronized (reading)
      {
        while (done < length && line != 0)
          {
            int n = Recorder.read(data, offset + done, (length - done) / frame, format.getChannels(), coding);
            if (n == Audio.STOPPED)
              {
                try
                  {
                    // The VM may be about to end, and a thread ends in a wait
                    Thread.sleep(1);
                  }
                catch (InterruptedException e)
                  {
                    // (for the program, which can wait for it elsewhere)
                    Thread.currentThread().interrupt();
                    break;
                  }
                continue;
              }
            if (n <= 0)
              break;
            done += n * frame;
          }
      }
    return done;
  }

  public int available()
  {
    return line == 0 ? 0 : Math.min(bufferSize, Recorder.available() * format.getFrameSize());
  }

  public int getBufferSize()
  {
    return bufferSize;
  }

  public int getFramePosition()
  {
    return line == 0 ? 0 : Recorder.position();
  }

  public boolean isRunning()
  {
    return running;
  }

  public boolean isActive()
  {
    return running;
  }

  // ----- a sampler has no controls -----

  void setVolume()
  {
  }

  public Control[] getControls()
  {
    return new Control[0];
  }

  public boolean isControlSupported(Control.Type what)
  {
    return false;
  }

  public Control getControl(Control.Type what)
  {
    throw new IllegalArgumentException("Unsupported control type: " + what);
  }
}

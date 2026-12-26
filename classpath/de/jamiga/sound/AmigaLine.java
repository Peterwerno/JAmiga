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

import java.util.ArrayList;

import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.BooleanControl;
import javax.sound.sampled.Control;
import javax.sound.sampled.DataLine;
import javax.sound.sampled.FloatControl;
import javax.sound.sampled.Line;
import javax.sound.sampled.LineEvent;
import javax.sound.sampled.LineListener;
import javax.sound.sampled.LineUnavailableException;

/**
 * What clips and streams have in common. The methods that wait (drain(),
 * write()) do so without the lock of the line, so that others can stop or
 * close it.
 */
abstract class AmigaLine implements DataLine
{
  /** Given to getLine(), and then the one in use */
  AudioFormat format;
  /** The number of the line, 0: closed */
  volatile int line;
  /** Held by a thread that writes into the memory of the line */
  final Object writing = new Object();
  private final Class kind;
  private final ArrayList listeners = new ArrayList(2);
  private final Control[] controls;
  private final Level gain;
  private final Level volume;
  private final Level pan;
  private final Mute mute;

  AmigaLine(Class kind, AudioFormat format)
  {
    this.kind = kind;
    this.format = format;
    gain = new Level(FloatControl.Type.MASTER_GAIN, -80, 6.0206f, 0, "dB", "Minimum", "", "Maximum");
    volume = new Level(FloatControl.Type.VOLUME, 0, 1, 1, "", "Minimum", "", "Maximum");
    // A mono sound has a place, a stereo sound a balance, as in the JDK
    pan = new Level(format != null && format.getChannels() == 1 ? FloatControl.Type.PAN : FloatControl.Type.BALANCE,
                    -1, 1, 0, "", "Left", "Center", "Right");
    mute = new Mute();
    controls = new Control[] { gain, volume, mute, pan };
  }

  // ----- volume -----

  private final class Level extends FloatControl
  {
    Level(FloatControl.Type type, float min, float max, float value, String units, String low, String mid, String high)
    {
      super(type, min, max, (max - min) / 128, -1, value, units, low, mid, high);
    }

    public void setValue(float value)
    {
      super.setValue(value);
      setVolume();
    }

    public void shift(float from, float to, int ms)
    {
      super.shift(from, to, ms);
      setVolume();
    }
  }

  private final class Mute extends BooleanControl
  {
    Mute()
    {
      super(BooleanControl.Type.MUTE, false, "True", "False");
    }

    public void setValue(boolean value)
    {
      super.setValue(value);
      setVolume();
    }
  }

  private static int hardware(double volume)
  {
    int v = (int) (volume * 64 + 0.5);
    return v > 64 ? 64 : v;
  }

  /** The hardware does it, for each side */
  synchronized void setVolume()
  {
    if (line == 0)
      return;
    double v = mute.getValue() ? 0 : volume.getValue();
    float g = gain.getValue();
    if (g != 0)
      v *= g <= -80 ? 0 : Math.pow(10, g / 20);
    float p = pan.getValue();
    Audio.volume(line, hardware(p > 0 ? v * (1 - p) : v), hardware(p < 0 ? v * (1 + p) : v));
  }

  public Control getControl(Control.Type what)
  {
    for (int i = 0; i < controls.length; i++)
      if (is(controls[i], what))
        return controls[i];
    throw new IllegalArgumentException("Unsupported control type: " + what);
  }

  /** Programs ask for PAN or BALANCE before they know the format */
  private boolean is(Control c, Control.Type what)
  {
    return c.getType() == what
      || c == pan && (what == FloatControl.Type.PAN || what == FloatControl.Type.BALANCE);
  }

  public Control[] getControls()
  {
    return (Control[]) controls.clone();
  }

  public boolean isControlSupported(Control.Type what)
  {
    for (int i = 0; i < controls.length; i++)
      if (is(controls[i], what))
        return true;
    return false;
  }

  // ----- open and close -----

  /** Can this be played? What is not known does not count */
  static boolean playable(AudioFormat f)
  {
    AudioFormat.Encoding e = f.getEncoding();
    int bits = f.getSampleSizeInBits();
    boolean pcm = e.equals(AudioFormat.Encoding.PCM_SIGNED) || e.equals(AudioFormat.Encoding.PCM_UNSIGNED);
    if (! pcm && ! e.equals(AudioFormat.Encoding.ULAW) && ! e.equals(AudioFormat.Encoding.ALAW))
      return false;
    if (bits != AudioSystem.NOT_SPECIFIED && (pcm ? bits < 1 || bits > 32 : bits != 8))
      return false;
    int channels = f.getChannels();
    float rate = f.getSampleRate();
    return (channels == AudioSystem.NOT_SPECIFIED || channels > 0 && channels < 256)
      && (rate == AudioSystem.NOT_SPECIFIED || rate >= 100 && rate <= 400000);
  }

  /** Makes the native line. frames: see Audio.open() */
  int make(AudioFormat f, int frames, boolean stream) throws LineUnavailableException
  {
    int channels = f.getChannels();
    if (! playable(f) || channels == AudioSystem.NOT_SPECIFIED || f.getFrameSize() < channels
        || f.getSampleRate() == AudioSystem.NOT_SPECIFIED)
      throw new IllegalArgumentException("Line does not support format " + f);
    AudioFormat.Encoding e = f.getEncoding();
    int size = f.getFrameSize() / channels;
    int coding = e.equals(AudioFormat.Encoding.PCM_SIGNED) ? 0
      : e.equals(AudioFormat.Encoding.PCM_UNSIGNED) ? 1 : e.equals(AudioFormat.Encoding.ULAW) ? 2 : 3;
    int msb = f.isBigEndian() ? 0 : size - 1;
    int result;
    int attempt = 0;
    do
      result = Audio.open(Math.round(f.getSampleRate()), channels, size | msb << 8 | coding << 16, frames,
                          stream ? 1 : 0);
    while (Audio.makeRoom(result, attempt++));
    // An address: only these few numbers are errors
    if (result < 0 && result >= Audio.BAD_FORMAT)
      Audio.check(result);
    return result;
  }

  /** The line is there, and the lock of it was released */
  void opened()
  {
    fire(LineEvent.Type.OPEN, 0);
  }

  public void close()
  {
    int n;
    int position;
    boolean running;
    synchronized (this)
      {
        n = line;
        if (n == 0)
          return;
        position = getFramePosition();
        running = isRunning();
        line = 0;
        Audio.halt(n);
        closed(n);
      }
    synchronized (writing)
      {
        Audio.free(n);
      }
    if (running)
      fire(LineEvent.Type.STOP, position);
    fire(LineEvent.Type.CLOSE, position);
  }

  void closed(int number)
  {
  }

  public boolean isOpen()
  {
    return line != 0;
  }

  /** What still plays goes on to its end */
  protected void finalize()
  {
    int n = line;
    line = 0;
    if (n != 0)
      Audio.detach(n);
  }

  // ----- play -----

  public void start()
  {
    int position;
    synchronized (this)
      {
        if (line == 0 || isRunning())
          return;
        prepare();
        Audio.start(line);
        position = hasListeners() ? getFramePosition() : 0;
      }
    fire(LineEvent.Type.START, position);
  }

  /** Before the line starts */
  void prepare()
  {
  }

  public void stop()
  {
    int position;
    synchronized (this)
      {
        if (line == 0)
          return;
        boolean running = isRunning();
        // Also for write() in another thread, which waits for the start
        Audio.stop(line);
        if (! running)
          return;
        position = hasListeners() ? getFramePosition() : 0;
      }
    fire(LineEvent.Type.STOP, position);
  }

  public void drain()
  {
    int n = line;
    if (n != 0)
      Audio.drain(n);
  }

  public synchronized void flush()
  {
    if (line != 0)
      Audio.flush(line);
  }

  private int state()
  {
    int n = line;
    int state = n == 0 ? 0 : Audio.state(n);
    return state < 0 ? 0 : state;
  }

  public boolean isRunning()
  {
    return (state() & Audio.STARTED) != 0;
  }

  public boolean isActive()
  {
    return (state() & Audio.PLAYING) != 0;
  }

  public int getFramePosition()
  {
    int n = line;
    int position = n == 0 ? 0 : Audio.position(n);
    return position < 0 ? 0 : position;
  }

  public long getLongFramePosition()
  {
    return getFramePosition();
  }

  long micros(int frames)
  {
    if (format == null)
      return 0;
    // Without floating point, if possible: that is slow without an FPU
    float rate = format.getSampleRate();
    int whole = (int) rate;
    return whole == rate ? frames * 1000000L / whole : (long) (frames * 1000000.0 / rate);
  }

  public long getMicrosecondPosition()
  {
    return micros(getFramePosition());
  }

  public AudioFormat getFormat()
  {
    return format;
  }

  public float getLevel()
  {
    return AudioSystem.NOT_SPECIFIED;
  }

  public Line.Info getLineInfo()
  {
    return new DataLine.Info(kind, format);
  }

  // ----- events -----

  boolean hasListeners()
  {
    synchronized (listeners)
      {
        return ! listeners.isEmpty();
      }
  }

  public void addLineListener(LineListener listener)
  {
    synchronized (listeners)
      {
        if (! listeners.contains(listener))
          listeners.add(listener);
      }
  }

  public void removeLineListener(LineListener listener)
  {
    synchronized (listeners)
      {
        listeners.remove(listener);
      }
  }

  /** Never called with the lock of the line */
  void fire(LineEvent.Type type, long position)
  {
    LineListener[] all;
    synchronized (listeners)
      {
        if (listeners.isEmpty())
          return;
        all = (LineListener[]) listeners.toArray(new LineListener[listeners.size()]);
      }
    LineEvent event = new LineEvent(this, type, position);
    for (int i = 0; i < all.length; i++)
      all[i].update(event);
  }
}

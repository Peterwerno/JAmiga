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
import javax.sound.sampled.Clip;
import javax.sound.sampled.Control;
import javax.sound.sampled.DataLine;
import javax.sound.sampled.Line;
import javax.sound.sampled.LineListener;
import javax.sound.sampled.Mixer;
import javax.sound.sampled.SourceDataLine;
import javax.sound.sampled.TargetDataLine;

/** audio.device with its four channels, and a sampler at the parallel port */
public final class AmigaMixer implements Mixer
{
  private static final class Name extends Mixer.Info
  {
    Name()
    {
      super("Amiga Audio", "JAmiga", "audio.device, four channels", "1.0");
    }
  }

  private static AmigaMixer mixer;
  private static final Mixer.Info info = new Name();

  private AmigaMixer()
  {
  }

  public static synchronized AmigaMixer get()
  {
    if (mixer == null)
      mixer = new AmigaMixer();
    return mixer;
  }

  public Mixer.Info getMixerInfo()
  {
    return info;
  }

  /** What the lines can do, as an answer */
  private static Line.Info line(Class kind)
  {
    AudioFormat.Encoding[] e = { AudioFormat.Encoding.PCM_SIGNED, AudioFormat.Encoding.PCM_UNSIGNED };
    AudioFormat[] f = new AudioFormat[14];
    int n = 0;
    for (int channels = 1; channels <= 2; channels++)
      {
        for (int i = 0; i < 2; i++)
          for (int size = 1; size <= 2; size++)
            for (int big = 0; big < size; big++)
              f[n++] = new AudioFormat(e[i], AudioSystem.NOT_SPECIFIED, 8 * size, channels, size * channels,
                                       AudioSystem.NOT_SPECIFIED, big == 1);
        if (kind != TargetDataLine.class)
          f[n++] = new AudioFormat(AudioFormat.Encoding.ULAW, AudioSystem.NOT_SPECIFIED, 8, channels, channels,
                                   AudioSystem.NOT_SPECIFIED, false);
      }
    AudioFormat[] all = new AudioFormat[n];
    System.arraycopy(f, 0, all, 0, n);
    return new DataLine.Info(kind, all, 32, AudioSystem.NOT_SPECIFIED);
  }

  public Line.Info[] getSourceLineInfo()
  {
    return new Line.Info[] { line(SourceDataLine.class), line(Clip.class) };
  }

  public Line.Info[] getSourceLineInfo(Line.Info which)
  {
    if (! isLineSupported(which))
      return new Line.Info[0];
    Class c = which.getLineClass();
    return c == Clip.class || c == SourceDataLine.class ? new Line.Info[] { line(c) } : getSourceLineInfo();
  }

  /** Nobody can tell if there is a sampler, only if there is a port for it */
  public Line.Info[] getTargetLineInfo()
  {
    return Recorder.present() == 0 ? new Line.Info[0] : new Line.Info[] { line(TargetDataLine.class) };
  }

  public Line.Info[] getTargetLineInfo(Line.Info which)
  {
    return which.getLineClass() == TargetDataLine.class && isLineSupported(which) ? getTargetLineInfo()
      : new Line.Info[0];
  }

  /** The format that a line begins with, null: none can be played */
  private static AudioFormat choose(Line.Info which)
  {
    AudioFormat[] f = which instanceof DataLine.Info ? ((DataLine.Info) which).getFormats() : null;
    boolean record = which.getLineClass() == TargetDataLine.class;
    AudioFormat found = null;
    if (f == null || f.length == 0)
      return new AudioFormat(22050, 16, 2, true, true);
    for (int i = f.length - 1; i >= 0; i--)
      {
        if (f[i] == null)
          return new AudioFormat(22050, 16, 2, true, true);
        if ((record ? AmigaRecorder.recordable(f[i]) : AmigaLine.playable(f[i])) && (found == null || f[i].getSampleRate() != AudioSystem.NOT_SPECIFIED
                                         || found.getSampleRate() == AudioSystem.NOT_SPECIFIED))
          found = f[i];
      }
    if (found == null || found.getSampleRate() != AudioSystem.NOT_SPECIFIED
        && found.getChannels() != AudioSystem.NOT_SPECIFIED
        && found.getSampleSizeInBits() != AudioSystem.NOT_SPECIFIED)
      return found;
    float rate = found.getSampleRate() == AudioSystem.NOT_SPECIFIED ? 22050 : found.getSampleRate();
    int channels = found.getChannels() == AudioSystem.NOT_SPECIFIED ? 2 : found.getChannels();
    int bits = found.getSampleSizeInBits() == AudioSystem.NOT_SPECIFIED ? 16 : found.getSampleSizeInBits();
    return new AudioFormat(found.getEncoding(), rate, bits, channels, (bits + 7) / 8 * channels, rate,
                           found.isBigEndian());
  }

  public boolean isLineSupported(Line.Info which)
  {
    Class c = which.getLineClass();
    if (c == TargetDataLine.class)
      return Recorder.present() != 0 && choose(which) != null;
    return c != null && (c.isAssignableFrom(Clip.class) || c.isAssignableFrom(SourceDataLine.class))
      && choose(which) != null;
  }

  public Line getLine(Line.Info which)
  {
    if (! isLineSupported(which))
      throw new IllegalArgumentException("Line unsupported: " + which);
    AudioFormat f = choose(which);
    if (which.getLineClass() == Clip.class)
      return new AmigaClip(f);
    int size = which instanceof DataLine.Info ? ((DataLine.Info) which).getMaxBufferSize() : -1;
    if (which.getLineClass() == TargetDataLine.class)
      return new AmigaRecorder(f, size);
    return new AmigaStream(f, size);
  }

  /** Lines can be opened and started as long as there is memory */
  public int getMaxLines(Line.Info which)
  {
    if (! isLineSupported(which))
      return 0;
    return which.getLineClass() == TargetDataLine.class ? 1 : AudioSystem.NOT_SPECIFIED;
  }

  /** Not known: they would never be freed if the mixer had a list */
  public Line[] getSourceLines()
  {
    return new Line[0];
  }

  public Line[] getTargetLines()
  {
    return new Line[0];
  }

  public boolean isSynchronizationSupported(Line[] lines, boolean sync)
  {
    return false;
  }

  public void synchronize(Line[] lines, boolean sync)
  {
    throw new IllegalArgumentException("Synchronization not supported by this mixer.");
  }

  public void unsynchronize(Line[] lines)
  {
    throw new IllegalArgumentException("Synchronization not supported by this mixer.");
  }

  // ----- the mixer as a line: it is always there -----

  public void open()
  {
  }

  public void close()
  {
  }

  public boolean isOpen()
  {
    return true;
  }

  public Line.Info getLineInfo()
  {
    return new Line.Info(Mixer.class);
  }

  public Control[] getControls()
  {
    return new Control[0];
  }

  public Control getControl(Control.Type what)
  {
    throw new IllegalArgumentException("Unsupported control type: " + what);
  }

  public boolean isControlSupported(Control.Type what)
  {
    return false;
  }

  public void addLineListener(LineListener listener)
  {
  }

  public void removeLineListener(LineListener listener)
  {
  }
}

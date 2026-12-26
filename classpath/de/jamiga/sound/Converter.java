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
import java.io.InputStream;

import java.util.ArrayList;

import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.spi.FormatConversionProvider;

/**
 * Converts between PCM (8 to 32 bits, with and without sign, both byte
 * orders), u-law and A-law, between mono and stereo and between sample rates.
 */
public final class Converter extends FormatConversionProvider
{
  private static final AudioFormat.Encoding SIGNED = AudioFormat.Encoding.PCM_SIGNED;
  private static final AudioFormat.Encoding UNSIGNED = AudioFormat.Encoding.PCM_UNSIGNED;
  private static final AudioFormat.Encoding ULAW = AudioFormat.Encoding.ULAW;
  private static final AudioFormat.Encoding ALAW = AudioFormat.Encoding.ALAW;
  private static final int ANY = AudioSystem.NOT_SPECIFIED;

  private static boolean isPcm(AudioFormat.Encoding e)
  {
    return e.equals(SIGNED) || e.equals(UNSIGNED);
  }

  private static boolean isLaw(AudioFormat.Encoding e)
  {
    return e.equals(ULAW) || e.equals(ALAW);
  }

  private static boolean known(AudioFormat f)
  {
    int channels = f.getChannels();
    int bits = f.getSampleSizeInBits();
    if (channels <= 0 || bits <= 0)
      return false;
    if (isLaw(f.getEncoding()))
      return bits == 8 && f.getFrameSize() == channels;
    return isPcm(f.getEncoding()) && bits <= 32 && f.getFrameSize() == (bits + 7) / 8 * channels;
  }

  public AudioFormat.Encoding[] getSourceEncodings()
  {
    return new AudioFormat.Encoding[] { SIGNED, UNSIGNED, ULAW, ALAW };
  }

  public AudioFormat.Encoding[] getTargetEncodings()
  {
    return getSourceEncodings();
  }

  public AudioFormat.Encoding[] getTargetEncodings(AudioFormat source)
  {
    return known(source) ? getSourceEncodings() : new AudioFormat.Encoding[0];
  }

  public AudioFormat[] getTargetFormats(AudioFormat.Encoding e, AudioFormat source)
  {
    if (! known(source) || ! isPcm(e) && ! isLaw(e))
      return new AudioFormat[0];
    ArrayList result = new ArrayList();
    int channels = source.getChannels();
    if (isLaw(e))
      result.add(new AudioFormat(e, ANY, 8, channels, channels, ANY, false));
    else for (int size = 1; size <= 3; size++)
      for (int big = 0; big < 2 && (size > 1 || big == 0); big++)
        result.add(new AudioFormat(e, ANY, 8 * size, channels, size * channels, ANY, big == 1));
    return (AudioFormat[]) result.toArray(new AudioFormat[result.size()]);
  }

  public boolean isConversionSupported(AudioFormat target, AudioFormat source)
  {
    if (! known(source) || ! known(target))
      return false;
    int a = source.getChannels();
    int b = target.getChannels();
    return a == b || a <= 2 && b <= 2;
  }

  /** The nearest format with that encoding */
  public AudioInputStream getAudioInputStream(AudioFormat.Encoding e, AudioInputStream source)
  {
    AudioFormat f = source.getFormat();
    if (f.getEncoding().equals(e))
      return source;
    if (! isConversionSupported(e, f))
      throw new IllegalArgumentException("Unsupported conversion: " + e + " from " + f);
    int bits = isLaw(e) ? 8 : isLaw(f.getEncoding()) ? 16 : f.getSampleSizeInBits();
    return getAudioInputStream(new AudioFormat(e, f.getSampleRate(), bits, f.getChannels(),
                                               (bits + 7) / 8 * f.getChannels(), f.getFrameRate(),
                                               f.isBigEndian()), source);
  }

  public AudioInputStream getAudioInputStream(AudioFormat target, AudioInputStream source)
  {
    AudioFormat f = source.getFormat();
    if (f.matches(target))
      return source;
    if (! isConversionSupported(target, f))
      throw new IllegalArgumentException("Unsupported conversion: " + target + " from " + f);
    float rate = target.getSampleRate();
    if (rate == ANY)
      {
        rate = f.getSampleRate();
        target = new AudioFormat(target.getEncoding(), rate, target.getSampleSizeInBits(), target.getChannels(),
                                 target.getFrameSize(), rate, target.isBigEndian());
      }
    long frames = source.getFrameLength();
    if (rate != f.getSampleRate() && f.getSampleRate() != ANY && frames != ANY)
      frames = (long) (frames * (double) rate / f.getSampleRate());
    return new AudioInputStream(new Converted(source, target), target, frames);
  }

  // ----- samples: ints with the sign in the upper bit -----

  private static int code(AudioFormat f)
  {
    AudioFormat.Encoding e = f.getEncoding();
    return e.equals(SIGNED) ? 0 : e.equals(UNSIGNED) ? 1 : e.equals(ULAW) ? 2 : 3;
  }

  private static int fromLaw(int b, boolean u)
  {
    int value;
    if (u)
      {
        b = ~b;
        value = (((b & 15) << 3) + 0x84 << (b >> 4 & 7)) - 0x84;
        return (b & 0x80) != 0 ? -value : value;
      }
    b ^= 0x55;
    int segment = b >> 4 & 7;
    value = ((b & 15) << 4) + 8;
    if (segment > 0)
      value = value + 0x100 << segment - 1;
    return (b & 0x80) != 0 ? value : -value;
  }

  private static int toLaw(int sample, boolean u)
  {
    int sign;
    int segment = 7;
    if (u)
      {
        sign = sample < 0 ? 0x80 : 0;
        sample = Math.min(sample < 0 ? -sample : sample, 32635) + 0x84;
        for (int mask = 0x4000; segment > 0 && (sample & mask) == 0; mask >>= 1)
          segment--;
        return ~(sign | segment << 4 | sample >> segment + 3 & 15);
      }
    sign = sample < 0 ? 0 : 0x80;
    if (sample < 0)
      sample = ~sample;
    for (int mask = 0x4000; segment > 0 && (sample & mask) == 0; mask >>= 1)
      segment--;
    return (sign | segment << 4 | sample >> (segment == 0 ? 4 : segment + 3) & 15) ^ 0x55;
  }

  private static final class Converted extends InputStream
  {
    private final AudioInputStream in;
    private final int fromCode;
    private final int fromSize;
    private final int fromChannels;
    private final boolean fromBig;
    private final int toCode;
    private final int toSize;
    private final int toChannels;
    private final boolean toBig;
    /** Other rates: how far one frame goes, and where we are (16 bits behind the point) */
    private int step = 0x10000;
    private int place;
    private byte[] buffer = new byte[0];
    /** Frames in the buffer and the first one that is still needed */
    private int have;
    private int next;
    private boolean end;

    Converted(AudioInputStream in, AudioFormat to)
    {
      AudioFormat from = in.getFormat();
      this.in = in;
      fromCode = code(from);
      fromChannels = from.getChannels();
      fromSize = from.getFrameSize() / fromChannels;
      fromBig = from.isBigEndian();
      toCode = code(to);
      toChannels = to.getChannels();
      toSize = to.getFrameSize() / toChannels;
      toBig = to.isBigEndian();
      if (from.getSampleRate() != ANY && to.getSampleRate() != ANY)
        step = Math.max(1, (int) (from.getSampleRate() * 65536.0 / to.getSampleRate() + 0.5));
    }

    private int load(int frame, int channel)
    {
      int p = (frame * fromChannels + channel) * fromSize;
      if (fromCode >= 2)
        return fromLaw(buffer[p], fromCode == 2) << 16;
      int value = 0;
      for (int i = 0; i < fromSize; i++)
        value = value << 8 | buffer[fromBig ? p + i : p + fromSize - 1 - i] & 255;
      value <<= 32 - 8 * fromSize;
      return fromCode == 1 ? value ^ 0x80000000 : value;
    }

    private void store(byte[] b, int p, int value)
    {
      if (toCode >= 2)
        {
          b[p] = (byte) toLaw(value >> 16, toCode == 2);
          return;
        }
      if (toCode == 1)
        value ^= 0x80000000;
      for (int i = 0; i < toSize; i++, value <<= 8)
        b[toBig ? p + i : p + toSize - 1 - i] = (byte) (value >> 24);
    }

    /** Reads until there are this many frames behind the next one, or the end */
    private void fill(int frames) throws IOException
    {
      int size = fromSize * fromChannels;
      if (have - next >= frames)
        return;
      byte[] to = buffer.length < frames * size ? new byte[frames * size] : buffer;
      System.arraycopy(buffer, next * size, to, 0, (have - next) * size);
      buffer = to;
      have -= next;
      next = 0;
      while (! end && have < frames)
        {
          int n = in.read(buffer, have * size, (frames - have) * size);
          if (n <= 0)
            end = true;
          else
            have += n / size;
        }
    }

    public int read(byte[] b, int offset, int length) throws IOException
    {
      int size = toSize * toChannels;
      int wanted = Math.min(length / size, 2048);
      int done = 0;
      boolean between = step != 0x10000;
      if (wanted == 0)
        return 0;
      // (in pieces: a long way from frame to frame needs much data)
      wanted = Math.max(1, Math.min(wanted, 0x40000000 / step));
      fill((int) ((long) wanted * step + place >> 16) + 2);
      while (done < wanted && next < have)
        {
          for (int c = 0; c < toChannels; c++)
            {
              int value = load(next, c < fromChannels ? c : 0);
              if (fromChannels == 2 && toChannels == 1)
                value = (value >> 1) + (load(next, 1) >> 1);
              if (between && next + 1 < have)
                {
                  int other = load(next + 1, c < fromChannels ? c : 0);
                  if (fromChannels == 2 && toChannels == 1)
                    other = (other >> 1) + (load(next + 1, 1) >> 1);
                  value += ((other >> 16) - (value >> 16)) * (place >> 1) << 1;
                }
              store(b, offset + (done * toChannels + c) * toSize, value);
            }
          done++;
          place += step;
          next += place >>> 16;
          place &= 0xffff;
        }
      // (only at the end)
      if (next > have)
        next = have;
      return done == 0 ? -1 : done * size;
    }

    public int read() throws IOException
    {
      byte[] b = new byte[toSize * toChannels];
      if (b.length != 1)
        throw new IOException("cannot read a single byte if frame size > 1");
      return read(b, 0, 1) < 0 ? -1 : b[0] & 255;
    }

    public int available() throws IOException
    {
      if (step != 0x10000)
        return 0;
      return (in.available() / (fromSize * fromChannels) + have - next) * toSize * toChannels;
    }

    public void close() throws IOException
    {
      in.close();
    }
  }
}

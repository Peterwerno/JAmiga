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

import java.io.BufferedInputStream;
import java.io.ByteArrayInputStream;
import java.io.DataInputStream;
import java.io.EOFException;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;

import java.net.URL;

import javax.sound.sampled.AudioFileFormat;
import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.UnsupportedAudioFileException;
import javax.sound.sampled.spi.AudioFileReader;

/** Reads WAV, AU, AIFF, AIFF-C and the 8SVX of the Amiga */
public final class SoundFileReader extends AudioFileReader
{
  public static final AudioFileFormat.Type SVX = new AudioFileFormat.Type("8SVX", "8svx");

  /** How far the samples may be behind the start, to go back there */
  private static final int HEADER = 16384;

  private static final int FORM = 0x464f524d;
  private static final int RIFF = 0x52494646;

  /** What was found */
  private static final class Sound
  {
    AudioFileFormat.Type type;
    AudioFormat format;
    long frames;
    int bytes;
    /** Where the samples are */
    InputStream data;
  }

  /** With the length of the file, which others may only guess from the header */
  private static final class FileFormat extends AudioFileFormat
  {
    FileFormat(Sound s)
    {
      super(s.type, s.bytes, s.format, (int) s.frames);
    }
  }

  public AudioFileFormat getAudioFileFormat(InputStream in) throws UnsupportedAudioFileException, IOException
  {
    if (in.markSupported())
      in.mark(HEADER);
    try
      {
        return new FileFormat(parse(in));
      }
    finally
      {
        if (in.markSupported())
          in.reset();
      }
  }

  public AudioFileFormat getAudioFileFormat(File file) throws UnsupportedAudioFileException, IOException
  {
    InputStream in = new BufferedInputStream(new FileInputStream(file));
    try
      {
        return new FileFormat(parse(in));
      }
    catch (EOFException e)
      {
        throw unknown("file");
      }
    finally
      {
        in.close();
      }
  }

  public AudioFileFormat getAudioFileFormat(URL url) throws UnsupportedAudioFileException, IOException
  {
    InputStream in = new BufferedInputStream(url.openStream());
    try
      {
        return new FileFormat(parse(in));
      }
    catch (EOFException e)
      {
        throw unknown("URL");
      }
    finally
      {
        in.close();
      }
  }

  public AudioInputStream getAudioInputStream(InputStream in) throws UnsupportedAudioFileException, IOException
  {
    if (in.markSupported())
      in.mark(HEADER);
    try
      {
        return stream(parse(in));
      }
    catch (UnsupportedAudioFileException e)
      {
        // For the next one who tries it
        if (in.markSupported())
          in.reset();
        throw e;
      }
  }

  public AudioInputStream getAudioInputStream(File file) throws UnsupportedAudioFileException, IOException
  {
    return open(new FileInputStream(file), "file");
  }

  public AudioInputStream getAudioInputStream(URL url) throws UnsupportedAudioFileException, IOException
  {
    return open(url.openStream(), "URL");
  }

  private static AudioInputStream open(InputStream file, String what)
    throws UnsupportedAudioFileException, IOException
  {
    InputStream in = new BufferedInputStream(file);
    AudioInputStream result = null;
    try
      {
        result = stream(parse(in));
        return result;
      }
    catch (EOFException e)
      {
        throw unknown(what);
      }
    finally
      {
        if (result == null)
          in.close();
      }
  }

  private static AudioInputStream stream(Sound s)
  {
    return new AudioInputStream(s.data, s.format, s.frames);
  }

  private static UnsupportedAudioFileException unknown(String what)
  {
    return new UnsupportedAudioFileException("could not get audio input stream from input " + what);
  }

  private static Sound parse(InputStream in) throws UnsupportedAudioFileException, IOException
  {
    DataInputStream d = new DataInputStream(in);
    int id = d.readInt();
    Sound s = new Sound();
    s.data = in;
    if (id == RIFF)
      wave(d, s);
    else if (id == 0x2e736e64) // .snd
      au(d, s);
    else if (id == FORM)
      {
        s.bytes = d.readInt() + 8;
        int type = d.readInt();
        if (type == 0x41494646 || type == 0x41494643) // AIFF, AIFC
          aiff(d, s, type == 0x41494643);
        else if (type == 0x38535658) // 8SVX
          svx(d, s);
        else
          throw unknown("stream");
      }
    else
      throw unknown("stream");
    return s;
  }

  private static int little(DataInputStream d) throws IOException
  {
    int i = d.readInt();
    return i >>> 24 | i >> 8 & 0xff00 | (i & 0xff00) << 8 | i << 24;
  }

  private static int littleShort(DataInputStream d) throws IOException
  {
    int i = d.readUnsignedShort();
    return i >> 8 | (i & 255) << 8;
  }

  private static void skip(DataInputStream d, long n) throws IOException
  {
    while (n > 0)
      {
        long done = d.skip(n);
        if (done <= 0)
          {
            d.readByte();
            done = 1;
          }
        n -= done;
      }
  }

  private static void set(Sound s, AudioFileFormat.Type type, AudioFormat.Encoding e, float rate, int bits,
                          int channels, boolean big, long bytes) throws UnsupportedAudioFileException
  {
    int frame = (bits + 7) / 8 * channels;
    if (channels <= 0 || bits <= 0 || bits > 32 || rate <= 0)
      throw new UnsupportedAudioFileException("invalid sound file");
    s.type = type;
    s.format = new AudioFormat(e, rate, bits, channels, frame, rate, big);
    s.frames = bytes < 0 ? AudioSystem.NOT_SPECIFIED : bytes / frame;
  }

  private static void wave(DataInputStream d, Sound s) throws UnsupportedAudioFileException, IOException
  {
    s.bytes = little(d) + 8;
    if (d.readInt() != 0x57415645) // WAVE
      throw unknown("stream");
    int code = 0;
    int channels = 0;
    int rate = 0;
    int bits = 0;
    int id;
    long length;
    while (true)
      {
        id = d.readInt();
        length = little(d) & 0xffffffffL;
        if (id == 0x64617461) // data
          break;
        long left = length + (length & 1);
        if (id == 0x666d7420 && length >= 16) // fmt
          {
            code = littleShort(d);
            channels = littleShort(d);
            rate = little(d);
            d.readInt();
            littleShort(d);
            bits = littleShort(d);
            left -= 16;
            if (code == 0xfffe && length >= 26)
              {
                // WAVE_FORMAT_EXTENSIBLE: the code comes later
                skip(d, 8);
                code = littleShort(d);
                left -= 10;
              }
          }
        skip(d, left);
      }
    if (channels == 0)
      throw new UnsupportedAudioFileException("WAV file without a format");
    AudioFormat.Encoding e;
    if (code == 1)
      e = bits <= 8 ? AudioFormat.Encoding.PCM_UNSIGNED : AudioFormat.Encoding.PCM_SIGNED;
    else if (code == 6)
      e = AudioFormat.Encoding.ALAW;
    else if (code == 7)
      e = AudioFormat.Encoding.ULAW;
    else
      throw new UnsupportedAudioFileException("Not a supported WAV file: format code " + code);
    set(s, AudioFileFormat.Type.WAVE, e, rate, bits, channels, false,
        length > 0x7fffffff ? -1 : length);
  }

  private static void au(DataInputStream d, Sound s) throws UnsupportedAudioFileException, IOException
  {
    int header = d.readInt();
    int length = d.readInt();
    int code = d.readInt();
    int rate = d.readInt();
    int channels = d.readInt();
    AudioFormat.Encoding e = AudioFormat.Encoding.PCM_SIGNED;
    int bits = 8;
    if (code == 1)
      e = AudioFormat.Encoding.ULAW;
    else if (code == 27)
      e = AudioFormat.Encoding.ALAW;
    else if (code >= 2 && code <= 5)
      bits = (code - 1) * 8;
    else
      throw new UnsupportedAudioFileException("Not a supported AU file: encoding " + code);
    skip(d, header - 24);
    s.bytes = length < 0 ? AudioSystem.NOT_SPECIFIED : header + length;
    set(s, AudioFileFormat.Type.AU, e, rate, bits, channels, true, length);
  }

  private static void aiff(DataInputStream d, Sound s, boolean compressed)
    throws UnsupportedAudioFileException, IOException
  {
    AudioFormat.Encoding e = AudioFormat.Encoding.PCM_SIGNED;
    int channels = 0;
    int bits = 0;
    double rate = 0;
    boolean big = true;
    long frames = 0;
    while (true)
      {
        int id = d.readInt();
        int length = d.readInt();
        int left = length + (length & 1);
        if (length < 0)
          throw new UnsupportedAudioFileException("invalid AIFF file");
        if (id == 0x53534e44) // SSND
          {
            int offset = d.readInt();
            d.readInt();
            skip(d, offset);
            if (channels == 0)
              throw new UnsupportedAudioFileException("AIFF file without a format");
            break;
          }
        if (id == 0x434f4d4d && length >= 18) // COMM
          {
            channels = d.readShort();
            frames = d.readInt();
            bits = d.readShort();
            // An 80 bit number
            int exponent = d.readShort() & 0x7fff;
            rate = (d.readInt() & 0xffffffffL) * Math.pow(2, exponent - 16383 - 31);
            d.readInt();
            left -= 18;
            if (compressed && length >= 22)
              {
                int kind = d.readInt();
                left -= 4;
                if (kind == 0x756c6177 || kind == 0x554c4157) // ulaw
                  e = AudioFormat.Encoding.ULAW;
                else if (kind == 0x616c6177 || kind == 0x414c4157) // alaw
                  e = AudioFormat.Encoding.ALAW;
                else if (kind == 0x736f7774) // sowt
                  big = false;
                else if (kind != 0x4e4f4e45 && kind != 0x74776f73) // NONE, twos
                  throw new UnsupportedAudioFileException("Not a supported AIFF-C compression");
                if (e != AudioFormat.Encoding.PCM_SIGNED)
                  bits = 8;
              }
          }
        skip(d, left);
      }
    set(s, compressed ? AudioFileFormat.Type.AIFC : AudioFileFormat.Type.AIFF, e, (float) rate, bits, channels,
        big, 0);
    s.frames = frames;
  }

  /** The samples of the Amiga: signed bytes, and sometimes halved by a table */
  private static void svx(DataInputStream d, Sound s) throws UnsupportedAudioFileException, IOException
  {
    int rate = 0;
    int octaves = 1;
    int packed = 0;
    int first = 0;
    boolean stereo = false;
    int length;
    while (true)
      {
        int id = d.readInt();
        length = d.readInt();
        if (length < 0)
          throw new UnsupportedAudioFileException("invalid 8SVX file");
        if (id == 0x424f4459) // BODY
          break;
        int left = length + (length & 1);
        if (id == 0x56484452 && length >= 20) // VHDR
          {
            first = d.readInt() + d.readInt();
            d.readInt();
            rate = d.readUnsignedShort();
            octaves = d.readByte();
            packed = d.readByte();
            left -= 16;
          }
        else if (id == 0x4348414e && length >= 4) // CHAN
          {
            stereo = d.readInt() == 6;
            left -= 4;
          }
        skip(d, left);
      }
    if (rate == 0 || packed < 0 || packed > 1)
      throw new UnsupportedAudioFileException("Not a supported 8SVX file");
    int samples = length;
    if (packed == 1 || stereo)
      {
        // Left and right are one after the other
        byte[] data = new byte[length];
        d.readFully(data);
        if (packed == 1)
          data = unpack(data, stereo ? 2 : 1);
        if (stereo)
          {
            byte[] both = new byte[data.length & ~1];
            for (int i = 0, n = both.length / 2; i < n; i++)
              {
                both[2 * i] = data[i];
                both[2 * i + 1] = data[n + i];
              }
            data = both;
          }
        samples = data.length;
        s.data = new ByteArrayInputStream(data);
      }
    // An instrument has the same sound in several octaves, the highest first
    if (octaves > 1 && ! stereo && first > 0 && first < samples)
      samples = first;
    set(s, SVX, AudioFormat.Encoding.PCM_SIGNED, rate, 8, stereo ? 2 : 1, true, samples);
  }

  private static final byte[] DELTA = { -34, -21, -13, -8, -5, -3, -2, -1, 0, 1, 2, 3, 5, 8, 13, 21 };

  /** The "Fibonacci delta" compression, for each channel */
  private static byte[] unpack(byte[] from, int channels)
  {
    int part = from.length / channels;
    if (part <= 2)
      return new byte[0];
    byte[] to = new byte[(part - 2) * 2 * channels];
    int p = 0;
    for (int c = 0; c < channels; c++)
      {
        int start = c * part;
        int value = from[start + 1];
        for (int i = start + 2; i < start + part; i++)
          {
            value += DELTA[from[i] >> 4 & 15];
            to[p++] = (byte) value;
            value += DELTA[from[i] & 15];
            to[p++] = (byte) value;
          }
      }
    return to;
  }
}

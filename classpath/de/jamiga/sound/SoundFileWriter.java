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

import java.io.BufferedOutputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.RandomAccessFile;

import javax.sound.sampled.AudioFileFormat;
import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.spi.AudioFileWriter;

/** Writes WAV, AU and AIFF */
public final class SoundFileWriter extends AudioFileWriter
{
  private static final AudioFileFormat.Type WAVE = AudioFileFormat.Type.WAVE;
  private static final AudioFileFormat.Type AU = AudioFileFormat.Type.AU;
  private static final AudioFileFormat.Type AIFF = AudioFileFormat.Type.AIFF;

  public AudioFileFormat.Type[] getAudioFileTypes()
  {
    return new AudioFileFormat.Type[] { WAVE, AU, AIFF };
  }

  public AudioFileFormat.Type[] getAudioFileTypes(AudioInputStream in)
  {
    AudioFormat f = in.getFormat();
    return new Converter().getTargetEncodings(f).length > 0 ? getAudioFileTypes() : new AudioFileFormat.Type[0];
  }

  public int write(AudioInputStream in, AudioFileFormat.Type type, OutputStream out) throws IOException
  {
    if (in.getFrameLength() == AudioSystem.NOT_SPECIFIED)
      throw new IOException("stream length not specified");
    return write(in, type, out, in.getFrameLength());
  }

  public int write(AudioInputStream in, AudioFileFormat.Type type, File file) throws IOException
  {
    long frames = in.getFrameLength();
    AudioFormat f = target(in.getFormat(), type);
    int written;
    OutputStream out = new BufferedOutputStream(new FileOutputStream(file), 8192);
    try
      {
        written = write(in, type, out, Math.max(0, frames));
      }
    finally
      {
        out.close();
      }
    if (frames == AudioSystem.NOT_SPECIFIED)
      {
        // Now the length is known: the header once more
        int header = header(f, type, 0).length;
        frames = (written - header) / f.getFrameSize();
        RandomAccessFile again = new RandomAccessFile(file, "rw");
        try
          {
            again.write(header(f, type, frames));
          }
        finally
          {
            again.close();
          }
      }
    return written;
  }

  private int write(AudioInputStream in, AudioFileFormat.Type type, OutputStream out, long frames)
    throws IOException
  {
    if (! isFileTypeSupported(type, in))
      throw new IllegalArgumentException("could not write audio file: file type not supported: " + type);
    AudioFormat f = target(in.getFormat(), type);
    byte[] header = header(f, type, frames);
    out.write(header);
    AudioInputStream data = new Converter().getAudioInputStream(f, in);
    byte[] buffer = new byte[Math.max(1, 4096 / f.getFrameSize()) * f.getFrameSize()];
    int written = header.length;
    int n;
    while ((n = data.read(buffer, 0, buffer.length)) > 0)
      {
        out.write(buffer, 0, n);
        written += n;
      }
    // Chunks have even lengths
    if (type != AU && (written & 1) != 0)
      {
        out.write(0);
        written++;
      }
    out.flush();
    return written;
  }

  /** What the samples look like in such a file */
  private static AudioFormat target(AudioFormat f, AudioFileFormat.Type type)
  {
    AudioFormat.Encoding e = f.getEncoding();
    int bits = f.getSampleSizeInBits();
    boolean law = e.equals(AudioFormat.Encoding.ULAW) || e.equals(AudioFormat.Encoding.ALAW);
    if (law && type.equals(AIFF))
      {
        bits = 16;
        law = false;
      }
    if (! law)
      e = type.equals(WAVE) && bits <= 8 ? AudioFormat.Encoding.PCM_UNSIGNED : AudioFormat.Encoding.PCM_SIGNED;
    return new AudioFormat(e, f.getSampleRate(), bits, f.getChannels(), (bits + 7) / 8 * f.getChannels(),
                           f.getSampleRate(), ! type.equals(WAVE));
  }

  private static void little(DataOutputStream d, int i) throws IOException
  {
    d.writeInt(i >>> 24 | i >> 8 & 0xff00 | (i & 0xff00) << 8 | i << 24);
  }

  private static void littleShort(DataOutputStream d, int i) throws IOException
  {
    d.writeShort(i >> 8 & 255 | (i & 255) << 8);
  }

  private static byte[] header(AudioFormat f, AudioFileFormat.Type type, long frames) throws IOException
  {
    ByteArrayOutputStream bytes = new ByteArrayOutputStream(64);
    DataOutputStream d = new DataOutputStream(bytes);
    AudioFormat.Encoding e = f.getEncoding();
    int length = (int) frames * f.getFrameSize();
    int even = length + (length & 1);
    int bits = f.getSampleSizeInBits();
    int rate = (int) f.getSampleRate();
    if (type.equals(WAVE))
      {
        int code = e.equals(AudioFormat.Encoding.ULAW) ? 7 : e.equals(AudioFormat.Encoding.ALAW) ? 6 : 1;
        int extra = code == 1 ? 0 : 2;
        d.writeInt(0x52494646); // RIFF
        little(d, 36 + extra + even);
        d.writeInt(0x57415645); // WAVE
        d.writeInt(0x666d7420); // fmt
        little(d, 16 + extra);
        littleShort(d, code);
        littleShort(d, f.getChannels());
        little(d, rate);
        little(d, rate * f.getFrameSize());
        littleShort(d, f.getFrameSize());
        littleShort(d, bits);
        if (extra > 0)
          d.writeShort(0);
        d.writeInt(0x64617461); // data
        little(d, length);
      }
    else if (type.equals(AU))
      {
        d.writeInt(0x2e736e64); // .snd
        d.writeInt(24);
        d.writeInt(length);
        d.writeInt(e.equals(AudioFormat.Encoding.ULAW) ? 1 : e.equals(AudioFormat.Encoding.ALAW) ? 27
                   : (bits + 7) / 8 + 1);
        d.writeInt(rate);
        d.writeInt(f.getChannels());
      }
    else
      {
        d.writeInt(0x464f524d); // FORM
        d.writeInt(46 + even);
        d.writeInt(0x41494646); // AIFF
        d.writeInt(0x434f4d4d); // COMM
        d.writeInt(18);
        d.writeShort(f.getChannels());
        d.writeInt((int) frames);
        d.writeShort(bits);
        // The rate as an 80 bit number
        int exponent = 16383 + 31;
        int r = Math.max(1, rate);
        for (; r > 0; r <<= 1)
          exponent--;
        d.writeShort(exponent);
        d.writeInt(r);
        d.writeInt(0);
        d.writeInt(0x53534e44); // SSND
        d.writeInt(8 + length);
        d.writeInt(0);
        d.writeInt(0);
      }
    return bytes.toByteArray();
  }
}

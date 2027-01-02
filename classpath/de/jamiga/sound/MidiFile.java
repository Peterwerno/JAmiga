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

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;

import java.net.URL;

import javax.sound.midi.InvalidMidiDataException;
import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiEvent;
import javax.sound.midi.MidiFileFormat;
import javax.sound.midi.Sequence;
import javax.sound.midi.ShortMessage;
import javax.sound.midi.SysexMessage;
import javax.sound.midi.Track;
import javax.sound.midi.spi.MidiFileReader;

/**
 * Reads Standard MIDI Files, also those inside of a RIFF file (.rmi). The
 * whole file is read at once, which is much faster than byte by byte. Of
 * files with an error in the middle everything before it can be played.
 */
public final class MidiFile extends MidiFileReader
{
  private byte[] data;
  private int pos;
  private int end;

  private int type;
  private int tracks;
  private int resolution;
  private float division;

  public MidiFile()
  {
  }

  /** Without the checks, which take longer than the rest */
  static final class Message extends ShortMessage
  {
    /** As MidiEngine.pack() makes it */
    int packed;

    Message(byte[] data, int packed)
    {
      super(data);
      this.packed = packed;
    }

    /** Programs may change messages */
    public void setMessage(int status, int data1, int data2) throws InvalidMidiDataException
    {
      super.setMessage(status, data1, data2);
      packed = data[0] & 255 | (length > 1 ? data[1] << 8 : 0) | (length > 2 ? data[2] << 16 : 0);
      if (status >= 0xf0)
        packed = 0;
    }
  }

  private int number(int bytes)
  {
    int n = 0;
    while (bytes-- > 0)
      n = n << 8 | data[pos++] & 255;
    return n;
  }

  /** With 7 bits in each byte */
  private int variable() throws InvalidMidiDataException
  {
    int n = 0;
    while (pos < end)
      {
        byte b = data[pos++];
        n = n << 7 | b & 127;
        if (b >= 0)
          return n;
      }
    throw new InvalidMidiDataException("unexpected end of a track");
  }

  /** Reads the header; the position is behind it afterwards */
  private void header(byte[] bytes, int length) throws InvalidMidiDataException
  {
    data = bytes;
    pos = 0;
    if (length >= 34 && number(4) == 0x52494646)
      {
        // RIFF: the file is in its chunk "data"
        pos = 12;
        while (pos + 8 < length && number(4) != 0x64617461)
          {
            int n = data[pos] & 255 | (data[pos + 1] & 255) << 8 | (data[pos + 2] & 255) << 16 | data[pos + 3] << 24;
            if (n < 0 || n > length)
              break;
            pos += 4 + (n + 1 & ~1);
          }
        pos += 4;
      }
    else
      pos = 0;
    if (pos + 14 > length || number(4) != 0x4d546864)
      throw new InvalidMidiDataException("not a valid MIDI file");
    int size = number(4);
    int start = pos;
    type = number(2);
    tracks = number(2);
    int d = number(2);
    if (size < 6 || type > 2)
      throw new InvalidMidiDataException("Invalid MIDI file");
    if ((d & 0x8000) == 0)
      {
        division = Sequence.PPQ;
        resolution = d;
      }
    else
      {
        resolution = d & 255;
        switch (-(byte) (d >> 8))
          {
          case 24:
            division = Sequence.SMPTE_24;
            break;
          case 25:
            division = Sequence.SMPTE_25;
            break;
          case 29:
            division = Sequence.SMPTE_30DROP;
            break;
          case 30:
            division = Sequence.SMPTE_30;
            break;
          default:
            throw new InvalidMidiDataException("Unknown frame code: " + (-(byte) (d >> 8)));
          }
      }
    if (resolution == 0)
      throw new InvalidMidiDataException("Invalid MIDI file");
    pos = start + size;
  }

  /** One track up to its end. Returns false if there is something wrong */
  private boolean track(Track track)
  {
    int status = 0;
    int tick = 0;
    try
      {
        while (pos < end)
          {
            tick += variable();
            if (pos >= end)
              return false;
            int first = data[pos];
            if (first < 0)
              pos++;
            if (first < 0 && (first & 0xf0) != 0xf0)
              status = first & 255;
            else if (first < 0)
              {
                first &= 255;
                int kind = 0;
                if (first == 0xff)
                  {
                    if (pos >= end)
                      return false;
                    kind = data[pos++] & 127;
                  }
                else if (first != 0xf0 && first != 0xf7)
                  return false;
                int n = variable();
                if (n < 0 || n > end - pos)
                  return false;
                byte[] content = new byte[n];
                System.arraycopy(data, pos, content, 0, n);
                pos += n;
                if (first == 0xff)
                  {
                    MetaMessage m = new MetaMessage();
                    m.setMessage(kind, content, n);
                    track.add(new MidiEvent(m, tick));
                    if (kind == 0x2f)
                      return true;
                  }
                else
                  {
                    SysexMessage m = new SysexMessage();
                    m.setMessage(first, content, n);
                    track.add(new MidiEvent(m, tick));
                  }
                continue;
              }
            // The status may be left out if it is the one of the last message
            int n = (status & 0xe0) == 0xc0 ? 1 : 2;
            if (status == 0 || pos + n > end)
              return false;
            byte[] message = new byte[n + 1];
            message[0] = (byte) status;
            int value = data[pos++] & 127;
            int m = status | value << 8;
            message[1] = (byte) value;
            if (n == 2)
              {
                value = data[pos++] & 127;
                message[2] = (byte) value;
                m |= value << 16;
              }
            track.add(new MidiEvent(new Message(message, m), tick));
          }
      }
    catch (InvalidMidiDataException e)
      {
        return false;
      }
    return true;
  }

  private Sequence sequence(byte[] bytes, int length) throws InvalidMidiDataException
  {
    header(bytes, length);
    Sequence result = new Sequence(division, resolution);
    int found = 0;
    while (found < tracks && pos + 8 <= length)
      {
        int name = number(4);
        int size = number(4);
        end = size < 0 || size > length - pos ? length : pos + size;
        int next = end;
        // Other chunks are allowed
        if (name == 0x4d54726b)
          {
            found++;
            track(result.createTrack());
          }
        pos = next;
      }
    if (found == 0 && tracks > 0)
      throw new InvalidMidiDataException("MIDI file without a track");
    data = null;
    return result;
  }

  private static byte[] read(InputStream in, int[] length) throws IOException
  {
    byte[] b = new byte[Math.max(4096, in.available() + 1)];
    int n = 0;
    int got;
    // Of something else only the start is read: others may want to look at it, too
    while (n < 12 && (got = in.read(b, n, 12 - n)) >= 0)
      n += got;
    length[0] = n;
    if (n < 12 || (b[0] != 'M' || b[1] != 'T') && (b[0] != 'R' || b[1] != 'I' || b[8] != 'R' || b[9] != 'M'))
      return b;
    while ((got = in.read(b, n, b.length - n)) >= 0)
      {
        n += got;
        if (n == b.length)
          {
            byte[] more = new byte[n * 2];
            System.arraycopy(b, 0, more, 0, n);
            b = more;
          }
      }
    length[0] = n;
    return b;
  }

  public Sequence getSequence(InputStream in) throws InvalidMidiDataException, IOException
  {
    int[] length = new int[1];
    byte[] b = read(in, length);
    return new MidiFile().sequence(b, length[0]);
  }

  public Sequence getSequence(URL url) throws InvalidMidiDataException, IOException
  {
    InputStream in = url.openStream();
    try
      {
        return getSequence(in);
      }
    finally
      {
        in.close();
      }
  }

  public Sequence getSequence(File file) throws InvalidMidiDataException, IOException
  {
    InputStream in = new FileInputStream(file);
    try
      {
        return getSequence(in);
      }
    finally
      {
        in.close();
      }
  }

  public MidiFileFormat getMidiFileFormat(InputStream in) throws InvalidMidiDataException, IOException
  {
    // Only the header, and the stream is where it was
    boolean marks = in.markSupported();
    if (marks)
      in.mark(1024);
    byte[] b = new byte[1024];
    int n = 0;
    int got;
    while (n < b.length && (got = in.read(b, n, b.length - n)) > 0)
      {
        n += got;
        if (n >= 14 && b[0] == 'M')
          break;
      }
    if (marks)
      in.reset();
    MidiFile f = new MidiFile();
    f.header(b, n);
    return new MidiFileFormat(f.type, f.division, f.resolution, MidiFileFormat.UNKNOWN_LENGTH, MidiFileFormat.UNKNOWN_LENGTH);
  }

  public MidiFileFormat getMidiFileFormat(URL url) throws InvalidMidiDataException, IOException
  {
    InputStream in = url.openStream();
    try
      {
        return getMidiFileFormat(in);
      }
    finally
      {
        in.close();
      }
  }

  public MidiFileFormat getMidiFileFormat(File file) throws InvalidMidiDataException, IOException
  {
    InputStream in = new FileInputStream(file);
    try
      {
        MidiFileFormat f = getMidiFileFormat(in);
        return new MidiFileFormat(f.getType(), f.getDivisionType(), f.getResolution(), (int) file.length(), MidiFileFormat.UNKNOWN_LENGTH);
      }
    finally
      {
        in.close();
      }
  }
}

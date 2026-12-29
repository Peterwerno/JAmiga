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

import javax.sound.midi.MidiUnavailableException;

/**
 * The serial port with a MIDI interface (java-sound/midiport.h), which
 * MidiInput and MidiOutput share. The properties de.jamiga.midi.device and
 * de.jamiga.midi.unit name another device than the port of the machine, that
 * of a card for example.
 */
final class MidiPort
{
  /** Errors besides those of Audio */
  private static final int BUSY = -7;

  /** Set beside a byte if something before it was lost */
  static final int LOST = 0x100;

  static
  {
    Audio.init();
  }

  private static int users;
  private static int frequency;

  private MidiPort()
  {
  }

  /** device: its name or null */
  private static native int open(byte[] device, int unit);

  /** Waits until everything is sent */
  private static native void close();

  /** A thread in read() returns, or the next one that comes there */
  static native void cancel();

  private static native int frequency();

  /** The E clock, two numbers */
  private static native void now(int[] clock);

  /**
   * Waits for bytes. data gets the E clock of now, then for each byte the
   * lower half of the E clock when it came, and the byte. Returns how many.
   */
  static native int read(int[] data);

  /** Returns how many it has taken: not always all */
  private static native int write(byte[] data, int offset, int length);

  /** Once for the input and once for the output */
  static synchronized void begin() throws MidiUnavailableException
  {
    if (users == 0)
      {
        String name = System.getProperty("de.jamiga.midi.device");
        Integer unit = Integer.getInteger("de.jamiga.midi.unit");
        int result = open(name == null || name.length() == 0 ? null : name.getBytes(),
                          unit == null ? 0 : unit.intValue());
        if (result == BUSY)
          throw new MidiUnavailableException("another program has the serial port");
        if (result == Audio.NO_MEMORY)
          throw new MidiUnavailableException("not enough memory for the serial port");
        if (result == Audio.BAD_FORMAT)
          throw new MidiUnavailableException("the serial port does not have the speed of MIDI");
        if (result < 0)
          throw new MidiUnavailableException("cannot open " + (name == null ? "the serial port" : name));
        frequency = frequency();
      }
    users++;
  }

  static synchronized void end()
  {
    if (--users == 0)
      close();
  }

  static long join(int high, int low)
  {
    return (long) high << 32 | low & 0xffffffffL;
  }

  static long clock()
  {
    int[] c = new int[2];
    now(c);
    return join(c[0], c[1]);
  }

  static long micros(long ticks)
  {
    return ticks * 1000000 / frequency;
  }

  /** Waits until all of it is on its way; false: the port is closed */
  static boolean send(byte[] data)
  {
    int done = 0;
    while (done < data.length)
      {
        int n = write(data, done, data.length - done);
        if (n < 0)
          return false;
        done += n;
      }
    return true;
  }
}

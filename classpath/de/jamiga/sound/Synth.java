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

/**
 * The native side of the synthesizer, in javasound.library (java-sound/synth.h
 * tells how it works). It renders into a line of Audio. The methods are not
 * synchronized: MidiEngine sees to that.
 */
final class Synth
{
  /** Messages of its own, in the place of system exclusive ones */
  static final int RESET = 0xf0;
  /** | volume << 8 */
  static final int MASTER = 0xf1;

  /** Numbers for get(), after the 128 controllers */
  static final int PROGRAM = 128;
  static final int BEND = 129;
  static final int PRESSURE = 130;

  static
  {
    // The library has the native methods of both classes
    Audio.init();
  }

  private Synth()
  {
  }

  /**
   * Returns an address or an error of Audio. 0 for rate or voices: as this
   * machine can do it, which is measured
   */
  static native int create(int rate, int voices);

  static native void free(int synth);

  static native int rate(int synth);

  static native int voices(int synth);

  /** Makes the line for it, which is an address for Audio.ready() */
  static native int line(int synth, int frames);

  /** status | data1 << 8 | data2 << 16, at once */
  static native void message(int synth, int message);

  /**
   * Renders some frames (a multiple of 64) into the line, which must have
   * room for them. events: pairs of a frame and a message
   */
  static native int render(int synth, int line, int[] events, int count, int frames);

  /** Notes that can be heard */
  static native int active(int synth);

  /** Makes the sound for a note, if there is none yet (then it returns 1) */
  static native int prepare(int synth, int program, int note, int drum);

  /** A controller of a channel or one of the numbers above */
  static native int get(int synth, int channel, int what);

  /**
   * What each voice plays: 0 or 1 << 28 | channel << 24 | program << 16 |
   * note << 8 | volume. Returns how many there are
   */
  static native int status(int synth, int[] voices);

  /** The calling thread goes before the other ones of the program, or not */
  static native void urgent(boolean yes);
}

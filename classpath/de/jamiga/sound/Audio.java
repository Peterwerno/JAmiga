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

import javax.sound.sampled.LineUnavailableException;

/**
 * The native side of the sound lines, in javasound.library. A process of its
 * own plays them (java-sound/soundserver.h). Lines are positive numbers; a
 * negative result is one of the errors below. Positions and lengths are in
 * frames of the Java data.
 */
final class Audio
{
  static final int NO_DEVICE = -1;
  static final int NO_MEMORY = -2;
  static final int CLOSED = -3;
  static final int STOPPED = -4;
  static final int BAD_FORMAT = -5;

  /** Bits of state() */
  static final int STARTED = 1;
  static final int PLAYING = 2;

  static
  {
    System.loadLibrary("javasound");
  }

  private Audio()
  {
  }

  /** Loads the library, for Synth */
  static void init()
  {
  }

  /**
   * Makes a line, which is only an address for append() and ready() at first.
   * format: bytes of a sample, the number of the most significant one * 256,
   * 65536 for unsigned, 2 * 65536 for u-law and 3 * 65536 for A-law.
   * frames: the buffer of a stream or a guess for the length of a clip
   */
  static native int open(int rate, int channels, int format, int frames, int stream);

  /** More data for a clip. Returns the number of frames */
  static native int append(int address, byte[] data, int offset, int frames);

  /** Returns the number of the line for all methods below */
  static native int ready(int address);

  static native int start(int line);

  static native int stop(int line);

  static native int flush(int line);

  /** Waits for the end */
  static native int drain(int line);

  /** Waits until some frames fit in; returns how many it has taken */
  static native int write(int line, byte[] data, int offset, int frames);

  /** Frames that fit in now */
  static native int space(int line);

  static native int position(int line);

  static native int setPosition(int line, int frame);

  /** end: the first frame behind the loop; count -1: for ever */
  static native int loop(int line, int count, int start, int end);

  /** 0 to 64 */
  static native int volume(int line, int left, int right);

  static native int state(int line);

  /** nextEnd() tells the end of this clip */
  static native int watch(int line);

  /** Waits until one of the watched clips has ended; returns its number */
  static native int nextEnd();

  /** Stops, and ends what other threads are doing with the line */
  static native int halt(int line);

  static native int free(int line);

  /** Frees the line as soon as it has ended */
  static native int detach(int line);

  /**
   * Is there room for a second try? Clips that nobody has closed keep their
   * samples until the garbage collector finds them.
   */
  static boolean makeRoom(int result, int attempt)
  {
    if (result != NO_MEMORY || attempt > 0)
      return false;
    for (int i = 0; i < 3; i++)
      System.gc();
    System.runFinalization();
    return true;
  }

  /** Throws the exception for a negative result, else returns it */
  static int check(int result) throws LineUnavailableException
  {
    if (result >= 0)
      return result;
    switch (result)
      {
      case NO_DEVICE:
        throw new LineUnavailableException("cannot open audio.device");
      case NO_MEMORY:
        throw new LineUnavailableException("not enough memory for the sound");
      case BAD_FORMAT:
        throw new LineUnavailableException("the hardware cannot play this rate");
      default:
        throw new LineUnavailableException("line is closed");
      }
  }
}

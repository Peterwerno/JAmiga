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
 * The native side of AmigaRecorder: a sampler at the parallel port
 * (java-sound/recorder.h). There is only one. Frames are those of the Java
 * data, negative results the errors of Audio, or BUSY.
 */
final class Recorder
{
  static final int BUSY = -7;

  static
  {
    Audio.init();
  }

  private Recorder()
  {
  }

  /** 1: this machine has such a port. Nobody knows if there is a sampler */
  static native int present();

  static native int open(int rate, int frames);

  static native void close();

  static native int start();

  /** What is there can still be read */
  static native int stop();

  /** Not while another thread is in read() */
  static native int flush();

  static native int available();

  static native int position();

  /** How often the sampler is really read in a second */
  static native int hardwareRate();

  /**
   * Waits until there is something. Returns fewer frames than it could, 0:
   * the line has stopped and everything is read. format: see Audio.open()
   */
  static native int read(byte[] data, int offset, int frames, int channels, int format);
}

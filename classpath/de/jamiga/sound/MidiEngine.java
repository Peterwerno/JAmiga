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

import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiMessage;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.ShortMessage;
import javax.sound.midi.SysexMessage;

import javax.sound.sampled.LineUnavailableException;

/**
 * A synthesizer with its line and the thread that keeps the line filled. While
 * a sequencer plays, it works more than half a second ahead, so that a garbage
 * collection or a busy program does not disturb the music. What a program
 * sends itself is heard after about a tenth of a second.
 */
final class MidiEngine implements Runnable
{
  /**
   * One lock for everything in MIDI: the threads need each other's state
   * all the time. Listeners are called without it. Whatever changes is
   * announced with notifyAll().
   */
  static final Object LOCK = new Object();

  private int synth;
  private int line;
  private int size;
  int rate;
  /** Frames that were rendered since it was opened */
  private long made;
  private MidiSequencer sequencer;
  /** Where its music begins */
  long began;
  /** Where the thread waits until it is time for more */
  private final Object pause = new Object();
  private boolean hurry;
  private int users;
  private boolean quiet;

  /** Pairs of a frame and a message for the next call of Synth.render() */
  int[] events = new int[64];
  int count;

  void add(int frame, int message)
  {
    if (count == events.length)
      {
        int[] more = new int[count * 2];
        System.arraycopy(events, 0, more, 0, count);
        events = more;
      }
    events[count++] = frame;
    events[count++] = message;
  }

  void open() throws MidiUnavailableException
  {
    synchronized (LOCK)
      {
        if (users > 0)
          {
            users++;
            return;
          }
        int s = 0;
        try
          {
            for (int i = 0; ; i++)
              {
                s = Synth.create(number("de.jamiga.midi.rate"), number("de.jamiga.midi.voices"));
                if (! Audio.makeRoom(s, i))
                  break;
              }
            // (addresses may look negative, errors are small numbers)
            if (s < 0 && s > -100)
              Audio.check(s);
            rate = Synth.rate(s);
            int address = Synth.line(s, rate * 5 / 4);
            if (address < 0 && address > -100)
              Audio.check(address);
            line = Audio.check(Audio.ready(address));
            Audio.start(line);
            size = Audio.space(line);
          }
        catch (LineUnavailableException e)
          {
            if (s > 0 || s <= -100)
              Synth.free(s);
            line = 0;
            throw (MidiUnavailableException) new MidiUnavailableException(e.getMessage()).initCause(e);
          }
        synth = s;
        made = 0;
        quiet = true;
        users = 1;
        Thread t = new Thread(this, "MIDI synthesizer");
        t.setDaemon(true);
        t.start();
      }
  }

  private static int number(String property)
  {
    Integer i = Integer.getInteger(property);
    return i == null ? 0 : i.intValue();
  }

  void close()
  {
    synchronized (LOCK)
      {
        if (users == 0 || --users > 0)
          return;
        Audio.free(line);
        Synth.free(synth);
        line = synth = 0;
        sequencer = null;
        LOCK.notifyAll();
      }
  }

  boolean isOpen()
  {
    return users > 0;
  }

  /** A sequencer begins (it gets the engine for itself) or ends (null) */
  boolean setSequencer(MidiSequencer s)
  {
    if (s != null && sequencer != null && sequencer != s)
      return false;
    sequencer = s;
    LOCK.notifyAll();
    return true;
  }

  /** A message to the synthesizer at once */
  void message(int message)
  {
    synchronized (LOCK)
      {
        if (synth == 0)
          return;
        Synth.message(synth, message);
        if (quiet)
          LOCK.notifyAll();
      }
  }

  /** What the synthesizer understands of a message, 0: nothing */
  static int pack(MidiMessage m)
  {
    int status = m.getStatus();
    if (m instanceof ShortMessage)
      {
        ShortMessage s = (ShortMessage) m;
        return status < 0xf0 ? status | s.getData1() << 8 | s.getData2() << 16 : 0;
      }
    if (m instanceof MetaMessage)
      return 0;
    if (m instanceof SysexMessage)
      {
        // General MIDI on or off, the same by Roland and Yamaha, master volume
        byte[] d = ((SysexMessage) m).getData();
        if (d.length >= 5 && d[0] == 0x7e && d[2] == 9
            || d.length >= 9 && d[0] == 0x41 && d[2] == 0x42 && d[4] == 0x40 && d[5] == 0 && d[6] == 0x7f
            || d.length >= 8 && d[0] == 0x43 && d[2] == 0x4c && d[3] == 0 && d[4] == 0 && d[5] == 0x7e)
          return Synth.RESET;
        if (d.length >= 7 && d[0] == 0x7f && d[2] == 4 && d[3] == 1)
          return Synth.MASTER | (d[5] & 127) << 8;
        return 0;
      }
    byte[] b = m.getMessage();
    return b.length == 0 || status < 0x80 || status >= 0xf0 ? 0
      : status | (b.length > 1 ? (b[1] & 127) << 8 : 0) | (b.length > 2 ? (b[2] & 127) << 16 : 0);
  }

  int get(int channel, int what)
  {
    synchronized (LOCK)
      {
        return synth == 0 ? 0 : Synth.get(synth, channel, what);
      }
  }

  boolean prepare(int program, int note, boolean drum)
  {
    return Synth.prepare(synth, program, note, drum ? 1 : 0) > 0;
  }

  int voices()
  {
    synchronized (LOCK)
      {
        return synth == 0 ? 0 : Synth.voices(synth);
      }
  }

  int status(int[] voices)
  {
    synchronized (LOCK)
      {
        return synth == 0 ? 0 : Synth.status(synth, voices);
      }
  }

  /** Frames that wait to be heard */
  private int queued()
  {
    int space = Audio.space(line);
    return space < 0 ? 0 : size - space;
  }

  /**
   * The number of the frame that is played now. (queued() counts whole
   * buffers of a tenth of a second)
   */
  private long played()
  {
    int position = Audio.position(line);
    return made - ((int) made - position);
  }

  /** The number of the frame that will be rendered next */
  long next()
  {
    return made;
  }

  /**
   * Silence before the music: a slow machine loads and compiles the last
   * classes meanwhile, and would stumble over the first notes
   */
  int lead()
  {
    return rate < 10000 ? rate / 2 : rate / 8;
  }

  /** The number of the frame that is heard now */
  long audible()
  {
    return synth == 0 ? made : played();
  }

  /** Forgets what is not heard yet, and ends all notes */
  void flush()
  {
    if (synth == 0)
      return;
    for (int i = 0; i < 16; i++)
      Synth.message(synth, 0xb0 | i | 120 << 8);
    Audio.flush(line);
    made = played();
    synchronized (pause)
      {
        hurry = true;
        pause.notify();
      }
  }

  public void run()
  {
    int mine = synth;
    boolean busy = false;
    boolean urgent = false;
    int pieces = 0;
    for (;;)
      {
        // Before the other threads, or a busy program would take too much time
        // from it. But making sounds takes seconds: that must not stop them
        if (urgent == busy)
          Synth.urgent(urgent = ! busy);
        int wait = 0;
        synchronized (LOCK)
          {
            if (synth == 0 || synth != mine)
              return;
            MidiSequencer s = sequencer;
            // The sounds of a piece before it begins, one at a time
            busy = s != null && s.prepare();
            if (busy)
              continue;
            // (a piece begins with less: else the program would wait until
            // all of it is there)
            // (who records wants to hear at once what he plays)
            boolean ahead = s != null && ! s.isRecording();
            // (a slow machine cannot do that for each tenth of a second
            // without gaps, and the clock of the recording would stop there)
            boolean slow = s != null && rate < 10000;
            int target = ahead ? (int) Math.min(rate * 3 / 4, rate / 8 + lead() + (made - began) / 2) : slow ? rate / 4 : rate / 9;
            int queued = queued();
            quiet = s == null && Synth.active(synth) == 0;
            if (quiet)
              {
                try
                  {
                    LOCK.wait();
                  }
                catch (InterruptedException e)
                  {
                  }
                continue;
              }
            if (queued < target)
              {
                int frames = Math.min(target - queued, rate / 10) + 63 & ~63;
                count = 0;
                if (s != null)
                  s.fill(this, frames);
                if (Synth.render(synth, line, events, count, frames) < 0)
                  return;
                made += frames;
              }
            else
              // (on a slow machine each sleep takes 10 ms of its time)
              wait = ahead ? Math.max(20, Math.min(250, queued * 1000 / rate - 150)) : slow ? 80 : 30;
          }
        try
          {
            // (a machine that is too slow for the music goes on, too)
            if (wait == 0 && ++pieces > 20)
              wait = 20;
            if (wait > 0)
              {
                synchronized (pause)
                  {
                    if (! hurry)
                      pause.wait(wait);
                    hurry = false;
                  }
                pieces = 0;
              }
          }
        catch (InterruptedException e)
          {
          }
      }
  }
}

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
import java.util.LinkedList;
import java.util.List;
import java.util.Vector;

import javax.sound.midi.ControllerEventListener;
import javax.sound.midi.InvalidMidiDataException;
import javax.sound.midi.MetaEventListener;
import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiDevice;
import javax.sound.midi.MidiEvent;
import javax.sound.midi.MidiMessage;
import javax.sound.midi.MidiSystem;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Receiver;
import javax.sound.midi.Sequence;
import javax.sound.midi.Sequencer;
import javax.sound.midi.ShortMessage;
import javax.sound.midi.Track;
import javax.sound.midi.Transmitter;

/**
 * Plays sequences. Its clock is the sound itself: the thread of the engine
 * asks for the messages of the next frames (fill()), well before they are
 * heard. A thread of its own tells listeners and foreign receivers about
 * messages when their frame is heard, and sees the end.
 */
final class MidiSequencer implements Sequencer, Runnable
{
  private static final Object LOCK = MidiEngine.LOCK;

  /** The synthesizer that comes with it */
  private final MidiSynth own = new MidiSynth();
  /** The one that is used: that or one that a program has connected */
  private MidiSynth synth = own;
  /** Whether the messages go to it; else it is only the clock */
  private boolean direct;
  private final boolean connected;
  private boolean open;
  /** The program has not opened the connected synthesizer itself */
  private boolean opened;

  private Sequence sequence;
  /** The messages of all tracks in the order of their times */
  private int[] ticks = new int[0];
  private int[] packed;
  private MidiMessage[] messages;
  private short[] tracks;
  private int count;
  /** Pairs of a tick and a tempo */
  private int[] tempoChanges = new int[0];
  /** To notice that a program has changed the sequence */
  private int[] sizes;
  private int length;

  private boolean running;
  private boolean recording;
  /** 0: the sounds are there, 1: begin to look which ones are needed, 2 */
  private int preparing;
  private int prepared;
  private int preparedKeys;
  /** For which messages, from which one on, and where that was done already */
  private int[] doneFor;
  private int doneFrom;
  private MidiSynth doneOn;
  private final int[] programs = new int[16];
  private final boolean[] soundsDone = new boolean[129 * 128];

  /** The next message */
  private int next;
  /** Where it is when it does not run */
  private long position;
  /** There is a frame for each tick: from this one on ... */
  private long anchorTick;
  private long anchorFrame;
  /** ... a tick takes so many (<< 16) */
  private long perTick;
  /** Where that was changed, for getTickPosition() */
  private final LinkedList marks = new LinkedList();
  private boolean ended;
  /** Behind the end, see beginClock() */
  private boolean byClock;
  private long clockTime;
  private long clockTick;

  private int tempo = 500000;
  private float factor = 1;

  private boolean[] mute = new boolean[0];
  private boolean[] solo = new boolean[0];

  private long loopStart;
  private long loopEnd = -1;
  private int loopCount;
  private int loopsLeft;

  private final Vector metaListeners = new Vector();
  /** Pairs of a listener and its boolean[128] */
  private final Vector controllerListeners = new Vector();
  private final Vector transmitters = new Vector();
  private final Vector receivers = new Vector();
  /** Those of getReceiver(): who sends to them can be recorded */
  private final Vector inputs = new Vector();
  /** Pairs of a track and an Integer */
  private final Vector recordTracks = new Vector();

  private final LinkedList notices = new LinkedList();

  private static final class Mark
  {
    long frame;
    long tick;
    long perTick;
  }

  /** Something to do when a frame is heard; without a message: the end */
  private static final class Notice
  {
    long frame;
    MidiMessage message;
    /** Ends the notes of the receivers */
    boolean silence;
  }

  /** Notes that sound at the receivers, for the thread that sends to them */
  private final int[] held = new int[16 * 4];

  MidiSequencer(boolean connected)
  {
    this.connected = connected;
    direct = connected;
  }

  public MidiDevice.Info getDeviceInfo()
  {
    return MidiProvider.SEQUENCER;
  }

  public void open() throws MidiUnavailableException
  {
    synchronized (LOCK)
      {
        if (open)
          return;
        openSynth();
        open = true;
        // (not a daemon: a program may end its main() while the music plays)
        Thread t = new Thread(this, "MIDI sequencer");
        t.start();
      }
  }

  private void openSynth() throws MidiUnavailableException
  {
    opened = ! synth.isOpen();
    if (opened)
      doneOn = null;
    synth.open();
  }

  public void close()
  {
    synchronized (LOCK)
      {
        if (! open)
          return;
        stop();
        open = false;
        if (opened)
          synth.close();
        sequence = null;
        count = length = 0;
        tempoChanges = new int[0];
        notices.clear();
        LOCK.notifyAll();
      }
  }

  public boolean isOpen()
  {
    return open;
  }

  private void checkOpen()
  {
    if (! open)
      throw new IllegalStateException("sequencer not open");
  }

  // ----- the sequence -----

  public void setSequence(Sequence s) throws InvalidMidiDataException
  {
    synchronized (LOCK)
      {
        stop();
        sequence = s;
        recordTracks.clear();
        position = 0;
        tempo = 500000;
        mute = new boolean[0];
        solo = new boolean[0];
        loopStart = 0;
        loopEnd = -1;
        sizes = null;
        load();
      }
  }

  public void setSequence(InputStream in) throws IOException, InvalidMidiDataException
  {
    setSequence(MidiSystem.getSequence(in));
  }

  public Sequence getSequence()
  {
    return sequence;
  }

  /** Makes one list of all tracks, if there are other events than before */
  private void load()
  {
    Track[] t = sequence == null ? new Track[0] : sequence.getTracks();
    int[] n = new int[t.length];
    int total = 0;
    boolean same = sizes != null && sizes.length == t.length;
    for (int i = 0; i < t.length; i++)
      {
        n[i] = t[i].size();
        total += n[i];
        same = same && sizes[i] == n[i];
      }
    length = sequence == null ? 0 : (int) sequence.getTickLength();
    if (same)
      return;
    sizes = n;
    int[] time = new int[total];
    MidiMessage[] all = new MidiMessage[total];
    short[] from = new short[total];
    int used = 0;
    for (int i = 0; i < t.length; i++)
      {
        // Into the ones before, from the end on; at the same time the first
        // track is first
        MidiEvent[] events = new MidiEvent[n[i]];
        for (int j = 0; j < events.length; j++)
          events[j] = t[i].get(j);
        int a = used - 1;
        int b = events.length - 1;
        int to = used + b;
        used = to + 1;
        while (b >= 0)
          {
            int tick = (int) events[b].getTick();
            while (a >= 0 && time[a] > tick)
              {
                time[to] = time[a];
                all[to] = all[a];
                from[to--] = from[a--];
              }
            time[to] = tick;
            all[to] = events[b--].getMessage();
            from[to--] = (short) i;
          }
      }
    int[] p = new int[total];
    int[] tempos = new int[8];
    int changes = 0;
    for (int i = 0; i < total; i++)
      {
        MidiMessage m = all[i];
        if (m instanceof MidiFile.Message)
          p[i] = ((MidiFile.Message) m).packed;
        else
          {
            p[i] = MidiEngine.pack(m);
            int micros = p[i] == 0 ? tempoOf(m) : 0;
            if (micros > 0)
              {
                if (changes == tempos.length)
                  {
                    int[] more = new int[changes * 2];
                    System.arraycopy(tempos, 0, more, 0, changes);
                    tempos = more;
                  }
                tempos[changes++] = time[i];
                tempos[changes++] = micros;
              }
          }
      }
    tempoChanges = new int[changes];
    System.arraycopy(tempos, 0, tempoChanges, 0, changes);
    ticks = time;
    messages = all;
    tracks = from;
    packed = p;
    count = total;
  }

  /** Microseconds of a quarter note, or 0 for another message */
  private static int tempoOf(MidiMessage m)
  {
    if (! (m instanceof MetaMessage) || ((MetaMessage) m).getType() != 0x51)
      return 0;
    byte[] d = ((MetaMessage) m).getData();
    return d.length < 3 ? 0 : (d[0] & 255) << 16 | (d[1] & 255) << 8 | d[2] & 255;
  }

  // ----- time -----

  /** From now on (tick, frame) it goes with the tempo of now */
  private void anchor(long tick, long frame)
  {
    float division = sequence.getDivisionType();
    long resolution = sequence.getResolution();
    long rate = (long) synth.engine.rate << 16;
    long each;
    if (division == Sequence.PPQ)
      each = rate * tempo / (1000000 * resolution);
    else if (division == Sequence.SMPTE_30DROP)
      each = rate * 100 / (2997 * resolution);
    else
      each = rate / ((int) division * resolution);
    if (factor != 1)
      each = (long) (each / factor);
    perTick = each < 1 ? 1 : each;
    anchorTick = tick;
    anchorFrame = frame;
    Mark m = new Mark();
    m.frame = frame;
    m.tick = tick;
    m.perTick = perTick;
    marks.add(m);
  }

  private long frameOf(long tick)
  {
    return anchorFrame + ((tick - anchorTick) * perTick >> 16);
  }

  /** The tick that is heard at a frame */
  private long tickAt(long frame)
  {
    while (marks.size() > 1 && ((Mark) marks.get(1)).frame <= frame)
      marks.removeFirst();
    if (marks.isEmpty())
      return position;
    Mark m = (Mark) marks.getFirst();
    long tick = m.tick + (Math.max(0, frame - m.frame) << 16) / m.perTick;
    if (marks.size() > 1)
      {
        // (a loop goes back, but not before its end was heard)
        Mark after = (Mark) marks.get(1);
        long most = m.tick + (after.frame - m.frame << 16) / m.perTick;
        if (tick > most)
          tick = most;
      }
    // (a recording may go on after the end)
    return endless() ? tick : Math.min(tick, length);
  }

  /**
   * Behind the end of the sequence a recording goes by the clock: a slow
   * machine may leave gaps in the sound, but there is nothing to hear that
   * the notes would have to go with
   */
  private void beginClock(MidiEngine e)
  {
    clockTime = System.currentTimeMillis();
    clockTick = anchorTick + ((e.audible() - anchorFrame) << 16) / perTick;
    byClock = true;
  }

  /** The tick of some microseconds ago */
  private long now(long age)
  {
    MidiEngine e = synth.engine;
    if (byClock)
      {
        long micros = (System.currentTimeMillis() - clockTime) * 1000 - age;
        return Math.max(0, clockTick + ((micros * e.rate / 1000000) << 16) / perTick);
      }
    return tickAt(e.audible() - age * e.rate / 1000000);
  }

  private boolean endless()
  {
    return recording && ! recordTracks.isEmpty();
  }

  /** The first message at or after a tick */
  private int find(long tick)
  {
    int low = 0;
    int high = count;
    while (low < high)
      {
        int middle = low + high >> 1;
        if (ticks[middle] < tick)
          low = middle + 1;
        else
          high = middle;
      }
    return low;
  }

  /**
   * Goes to a place while the engine is silent: instruments, controllers and
   * the tempo are what they would be if everything before had been played
   */
  private void seek(long tick)
  {
    next = find(tick);
    MidiEngine e = synth.engine;
    if (direct && synth == own)
      e.message(Synth.RESET);
    if (tick > 0)
      {
        int[] last = new int[16 * 131];
        for (int i = 0; i < next; i++)
          {
            int m = packed[i];
            int channel = m & 15;
            switch (m & 0xf0)
              {
              case 0xb0:
                int number = m >> 8 & 127;
                // Bank and parameters depend on their order
                if (number == 121)
                  last[channel * 131 + 1] = last[channel * 131 + 11] = last[channel * 131 + 64] = last[channel * 131 + 129] = 0;
                else if (number == 6 || number >= 98 && number <= 101)
                  {
                    if (direct)
                      e.message(m);
                  }
                else if (number < 120)
                  last[channel * 131 + number] = m;
                break;
              case 0xc0:
                last[channel * 131 + 128] = m;
                break;
              case 0xe0:
                last[channel * 131 + 129] = m;
                break;
              case 0xf0:
                if (direct)
                  e.message(m);
                break;
              }
          }
        if (direct)
          for (int i = 0; i < last.length; i++)
            if (last[i] != 0)
              e.message(last[i]);
        for (int i = 0; i < tempoChanges.length && tempoChanges[i] < tick; i += 2)
          tempo = tempoChanges[i + 1];
      }
    marks.clear();
    ended = byClock = false;
    e.began = e.next();
    anchor(tick, e.began + e.lead());
  }

  // ----- called by the thread of the engine -----

  /** Makes the sound for one note that will come. Returns false when all are there */
  boolean prepare()
  {
    if (preparing == 0)
      return false;
    MidiEngine e = synth.engine;
    if (preparing == 1)
      {
        preparedKeys = 0;
        for (int i = 0; i < 16; i++)
          programs[i] = e.get(i, Synth.PROGRAM);
      }
    if (preparing == 1 && direct && doneFor == packed && doneFrom <= next && doneOn == synth)
      {
        prepared = count;
        preparing = 2;
      }
    else if (preparing == 1)
      {
        doneFor = packed;
        doneFrom = next;
        doneOn = null;
        prepared = next;
        preparing = 2;
        java.util.Arrays.fill(soundsDone, false);
      }
    // (not all messages at once: others wait for the lock)
    for (int n = 0; direct && prepared < count && n < 200; n++)
      {
        int m = packed[prepared++];
        int channel = m & 15;
        if ((m & 0xf0) == 0xc0)
          programs[channel] = m >> 8;
        else if ((m & 0xf0) == 0x90 && m >> 16 != 0)
          {
            int note = m >> 8 & 127;
            // One sound for two octaves would be enough, but only the
            // synthesizer knows where they begin
            int key = channel == 9 ? 128 * 128 + note : programs[channel] << 7 | note;
            if (soundsDone[key])
              continue;
            soundsDone[key] = true;
            if (e.prepare(programs[channel], note, channel == 9))
              return true;
          }
      }
    if (direct && prepared < count)
      return true;
    // Those that will be played for a recording, or its first notes would
    // come late: the instruments of the channels, over five octaves
    for (; direct && endless() && preparedKeys < 16 * 6; preparedKeys++)
      {
        int channel = preparedKeys / 6;
        boolean used = false;
        for (int i = 0; i < recordTracks.size(); i++)
          {
            int c = ((Integer) ((Object[]) recordTracks.get(i))[1]).intValue();
            used |= c == channel || c == -1 && channel == 0;
          }
        if (used && channel != 9 && e.prepare(programs[channel], 36 + 12 * (preparedKeys % 6), false))
          return true;
      }
    preparing = 0;
    if (direct)
      doneOn = synth;
    // The time begins now
    seek(position);
    return false;
  }

  private boolean audible(int i)
  {
    int t = tracks[i];
    if (t < solo.length)
      for (int j = 0; j < solo.length; j++)
        if (solo[j])
          return solo[t];
    return t >= mute.length || ! mute[t];
  }

  private void notice(long frame, MidiMessage message)
  {
    Notice n = new Notice();
    n.frame = frame;
    n.message = message;
    // Its thread looks for it when it is time
    if (notices.isEmpty())
      LOCK.notifyAll();
    notices.add(n);
  }

  /** Notes of the receivers end: at once if first, else in its turn */
  private void silence(long frame, boolean first)
  {
    if (receivers.isEmpty())
      return;
    Notice n = new Notice();
    n.frame = frame;
    n.silence = true;
    if (first)
      notices.addFirst(n);
    else
      notices.add(n);
    LOCK.notifyAll();
  }

  /** Adds the messages for the next frames to the ones of the engine */
  void fill(MidiEngine e, int frames)
  {
    if (! running || ended)
      return;
    long now = e.next();
    long until = now + frames;
    boolean all = ! receivers.isEmpty();
    boolean controllers = ! controllerListeners.isEmpty();
    boolean metas = ! metaListeners.isEmpty();
    for (;;)
      {
        long tick = next < count ? ticks[next] : length;
        boolean back = loopsLeft != 0 && end() > loopStart && tick >= end();
        if (back)
          tick = end();
        long frame = frameOf(tick);
        if (frame >= until)
          return;
        int at = (int) Math.max(0, frame - now);
        if (back)
          {
            if (loopsLeft > 0)
              loopsLeft--;
            // Notes that would be left over
            for (int i = 0; direct && i < 16; i++)
              e.add(at, 0xb0 | i | 123 << 8);
            silence(frame, false);
            next = find(loopStart);
            anchor(loopStart, frame);
            continue;
          }
        if (next >= count)
          {
            if (endless())
              {
                if (! byClock)
                  beginClock(e);
                return;
              }
            ended = true;
            notice(frame, null);
            return;
          }
        int i = next++;
        int m = packed[i];
        if (m == 0)
          {
            int t = tempoOf(messages[i]);
            if (t > 0 && t != tempo)
              {
                tempo = t;
                anchor(tick, frame);
              }
            // (every track has an end, but only the last one is told)
            if (messages[i] instanceof MetaMessage ? metas && (next == count || ((MetaMessage) messages[i]).getType() != 0x2f) : all)
              notice(frame, messages[i]);
          }
        else
          {
            boolean on = (m & 0xf0) == 0x90;
            if (on && ! audible(i))
              continue;
            if (direct)
              e.add(at, m);
            if (all || controllers && (m & 0xf0) == 0xb0)
              notice(frame, messages[i]);
          }
      }
  }

  private long end()
  {
    return loopEnd < 0 ? length : Math.min(loopEnd, length);
  }

  // ----- the other thread -----

  public void run()
  {
    for (;;)
      {
        MidiMessage message;
        synchronized (LOCK)
          {
            if (! open)
              break;
            long wait = 0;
            if (! notices.isEmpty())
              {
                Notice n = (Notice) notices.getFirst();
                long early = n.frame - synth.engine.audible();
                if (early > 0)
                  wait = Math.max(10, early * 1000 / synth.engine.rate);
              }
            if (notices.isEmpty() || wait > 0)
              {
                try
                  {
                    LOCK.wait(wait);
                  }
                catch (InterruptedException e)
                  {
                  }
                continue;
              }
            Notice first = (Notice) notices.removeFirst();
            message = first.message;
            if (! first.silence && message == null)
              {
                // The end. What still sounds may do so
                position = length;
                running = recording = false;
                marks.clear();
                synth.engine.setSequencer(null);
                continue;
              }
          }
        if (message == null)
          endNotes();
        else
          deliver(message);
      }
    endNotes();
  }

  /** The synthesizer is silent after a stop, other instruments must be told */
  private void endNotes()
  {
    for (int i = 0; i < 16 * 128; i++)
      if ((held[i >> 5] & 1 << (i & 31)) != 0)
        deliver(new MidiFile.Message(new byte[] { (byte) (0x80 | i >> 7), (byte) (i & 127), 0 }, 0x80 | i >> 7 | (i & 127) << 8));
  }

  private void deliver(MidiMessage message)
  {
    try
      {
        if (message instanceof MetaMessage)
          {
            Object[] l = metaListeners.toArray();
            for (int i = 0; i < l.length; i++)
              ((MetaEventListener) l[i]).meta((MetaMessage) message);
          }
        if (message instanceof ShortMessage && ((ShortMessage) message).getCommand() == ShortMessage.CONTROL_CHANGE)
          {
            int number = ((ShortMessage) message).getData1();
            Object[] l = controllerListeners.toArray();
            for (int i = 0; i < l.length; i++)
              if (((boolean[]) ((Object[]) l[i])[1])[number])
                ((ControllerEventListener) ((Object[]) l[i])[0]).controlChange((ShortMessage) message);
          }
        if (! (message instanceof MetaMessage))
          {
            if (message instanceof ShortMessage)
              MidiOutput.note(held, message.getMessage());
            Object[] r = receivers.toArray();
            for (int i = 0; i < r.length; i++)
              ((Receiver) r[i]).send(message, -1);
          }
      }
    catch (RuntimeException e)
      {
        // An error in a listener must not stop the music
        e.printStackTrace();
      }
  }

  // ----- start and stop -----

  public void start()
  {
    synchronized (LOCK)
      {
        checkOpen();
        if (sequence == null)
          throw new IllegalStateException("sequence not set");
        if (running)
          return;
        load();
        if (position >= length)
          position = 0;
        if (! synth.isOpen())
          try
            {
              openSynth();
            }
          catch (MidiUnavailableException e)
            {
              throw new IllegalStateException(e.getMessage());
            }
        if (! synth.engine.setSequencer(this))
          throw new IllegalStateException("another sequencer plays on this synthesizer");
        notices.clear();
        running = true;
        loopsLeft = loopCount;
        next = find(position);
        preparing = 1;
        LOCK.notifyAll();
      }
  }

  public void stop()
  {
    synchronized (LOCK)
      {
        if (running)
          halt();
        recording = false;
        if (! running)
          return;
        running = false;
        synth.engine.setSequencer(null);
      }
  }

  /** Silence at once; position is what was heard last */
  private void halt()
  {
    MidiEngine e = synth.engine;
    if (preparing == 0)
      position = now(0);
    preparing = 0;
    byClock = false;
    marks.clear();
    notices.clear();
    silence(0, true);
    e.flush();
  }

  public boolean isRunning()
  {
    return running;
  }

  public long getTickLength()
  {
    synchronized (LOCK)
      {
        return sequence == null ? 0 : sequence.getTickLength();
      }
  }

  public long getTickPosition()
  {
    synchronized (LOCK)
      {
        return ! running || preparing != 0 ? position : now(0);
      }
  }

  public void setTickPosition(long tick)
  {
    synchronized (LOCK)
      {
        if (sequence == null)
          return;
        if (running)
          halt();
        else
          load();
        position = Math.max(0, Math.min(tick, length));
        if (running)
          {
            preparing = 1;
            next = find(position);
          }
      }
  }

  public long getMicrosecondLength()
  {
    synchronized (LOCK)
      {
        return sequence == null ? 0 : sequence.getMicrosecondLength();
      }
  }

  /** Converts a tick to microseconds or the other way round */
  private long convert(long value, boolean fromTick)
  {
    if (sequence == null)
      return 0;
    float division = sequence.getDivisionType();
    long resolution = sequence.getResolution();
    long unit = division == Sequence.PPQ ? 500000 : (long) (1000000 / division);
    long tick = 0;
    long micros = 0;
    if (division == Sequence.PPQ)
      for (int i = 0; i < tempoChanges.length; i += 2)
        {
          long after = micros + (tempoChanges[i] - tick) * unit / resolution;
          if (fromTick ? tempoChanges[i] >= value : after >= value)
            break;
          micros = after;
          tick = tempoChanges[i];
          unit = tempoChanges[i + 1];
        }
    return fromTick ? micros + (value - tick) * unit / resolution : tick + (value - micros) * resolution / unit;
  }

  public long getMicrosecondPosition()
  {
    synchronized (LOCK)
      {
        return convert(getTickPosition(), true);
      }
  }

  public void setMicrosecondPosition(long micros)
  {
    synchronized (LOCK)
      {
        if (sequence == null)
          return;
        load();
        setTickPosition(convert(Math.max(0, micros), false));
      }
  }

  // ----- tempo -----

  private void setTempo(int micros)
  {
    synchronized (LOCK)
      {
        tempo = micros < 1 ? 1 : micros > 0xffffff ? 0xffffff : micros;
        change();
      }
  }

  /** The new tempo is valid from the next frame on that is not rendered yet */
  private void change()
  {
    if (! running || preparing != 0 || ended)
      return;
    if (byClock)
      {
        clockTick = now(0);
        clockTime = System.currentTimeMillis();
      }
    long frame = synth.engine.next();
    if (frame <= anchorFrame)
      {
        // (nothing was played with the old one)
        marks.removeLast();
        anchor(anchorTick, anchorFrame);
      }
    else
      anchor(anchorTick + (frame - anchorFrame << 16) / perTick, frame);
  }

  public float getTempoInMPQ()
  {
    return tempo;
  }

  public void setTempoInMPQ(float mpq)
  {
    setTempo((int) mpq);
  }

  public float getTempoInBPM()
  {
    return 60000000f / tempo;
  }

  public void setTempoInBPM(float bpm)
  {
    setTempo((int) (60000000f / (bpm <= 0 ? 1 : bpm)));
  }

  public float getTempoFactor()
  {
    return factor;
  }

  public void setTempoFactor(float f)
  {
    synchronized (LOCK)
      {
        if (f <= 0 || f == factor)
          return;
        factor = f;
        change();
      }
  }

  // ----- loops -----

  public void setLoopStartPoint(long tick)
  {
    synchronized (LOCK)
      {
        if (tick < 0 || tick > getTickLength() || loopEnd >= 0 && tick > loopEnd)
          throw new IllegalArgumentException("invalid loop start point: " + tick);
        loopStart = tick;
      }
  }

  public long getLoopStartPoint()
  {
    return loopStart;
  }

  public void setLoopEndPoint(long tick)
  {
    synchronized (LOCK)
      {
        if (tick > getTickLength() || tick != -1 && tick < loopStart)
          throw new IllegalArgumentException("invalid loop end point: " + tick);
        loopEnd = tick;
      }
  }

  public long getLoopEndPoint()
  {
    return loopEnd;
  }

  public void setLoopCount(int n)
  {
    synchronized (LOCK)
      {
        if (n < 0 && n != LOOP_CONTINUOUSLY)
          throw new IllegalArgumentException("illegal value for loop count: " + n);
        loopCount = loopsLeft = n;
      }
  }

  public int getLoopCount()
  {
    return loopCount;
  }

  // ----- tracks -----

  private boolean[] set(boolean[] old, int track, boolean value)
  {
    int n = sequence == null ? 0 : sequence.getTracks().length;
    if (track < 0 || track >= n)
      return old;
    if (track >= old.length)
      {
        boolean[] b = new boolean[n];
        System.arraycopy(old, 0, b, 0, old.length);
        old = b;
      }
    old[track] = value;
    // Notes that sound just now
    if (running && value)
      {
        for (int i = 0; direct && i < 16; i++)
          synth.engine.message(0xb0 | i | 123 << 8);
        silence(0, true);
      }
    return old;
  }

  public void setTrackMute(int track, boolean value)
  {
    synchronized (LOCK)
      {
        mute = set(mute, track, value);
      }
  }

  public boolean getTrackMute(int track)
  {
    boolean[] m = mute;
    return track >= 0 && track < m.length && m[track];
  }

  public void setTrackSolo(int track, boolean value)
  {
    synchronized (LOCK)
      {
        solo = set(solo, track, value);
      }
  }

  public boolean getTrackSolo(int track)
  {
    boolean[] s = solo;
    return track >= 0 && track < s.length && s[track];
  }

  // ----- recording: what comes to the receiver. It goes on after the end of
  // the sequence, which may be empty, as long as a track is enabled -----

  public void startRecording()
  {
    synchronized (LOCK)
      {
        checkOpen();
        start();
        recording = true;
      }
  }

  public void stopRecording()
  {
    synchronized (LOCK)
      {
        recording = false;
      }
  }

  public boolean isRecording()
  {
    return recording;
  }

  public void recordEnable(Track track, int channel)
  {
    synchronized (LOCK)
      {
        Track[] t = sequence == null ? new Track[0] : sequence.getTracks();
        boolean found = false;
        for (int i = 0; i < t.length; i++)
          found |= t[i] == track;
        if (! found)
          throw new IllegalArgumentException("Track does not exist in the current sequence");
        recordDisable(track);
        recordTracks.add(new Object[] { track, new Integer(channel) });
      }
  }

  public void recordDisable(Track track)
  {
    synchronized (LOCK)
      {
        for (int i = recordTracks.size() - 1; i >= 0; i--)
          if (((Object[]) recordTracks.get(i))[0] == track)
            recordTracks.remove(i);
      }
  }

  final class Input implements Receiver
  {
    private boolean closed;

    Input()
    {
      inputs.add(this);
    }

    /** As in the JDK a time is a position in the sequence */
    public void send(MidiMessage message, long timeStamp)
    {
      take(message, timeStamp, 0);
    }

    /** For MidiInput: the message has come some microseconds ago */
    void record(MidiMessage message, long age)
    {
      take(message, -1, age);
    }

    private void take(MidiMessage message, long timeStamp, long age)
    {
      if (closed)
        throw new IllegalStateException("Receiver is closed");
      // (the engine may keep the lock while it calculates a sound)
      long now = System.currentTimeMillis();
      synchronized (LOCK)
        {
          age += Math.max(0, System.currentTimeMillis() - now) * 1000;
          int m = MidiEngine.pack(message);
          if (recording && running)
            {
              long tick = timeStamp >= 0 ? convert(timeStamp, false)
                : preparing != 0 ? position : now(age);
              int status = message.getStatus();
              boolean found = false;
              // (not the clock and the like: they come all the time)
              for (int i = 0; i < recordTracks.size() && ! found && (status <= 0xf0 || status == 0xf7 || status == 0xff); i++)
                {
                  Object[] r = (Object[]) recordTracks.get(i);
                  int channel = ((Integer) r[1]).intValue();
                  found = channel == -1 || m != 0 && channel == (m & 15);
                  if (found)
                    ((Track) r[0]).add(new MidiEvent((MidiMessage) message.clone(), tick));
                }
              // Who records hears it. (Other receivers do not get it: with a
              // cable from the output to the input it would never end)
              if (found && direct && m != 0)
                synth.engine.message(m);
            }
        }
    }

    public void close()
    {
      closed = true;
      inputs.remove(this);
    }
  }

  public int getMaxReceivers()
  {
    return -1;
  }

  public Receiver getReceiver()
  {
    return new Input();
  }

  /** (Since Java 5) */
  public List getTransmitters()
  {
    return MidiProvider.list(transmitters);
  }

  public List getReceivers()
  {
    return MidiProvider.list(inputs);
  }

  // ----- where the messages go -----

  private final class Output implements Transmitter
  {
    private Receiver receiver;

    public void setReceiver(Receiver r)
    {
      synchronized (LOCK)
        {
          receiver = r;
          connect();
        }
    }

    public Receiver getReceiver()
    {
      return receiver;
    }

    public void close()
    {
      synchronized (LOCK)
        {
          receiver = null;
          transmitters.remove(this);
          connect();
        }
    }
  }

  public int getMaxTransmitters()
  {
    return -1;
  }

  public Transmitter getTransmitter()
  {
    synchronized (LOCK)
      {
        Output t = new Output();
        transmitters.add(t);
        return t;
      }
  }

  /**
   * After a change of the transmitters. A synthesizer of JAmiga gets the
   * messages directly and in time. It takes the place of the own one: many
   * programs connect the default sequencer once more, and would otherwise be
   * heard twice.
   */
  private void connect()
  {
    MidiSynth other = null;
    receivers.clear();
    for (int i = 0; i < transmitters.size(); i++)
      {
        Receiver r = ((Output) transmitters.get(i)).receiver;
        if (r == null)
          continue;
        if (other == null && r instanceof MidiSynth.Input)
          other = ((MidiSynth.Input) r).synth;
        else
          receivers.add(r);
      }
    direct = connected || other != null;
    MidiSynth s = other == null ? own : other;
    if (s == synth)
      return;
    boolean was = running;
    stop();
    if (open && opened)
      synth.close();
    synth = s;
    opened = false;
    if (open)
      try
        {
          openSynth();
          if (was)
            start();
        }
      catch (MidiUnavailableException e)
        {
          throw new IllegalStateException(e.getMessage());
        }
  }

  // ----- listeners and the rest -----

  public boolean addMetaEventListener(MetaEventListener listener)
  {
    if (! metaListeners.contains(listener))
      metaListeners.add(listener);
    return true;
  }

  public void removeMetaEventListener(MetaEventListener listener)
  {
    metaListeners.remove(listener);
  }

  private static int[] numbers(boolean[] on)
  {
    int n = 0;
    for (int i = 0; i < 128; i++)
      if (on[i])
        n++;
    int[] result = new int[n];
    n = 0;
    for (int i = 0; i < 128; i++)
      if (on[i])
        result[n++] = i;
    return result;
  }

  private int[] change(ControllerEventListener listener, int[] controllers, boolean value)
  {
    synchronized (controllerListeners)
      {
        Object[] entry = null;
        for (int i = 0; i < controllerListeners.size(); i++)
          if (((Object[]) controllerListeners.get(i))[0] == listener)
            entry = (Object[]) controllerListeners.get(i);
        if (entry == null)
          {
            if (! value)
              return new int[0];
            entry = new Object[] { listener, new boolean[128] };
            controllerListeners.add(entry);
          }
        boolean[] on = (boolean[]) entry[1];
        for (int i = 0; i < (controllers == null ? 128 : controllers.length); i++)
          {
            int n = controllers == null ? i : controllers[i];
            if (n >= 0 && n < 128)
              on[n] = value;
          }
        int[] result = numbers(on);
        if (result.length == 0)
          controllerListeners.remove(entry);
        return result;
      }
  }

  public int[] addControllerEventListener(ControllerEventListener listener, int[] controllers)
  {
    return change(listener, controllers, true);
  }

  public int[] removeControllerEventListener(ControllerEventListener listener, int[] controllers)
  {
    return change(listener, controllers, false);
  }

  public void setMasterSyncMode(SyncMode mode)
  {
  }

  public SyncMode getMasterSyncMode()
  {
    return SyncMode.INTERNAL_CLOCK;
  }

  public SyncMode[] getMasterSyncModes()
  {
    return new SyncMode[] { SyncMode.INTERNAL_CLOCK };
  }

  public void setSlaveSyncMode(SyncMode mode)
  {
  }

  public SyncMode getSlaveSyncMode()
  {
    return SyncMode.NO_SYNC;
  }

  public SyncMode[] getSlaveSyncModes()
  {
    return new SyncMode[] { SyncMode.NO_SYNC };
  }
}

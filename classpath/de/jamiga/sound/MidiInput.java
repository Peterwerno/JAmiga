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

import java.util.List;
import java.util.Vector;

import javax.sound.midi.InvalidMidiDataException;
import javax.sound.midi.MidiDevice;
import javax.sound.midi.MidiMessage;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Receiver;
import javax.sound.midi.SysexMessage;
import javax.sound.midi.Transmitter;

/**
 * What comes from a keyboard or another instrument at the serial port. The
 * time of a message is when its first byte arrived, in microseconds since
 * the device was opened.
 */
final class MidiInput implements MidiDevice, Runnable
{
  /** There is one port, so only one of these at a time can be open */
  private static MidiInput current;

  private final Vector transmitters = new Vector();
  private boolean open;
  private Thread thread;
  /** E clock when it was opened */
  private long began;

  // ----- the message that is coming in, for the thread only -----

  private int status;
  private int need;
  private int first;
  private boolean second;
  private long time;
  private byte[] exclusive;
  private int length;

  public MidiDevice.Info getDeviceInfo()
  {
    return MidiProvider.INPUT;
  }

  public void open() throws MidiUnavailableException
  {
    synchronized (MidiInput.class)
      {
        if (open)
          return;
        if (current != null)
          throw new MidiUnavailableException("the MIDI input is open already");
        MidiPort.begin();
        current = this;
        open = true;
        began = MidiPort.clock();
        // (not a daemon: a program may end its main() and only listen)
        thread = new Thread(this, "MIDI input");
        thread.start();
      }
  }

  public void close()
  {
    Thread t;
    synchronized (MidiInput.class)
      {
        if (! open)
          return;
        open = false;
        t = thread;
        MidiPort.cancel();
      }
    // Its last message may still be on its way to a program
    if (t != Thread.currentThread())
      try
        {
          t.join(2000);
        }
      catch (InterruptedException e)
        {
          Thread.currentThread().interrupt();
        }
  }

  public boolean isOpen()
  {
    return open;
  }

  public long getMicrosecondPosition()
  {
    synchronized (MidiInput.class)
      {
        return open ? MidiPort.micros(MidiPort.clock() - began) : 0;
      }
  }

  public int getMaxReceivers()
  {
    return 0;
  }

  public int getMaxTransmitters()
  {
    return -1;
  }

  public Receiver getReceiver() throws MidiUnavailableException
  {
    throw new MidiUnavailableException("Receiver not available");
  }

  public Transmitter getTransmitter()
  {
    return new Output(false);
  }

  /** (Since Java 5) */
  public List getTransmitters()
  {
    return MidiProvider.list(transmitters);
  }

  public List getReceivers()
  {
    return MidiProvider.list(null);
  }

  /** For MidiSystem.getTransmitter(): closing it closes the device */
  Transmitter getOnlyTransmitter()
  {
    return new Output(true);
  }

  private final class Output implements Transmitter
  {
    private final boolean all;
    Receiver receiver;

    Output(boolean all)
    {
      this.all = all;
      transmitters.add(this);
    }

    public void setReceiver(Receiver r)
    {
      receiver = r;
    }

    public Receiver getReceiver()
    {
      return receiver;
    }

    public void close()
    {
      transmitters.remove(this);
      if (all)
        MidiInput.this.close();
    }
  }

  // ----- the thread -----

  public void run()
  {
    // Before the other threads: it has little to do, but that at once
    Synth.urgent(true);
    int[] data = new int[2 + 2 * 64];
    try
      {
        while (open)
          {
            int n = MidiPort.read(data);
            if (n < 0 && n != Audio.STOPPED)
              break;
            if (n == Audio.STOPPED && open)
              try
                {
                  // The VM may be about to end, and a thread ends in a wait
                  Thread.sleep(1);
                }
              catch (InterruptedException x)
                {
                }
            long now = MidiPort.join(data[0], data[1]);
            for (int i = 0; i < n && open; i++)
              {
                long age = data[1] - data[2 + 2 * i] & 0xffffffffL;
                take(data[3 + 2 * i], now - age, now);
              }
          }
      }
    finally
      {
        synchronized (MidiInput.class)
          {
            open = false;
            current = null;
            MidiPort.end();
          }
      }
  }

  private void take(int data, long when, long now)
  {
    if ((data & MidiPort.LOST) != 0)
      {
        // The rest of a message without its beginning is of no use
        status = 0;
        exclusive = null;
        data &= 255;
      }
    if (data >= 0xf8)
      {
        // Clock and others: even in the middle of another message
        if (data != 0xf9 && data != 0xfd)
          deliver(new MidiFile.Message(new byte[] { (byte) data }, 0), when, now);
        return;
      }
    if (data >= 0x80)
      {
        if (exclusive != null)
          {
            // (any other status ends it, too)
            byte[] e = add(0xf7);
            exclusive = null;
            SysexMessage m = new SysexMessage();
            try
              {
                m.setMessage(e, length);
                deliver(m, time, now);
              }
            catch (InvalidMidiDataException x)
              {
              }
          }
        status = data;
        second = false;
        time = when;
        if (data == 0xf0)
          {
            exclusive = new byte[128];
            length = 0;
            add(data);
          }
        else if (data == 0xf6)
          deliver(new MidiFile.Message(new byte[] { (byte) data }, 0), when, now);
        need = data < 0xf0 ? (data & 0xe0) == 0xc0 ? 1 : 2 : data == 0xf2 ? 2 : data == 0xf1 || data == 0xf3 ? 1 : 0;
        return;
      }
    if (exclusive != null)
      {
        add(data);
        return;
      }
    if (status == 0 || need == 0)
      return;
    if (! second)
      {
        // Without a status byte it is the same as before
        if (time == 0)
          time = when;
        first = data;
        if (need == 2)
          {
            second = true;
            return;
          }
      }
    second = false;
    byte[] b = new byte[need + 1];
    b[0] = (byte) status;
    b[1] = (byte) first;
    int packed = status | first << 8;
    if (need == 2)
      {
        b[2] = (byte) data;
        packed |= data << 16;
      }
    long t = time;
    time = 0;
    if (status >= 0xf0)
      status = packed = 0;
    deliver(new MidiFile.Message(b, packed), t, now);
  }

  private byte[] add(int data)
  {
    if (length == exclusive.length)
      {
        byte[] more = new byte[length * 2];
        System.arraycopy(exclusive, 0, more, 0, length);
        exclusive = more;
      }
    exclusive[length++] = (byte) data;
    return exclusive;
  }

  private void deliver(MidiMessage message, long when, long now)
  {
    long stamp = Math.max(0, MidiPort.micros(when - began));
    Object[] t = transmitters.toArray();
    for (int i = 0; i < t.length; i++)
      {
        Receiver r = ((Output) t[i]).receiver;
        if (r == null)
          continue;
        try
          {
            // A sequencer has another clock
            if (r instanceof MidiSequencer.Input)
              ((MidiSequencer.Input) r).record(message, MidiPort.micros(now - when));
            else
              r.send(message, stamp);
          }
        catch (RuntimeException e)
          {
            // An error in a program must not stop the input
            e.printStackTrace();
          }
      }
  }
}

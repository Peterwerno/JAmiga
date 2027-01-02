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

import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiDevice;
import javax.sound.midi.MidiMessage;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Receiver;
import javax.sound.midi.Transmitter;

/** Instruments at the serial port. Messages are sent at once */
final class MidiOutput implements MidiDevice
{
  private boolean open;
  private long began;
  /** Notes that were not ended: a bit for each one */
  private final int[] held = new int[16 * 4];
  private final Vector receivers = new Vector();

  public MidiDevice.Info getDeviceInfo()
  {
    return MidiProvider.OUTPUT;
  }

  public synchronized void open() throws MidiUnavailableException
  {
    if (open)
      return;
    MidiPort.begin();
    began = MidiPort.clock();
    open = true;
  }

  public synchronized void close()
  {
    if (! open)
      return;
    byte[] off = new byte[3];
    for (int i = 0; i < 16 * 128; i++)
      if ((held[i >> 5] & 1 << (i & 31)) != 0)
        {
          off[0] = (byte) (0x80 | i >> 7);
          off[1] = (byte) (i & 127);
          MidiPort.send(off);
        }
    java.util.Arrays.fill(held, 0);
    open = false;
    MidiPort.end();
  }

  public boolean isOpen()
  {
    return open;
  }

  public synchronized long getMicrosecondPosition()
  {
    return open ? MidiPort.micros(MidiPort.clock() - began) : 0;
  }

  public int getMaxReceivers()
  {
    return -1;
  }

  public int getMaxTransmitters()
  {
    return 0;
  }

  public Receiver getReceiver()
  {
    return new Input();
  }

  public Transmitter getTransmitter() throws MidiUnavailableException
  {
    throw new MidiUnavailableException("Transmitter not available");
  }

  /** (Since Java 5) */
  public List getTransmitters()
  {
    return MidiProvider.list(null);
  }

  public List getReceivers()
  {
    return MidiProvider.list(receivers);
  }

  /** Keeps in mind which notes sound */
  static void note(int[] held, byte[] m)
  {
    int kind = m.length < 3 ? 0 : m[0] & 0xf0;
    int i = (m[0] & 15) << 2 | (m.length > 1 ? m[1] >> 5 & 3 : 0);
    if (kind == 0x90 && m[2] != 0)
      held[i] |= 1 << (m[1] & 31);
    else if (kind == 0x80 || kind == 0x90)
      held[i] &= ~(1 << (m[1] & 31));
    else if (kind == 0xb0 && (m[1] == 120 || m[1] == 123))
      for (int j = 0; j < 4; j++)
        held[(m[0] & 15) << 2 | j] = 0;
  }

  private synchronized void send(byte[] m)
  {
    if (! open || m.length == 0)
      return;
    note(held, m);
    if ((m[0] & 255) == 0xf7)
      {
        // The rest of a system exclusive message
        byte[] rest = new byte[m.length - 1];
        System.arraycopy(m, 1, rest, 0, rest.length);
        m = rest;
      }
    MidiPort.send(m);
  }

  private final class Input implements Receiver
  {
    private boolean closed;

    Input()
    {
      receivers.add(this);
    }

    public void send(MidiMessage message, long timeStamp)
    {
      if (closed)
        throw new IllegalStateException("Receiver is not open");
      if (! (message instanceof MetaMessage))
        MidiOutput.this.send(message.getMessage());
    }

    public void close()
    {
      closed = true;
      receivers.remove(this);
    }
  }
}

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

import javax.sound.midi.Instrument;
import javax.sound.midi.MidiChannel;
import javax.sound.midi.MidiDevice;
import javax.sound.midi.MidiMessage;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Patch;
import javax.sound.midi.Receiver;
import javax.sound.midi.Soundbank;
import javax.sound.midi.Synthesizer;
import javax.sound.midi.Transmitter;
import javax.sound.midi.VoiceStatus;

/** The synthesizer. Its instruments are always there and cannot be changed */
final class MidiSynth implements Synthesizer
{
  final MidiEngine engine = new MidiEngine();
  private boolean open;
  private final MidiChannel[] channels = new MidiChannel[16];
  private final Vector receivers = new Vector();

  public MidiDevice.Info getDeviceInfo()
  {
    return MidiProvider.SYNTHESIZER;
  }

  public void open() throws MidiUnavailableException
  {
    synchronized (MidiEngine.LOCK)
      {
        if (open)
          return;
        engine.open();
        open = true;
      }
  }

  public void close()
  {
    synchronized (MidiEngine.LOCK)
      {
        if (! open)
          return;
        open = false;
        engine.close();
      }
  }

  public boolean isOpen()
  {
    return open;
  }

  public long getMicrosecondPosition()
  {
    synchronized (MidiEngine.LOCK)
      {
        return open ? engine.audible() * 1000000 / engine.rate : 0;
      }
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
    return new Input(this, false);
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

  /** Where a program or a sequencer sends its messages */
  static final class Input implements Receiver
  {
    final MidiSynth synth;
    private final boolean all;
    private boolean closed;

    /** all: closes the synthesizer, too */
    Input(MidiSynth synth, boolean all)
    {
      this.synth = synth;
      this.all = all;
      synth.receivers.add(this);
    }

    /** (There is no other time than now) */
    public void send(MidiMessage message, long timeStamp)
    {
      if (closed)
        throw new IllegalStateException("Receiver is closed");
      int m = MidiEngine.pack(message);
      if (m != 0)
        synth.engine.message(m);
    }

    public void close()
    {
      if (closed)
        return;
      closed = true;
      synth.receivers.remove(this);
      if (all)
        synth.close();
    }
  }

  public int getMaxPolyphony()
  {
    int n = engine.voices();
    return n == 0 ? 32 : n;
  }

  public long getLatency()
  {
    return 120000;
  }

  public synchronized MidiChannel[] getChannels()
  {
    if (channels[0] == null)
      for (int i = 0; i < 16; i++)
        channels[i] = new Channel(i);
    return (MidiChannel[]) channels.clone();
  }

  public VoiceStatus[] getVoiceStatus()
  {
    int[] data = new int[32];
    int n = engine.status(data);
    VoiceStatus[] result = new VoiceStatus[n];
    for (int i = 0; i < n; i++)
      {
        VoiceStatus v = result[i] = new VoiceStatus();
        if (data[i] == 0)
          continue;
        v.active = true;
        v.channel = data[i] >> 24 & 15;
        v.program = data[i] >> 16 & 127;
        v.note = data[i] >> 8 & 127;
        v.volume = data[i] & 127;
      }
    return result;
  }

  public boolean isSoundbankSupported(Soundbank soundbank)
  {
    return soundbank == GeneralMidi.BANK;
  }

  private static boolean mine(Instrument instrument)
  {
    if (instrument.getSoundbank() != GeneralMidi.BANK)
      throw new IllegalArgumentException("Unsupported instrument: " + instrument);
    return true;
  }

  public boolean loadInstrument(Instrument instrument)
  {
    return mine(instrument);
  }

  public void unloadInstrument(Instrument instrument)
  {
    mine(instrument);
  }

  public boolean remapInstrument(Instrument from, Instrument to)
  {
    return false;
  }

  public Soundbank getDefaultSoundbank()
  {
    return GeneralMidi.BANK;
  }

  public Instrument[] getAvailableInstruments()
  {
    return GeneralMidi.BANK.getInstruments();
  }

  public Instrument[] getLoadedInstruments()
  {
    return open ? getAvailableInstruments() : new Instrument[0];
  }

  public boolean loadAllInstruments(Soundbank soundbank)
  {
    return loadInstruments(soundbank, null);
  }

  public void unloadAllInstruments(Soundbank soundbank)
  {
  }

  public boolean loadInstruments(Soundbank soundbank, Patch[] patches)
  {
    if (! isSoundbankSupported(soundbank))
      throw new IllegalArgumentException("Unsupported soundbank: " + soundbank);
    return true;
  }

  public void unloadInstruments(Soundbank soundbank, Patch[] patches)
  {
  }

  /** What a program plays directly */
  private final class Channel implements MidiChannel
  {
    private final int number;
    private boolean mute;
    private boolean solo;
    /** The volume that comes back after a mute */
    private int volume = -1;

    Channel(int number)
    {
      this.number = number;
    }

    private void send(int command, int a, int b)
    {
      // As in the JDK wrong numbers do nothing
      if (((a | b) & ~127) == 0)
        engine.message(command | number | a << 8 | b << 16);
    }

    public void noteOn(int note, int velocity)
    {
      send(0x90, note, velocity);
    }

    public void noteOff(int note, int velocity)
    {
      send(0x80, note, velocity);
    }

    public void noteOff(int note)
    {
      send(0x80, note, 0);
    }

    public void setPolyPressure(int note, int pressure)
    {
    }

    public int getPolyPressure(int note)
    {
      return 0;
    }

    public void setChannelPressure(int pressure)
    {
      send(0xd0, pressure, 0);
    }

    public int getChannelPressure()
    {
      return engine.get(number, Synth.PRESSURE);
    }

    public void controlChange(int controller, int value)
    {
      synchronized (MidiEngine.LOCK)
        {
          if (controller == 7 && volume >= 0)
            volume = value & 127;
          else
            send(0xb0, controller, value);
        }
    }

    public int getController(int controller)
    {
      return (controller & ~127) != 0 ? 0 : controller == 7 && volume >= 0 ? volume : engine.get(number, controller);
    }

    public void programChange(int program)
    {
      send(0xc0, program, 0);
    }

    public void programChange(int bank, int program)
    {
      send(0xb0, 0, bank >> 7);
      send(0xb0, 32, bank & 127);
      programChange(program);
    }

    public int getProgram()
    {
      return engine.get(number, Synth.PROGRAM);
    }

    public void setPitchBend(int bend)
    {
      if ((bend & ~0x3fff) == 0)
        send(0xe0, bend & 127, bend >> 7);
    }

    public int getPitchBend()
    {
      return engine.isOpen() ? engine.get(number, Synth.BEND) : 8192;
    }

    public void resetAllControllers()
    {
      send(0xb0, 121, 0);
    }

    public void allNotesOff()
    {
      send(0xb0, 123, 0);
    }

    public void allSoundOff()
    {
      send(0xb0, 120, 0);
    }

    public boolean localControl(boolean on)
    {
      return false;
    }

    public void setMono(boolean on)
    {
    }

    public boolean getMono()
    {
      return false;
    }

    public void setOmni(boolean on)
    {
    }

    public boolean getOmni()
    {
      return false;
    }

    /** Muted, or another channel is solo: the volume is 0 */
    private void update(boolean silent)
    {
      if (silent == volume >= 0)
        return;
      if (silent)
        {
          int v = engine.get(number, 7);
          send(0xb0, 7, 0);
          volume = v;
        }
      else
        {
          int v = volume;
          volume = -1;
          send(0xb0, 7, v);
        }
    }

    private void updateAll()
    {
      boolean any = false;
      for (int i = 0; i < 16; i++)
        any |= ((Channel) channels[i]).solo;
      for (int i = 0; i < 16; i++)
        {
          Channel c = (Channel) channels[i];
          c.update(c.mute || any && ! c.solo);
        }
    }

    public void setMute(boolean on)
    {
      synchronized (MidiEngine.LOCK)
        {
          mute = on;
          updateAll();
        }
    }

    public boolean getMute()
    {
      return mute;
    }

    public void setSolo(boolean on)
    {
      synchronized (MidiEngine.LOCK)
        {
          solo = on;
          updateAll();
        }
    }

    public boolean getSolo()
    {
      return solo;
    }
  }
}

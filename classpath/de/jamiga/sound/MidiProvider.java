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

import java.util.ArrayList;
import java.util.Collection;
import java.util.Collections;
import java.util.List;

import javax.sound.midi.MidiDevice;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Receiver;
import javax.sound.midi.Sequencer;
import javax.sound.midi.Transmitter;
import javax.sound.midi.spi.MidiDeviceProvider;

/** The devices of JAmiga: a synthesizer, a sequencer and the serial port with a MIDI interface */
public final class MidiProvider extends MidiDeviceProvider
{
  private static final class Info extends MidiDevice.Info
  {
    Info(String name, String description)
    {
      super(name, "Peter Werno", description, "1.0");
    }
  }

  static final MidiDevice.Info SYNTHESIZER = new Info("JAmiga Synthesizer", "Software synthesizer for audio.device");
  static final MidiDevice.Info SEQUENCER = new Info("JAmiga Sequencer", "Software sequencer");
  static final MidiDevice.Info INPUT = new Info("Serial MIDI In", "MIDI interface at the serial port, input");
  static final MidiDevice.Info OUTPUT = new Info("Serial MIDI Out", "MIDI interface at the serial port, output");

  public MidiDevice.Info[] getDeviceInfo()
  {
    return new MidiDevice.Info[] { SEQUENCER, SYNTHESIZER, INPUT, OUTPUT };
  }

  public MidiDevice getDevice(MidiDevice.Info info)
  {
    if (info == SYNTHESIZER)
      return new MidiSynth();
    if (info == SEQUENCER)
      return new MidiSequencer(false);
    if (info == INPUT)
      return new MidiInput();
    if (info == OUTPUT)
      return new MidiOutput();
    throw new IllegalArgumentException("MIDI device " + info + " not supported by this provider");
  }

  /** What getTransmitters() and getReceivers() give; null: there are none */
  static List list(Collection open)
  {
    return open == null ? Collections.EMPTY_LIST : Collections.unmodifiableList(new ArrayList(open));
  }

  /** For MidiSystem.getSequencer(): with a synthesizer of its own or without one */
  public static Sequencer getSequencer(boolean connected)
  {
    return new MidiSequencer(connected);
  }

  /** For MidiSystem.getReceiver(): closing it closes the synthesizer */
  public static Receiver getReceiver() throws MidiUnavailableException
  {
    MidiSynth synth = new MidiSynth();
    synth.open();
    return new MidiSynth.Input(synth, true);
  }

  /** For MidiSystem.getTransmitter(): closing it closes the input */
  public static Transmitter getTransmitter() throws MidiUnavailableException
  {
    MidiInput input = new MidiInput();
    input.open();
    return input.getOnlyTransmitter();
  }
}

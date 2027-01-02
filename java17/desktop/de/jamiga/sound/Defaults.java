/*
 * File:    java17/desktop/de/jamiga/sound/Defaults.java
 * Project: JAmiga
 *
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
 *
 */


package de.jamiga.sound;

import com.sun.media.sound.JDK13Services;

import javax.sound.midi.MidiDevice;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Receiver;
import javax.sound.midi.Sequencer;
import javax.sound.midi.Synthesizer;
import javax.sound.midi.Transmitter;

/**
 * MidiSystem of OpenJDK asks here (ci/java17-classes.sh puts that in) for what
 * it opens itself: a device of JAmiga is closed again with the receiver or
 * transmitter, and its sequencer opens the synthesizer only when it needs it.
 */
public final class Defaults {
    private Defaults() {
    }

    /**
     * What getReceiver() looks for. OpenJDK takes a MIDI port before a
     * synthesizer, but every Amiga has a serial port, mostly with nothing
     * behind it. The properties javax.sound.midi.Receiver still choose it.
     */
    public static Class<?> receiverKind() {
        return JDK13Services.getDefaultProviderClassName(Receiver.class) == null
            && JDK13Services.getDefaultInstanceName(Receiver.class) == null ? Synthesizer.class : Receiver.class;
    }

    public static Receiver receiver(MidiDevice device) throws MidiUnavailableException {
        if (device instanceof MidiSynth || device instanceof MidiOutput)
            device.open();
        return device instanceof MidiSynth ? new MidiSynth.Input((MidiSynth) device, true) : device.getReceiver();
    }

    public static Transmitter transmitter(MidiDevice device) throws MidiUnavailableException {
        if (!(device instanceof MidiInput))
            return device.getTransmitter();
        device.open();
        return ((MidiInput) device).getOnlyTransmitter();
    }

    /** With a synthesizer of its own; null: it is not one of JAmiga */
    public static Sequencer connected(Sequencer sequencer) {
        return sequencer instanceof MidiSequencer ? MidiProvider.getSequencer(true) : null;
    }
}

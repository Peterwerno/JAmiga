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

import java.util.StringTokenizer;

import javax.sound.midi.Instrument;
import javax.sound.midi.Patch;
import javax.sound.midi.Soundbank;
import javax.sound.midi.SoundbankResource;

/** The names of the instruments, for programs that show them */
final class GeneralMidi implements Soundbank
{
  static final GeneralMidi BANK = new GeneralMidi();

  private static final String NAMES = ""
    + "Acoustic Grand Piano;Bright Acoustic Piano;Electric Grand Piano;Honky-tonk Piano;"
    + "Electric Piano 1;Electric Piano 2;Harpsichord;Clavi;"
    + "Celesta;Glockenspiel;Music Box;Vibraphone;"
    + "Marimba;Xylophone;Tubular Bells;Dulcimer;"
    + "Drawbar Organ;Percussive Organ;Rock Organ;Church Organ;"
    + "Reed Organ;Accordion;Harmonica;Tango Accordion;"
    + "Acoustic Guitar (nylon);Acoustic Guitar (steel);Electric Guitar (jazz);Electric Guitar (clean);"
    + "Electric Guitar (muted);Overdriven Guitar;Distortion Guitar;Guitar Harmonics;"
    + "Acoustic Bass;Electric Bass (finger);Electric Bass (pick);Fretless Bass;"
    + "Slap Bass 1;Slap Bass 2;Synth Bass 1;Synth Bass 2;"
    + "Violin;Viola;Cello;Contrabass;"
    + "Tremolo Strings;Pizzicato Strings;Orchestral Harp;Timpani;"
    + "String Ensemble 1;String Ensemble 2;SynthStrings 1;SynthStrings 2;"
    + "Choir Aahs;Voice Oohs;Synth Voice;Orchestra Hit;"
    + "Trumpet;Trombone;Tuba;Muted Trumpet;"
    + "French Horn;Brass Section;SynthBrass 1;SynthBrass 2;"
    + "Soprano Sax;Alto Sax;Tenor Sax;Baritone Sax;"
    + "Oboe;English Horn;Bassoon;Clarinet;"
    + "Piccolo;Flute;Recorder;Pan Flute;"
    + "Blown Bottle;Shakuhachi;Whistle;Ocarina;"
    + "Lead 1 (square);Lead 2 (sawtooth);Lead 3 (calliope);Lead 4 (chiff);"
    + "Lead 5 (charang);Lead 6 (voice);Lead 7 (fifths);Lead 8 (bass + lead);"
    + "Pad 1 (new age);Pad 2 (warm);Pad 3 (polysynth);Pad 4 (choir);"
    + "Pad 5 (bowed);Pad 6 (metallic);Pad 7 (halo);Pad 8 (sweep);"
    + "FX 1 (rain);FX 2 (soundtrack);FX 3 (crystal);FX 4 (atmosphere);"
    + "FX 5 (brightness);FX 6 (goblins);FX 7 (echoes);FX 8 (sci-fi);"
    + "Sitar;Banjo;Shamisen;Koto;"
    + "Kalimba;Bag pipe;Fiddle;Shanai;"
    + "Tinkle Bell;Agogo;Steel Drums;Woodblock;"
    + "Taiko Drum;Melodic Tom;Synth Drum;Reverse Cymbal;"
    + "Guitar Fret Noise;Breath Noise;Seashore;Bird Tweet;"
    + "Telephone Ring;Helicopter;Applause;Gunshot;";

  private Instrument[] instruments;

  private GeneralMidi()
  {
  }

  private static final class Sound extends Instrument
  {
    Sound(Soundbank bank, int program, String name)
    {
      super(bank, new Patch(0, program), name, null);
    }

    public Object getData()
    {
      return null;
    }

    public String toString()
    {
      return "Instrument: " + getName() + " bank #0 preset #" + getPatch().getProgram();
    }
  }

  public String getName()
  {
    return "JAmiga General MIDI";
  }

  public String getVersion()
  {
    return "1.0";
  }

  public String getVendor()
  {
    return "Peter Werno";
  }

  public String getDescription()
  {
    return "Sounds that are made by the synthesizer itself";
  }

  public SoundbankResource[] getResources()
  {
    return new SoundbankResource[0];
  }

  public synchronized Instrument[] getInstruments()
  {
    if (instruments == null)
      {
        instruments = new Instrument[128];
        StringTokenizer t = new StringTokenizer(NAMES, ";");
        for (int i = 0; i < 128; i++)
          instruments[i] = new Sound(this, i, t.nextToken());
      }
    return (Instrument[]) instruments.clone();
  }

  public Instrument getInstrument(Patch patch)
  {
    int program = patch.getProgram();
    return patch.getBank() != 0 || program < 0 || program > 127 ? null : getInstruments()[program];
  }
}

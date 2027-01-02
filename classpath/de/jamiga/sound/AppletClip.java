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

import java.applet.AudioClip;

import java.io.IOException;

import java.net.URL;

import javax.sound.midi.InvalidMidiDataException;
import javax.sound.midi.MetaEventListener;
import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiSystem;
import javax.sound.midi.MidiUnavailableException;
import javax.sound.midi.Sequence;
import javax.sound.midi.Sequencer;

import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.Clip;
import javax.sound.sampled.LineUnavailableException;
import javax.sound.sampled.UnsupportedAudioFileException;

/**
 * The simple sounds of java.applet, made by Applet.newAudioClip(), also music
 * in MIDI files. The file is read when the sound is played for the first time. As usual, nothing
 * tells the program if that fails.
 */
public final class AppletClip implements AudioClip, MetaEventListener, Runnable
{
  private final URL url;
  private Clip clip;
  private Sequencer music;
  private Sequence sequence;
  private boolean failed;

  public AppletClip(URL url)
  {
    this.url = url;
  }

  private boolean load()
  {
    if (failed)
      return clip != null || music != null;
    failed = true;
    try
      {
        AudioInputStream in = AudioSystem.getAudioInputStream(url);
        try
          {
            Clip c = AudioSystem.getClip();
            c.open(in);
            clip = c;
          }
        finally
          {
            in.close();
          }
      }
    catch (IOException e)
      {
      }
    catch (UnsupportedAudioFileException e)
      {
        loadMusic();
      }
    catch (LineUnavailableException e)
      {
      }
    catch (IllegalArgumentException e)
      {
      }
    return clip != null || music != null;
  }

  private void loadMusic()
  {
    try
      {
        sequence = MidiSystem.getSequence(url);
        music = MidiSystem.getSequencer();
        music.addMetaEventListener(this);
      }
    catch (IOException e)
      {
      }
    catch (InvalidMidiDataException e)
      {
      }
    catch (MidiUnavailableException e)
      {
      }
  }

  private void playMusic(int loops)
  {
    try
      {
        if (music.isOpen())
          music.stop();
        else
          {
            music.open();
            music.setSequence(sequence);
          }
        music.setTickPosition(0);
        music.setLoopCount(loops);
        music.start();
      }
    catch (InvalidMidiDataException e)
      {
      }
    catch (MidiUnavailableException e)
      {
      }
  }

  /** An open sequencer would keep the program from ending */
  public void meta(MetaMessage message)
  {
    if (message.getType() == 0x2f)
      new Thread(this, "end of the music").start();
  }

  /** The last notes may still be heard */
  public void run()
  {
    try
      {
        Thread.sleep(1000);
      }
    catch (InterruptedException e)
      {
      }
    synchronized (this)
      {
        if (! music.isRunning())
          music.close();
      }
  }

  public synchronized void play()
  {
    if (! load())
      return;
    if (music != null)
      {
        playMusic(0);
        return;
      }
    clip.stop();
    clip.setFramePosition(0);
    clip.start();
  }

  public synchronized void loop()
  {
    if (! load())
      return;
    if (music != null)
      {
        playMusic(Sequencer.LOOP_CONTINUOUSLY);
        return;
      }
    clip.stop();
    clip.setFramePosition(0);
    clip.loop(Clip.LOOP_CONTINUOUSLY);
  }

  public synchronized void stop()
  {
    if (clip != null)
      clip.stop();
    if (music != null)
      music.close();
  }
}

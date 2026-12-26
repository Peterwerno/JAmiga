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

import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.Clip;
import javax.sound.sampled.LineUnavailableException;
import javax.sound.sampled.UnsupportedAudioFileException;

/**
 * The simple sounds of java.applet, made by Applet.newAudioClip(). The file
 * is read when the sound is played for the first time. As usual, nothing
 * tells the program if that fails.
 */
public final class AppletClip implements AudioClip
{
  private final URL url;
  private Clip clip;
  private boolean failed;

  public AppletClip(URL url)
  {
    this.url = url;
  }

  private boolean load()
  {
    if (clip != null || failed)
      return clip != null;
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
      }
    catch (LineUnavailableException e)
      {
      }
    catch (IllegalArgumentException e)
      {
      }
    return clip != null;
  }

  public synchronized void play()
  {
    if (! load())
      return;
    clip.stop();
    clip.setFramePosition(0);
    clip.start();
  }

  public synchronized void loop()
  {
    if (! load())
      return;
    clip.stop();
    clip.setFramePosition(0);
    clip.loop(Clip.LOOP_CONTINUOUSLY);
  }

  public synchronized void stop()
  {
    if (clip != null)
      clip.stop();
  }
}

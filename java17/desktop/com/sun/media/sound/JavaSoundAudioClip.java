/*
 * File:    java17/desktop/com/sun/media/sound/JavaSoundAudioClip.java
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


package com.sun.media.sound;

import de.jamiga.sound.AppletClip;

import java.applet.AudioClip;
import java.net.URL;
import java.net.URLConnection;

/**
 * Applet.newAudioClip() and URL.getContent() of OpenJDK use the class with this
 * name. That of OpenJDK can only use clips of its own mixer and would stream
 * everything else, with a thread for each sound.
 */
@SuppressWarnings({"deprecation", "removal"})
public final class JavaSoundAudioClip implements AudioClip {
    private final AppletClip clip;

    private JavaSoundAudioClip(URL url) {
        clip = new AppletClip(url);
    }

    public static JavaSoundAudioClip create(URL url) {
        return new JavaSoundAudioClip(url);
    }

    public static JavaSoundAudioClip create(URLConnection connection) {
        return new JavaSoundAudioClip(connection.getURL());
    }

    @Override
    public void play() {
        clip.play();
    }

    @Override
    public void loop() {
        clip.loop();
    }

    @Override
    public void stop() {
        clip.stop();
    }
}

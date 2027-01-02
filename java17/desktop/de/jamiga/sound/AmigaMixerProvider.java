/*
 * File:    java17/desktop/de/jamiga/sound/AmigaMixerProvider.java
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

import javax.sound.sampled.Mixer;
import javax.sound.sampled.spi.MixerProvider;

/** AudioSystem of OpenJDK finds audio.device (or AHI) with this */
public final class AmigaMixerProvider extends MixerProvider {
    @Override
    public Mixer.Info[] getMixerInfo() {
        return new Mixer.Info[] { AmigaMixer.get().getMixerInfo() };
    }

    @Override
    public Mixer getMixer(Mixer.Info info) {
        // (null: the usual one)
        if (info != null && !info.equals(AmigaMixer.get().getMixerInfo()))
            throw new IllegalArgumentException("Mixer " + info + " not supported by this provider");
        return AmigaMixer.get();
    }
}

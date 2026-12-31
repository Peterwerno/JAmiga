/*
 * File:    java17/desktop/sun/awt/PlatformGraphicsInfo.java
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

package sun.awt;

import java.awt.GraphicsEnvironment;
import java.awt.Toolkit;

/**
 * Where java.awt finds what belongs to the system (in place of the class for
 * X11 with the same name).
 */
public final class PlatformGraphicsInfo {
    private PlatformGraphicsInfo() {
    }

    public static GraphicsEnvironment createGE() {
        return new sun.awt.amiga.AmigaGraphicsEnvironment();
    }

    public static Toolkit createToolkit() {
        return new sun.awt.amiga.AmigaToolkit();
    }

    public static boolean getDefaultHeadlessProperty() {
        return !sun.awt.amiga.Intuition.available();
    }

    public static String getDefaultHeadlessMessage() {
        return "\nThere is no screen with true colours for windows.";
    }
}

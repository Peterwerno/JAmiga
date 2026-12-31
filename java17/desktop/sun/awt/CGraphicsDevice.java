/*
 * File:    java17/desktop/sun/awt/CGraphicsDevice.java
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

import java.awt.GraphicsConfiguration;
import java.awt.GraphicsDevice;
import java.awt.Insets;
import sun.awt.amiga.AmigaGraphicsConfig;

/**
 * The screen. (sun.lwawt, which has the parts of windows and components that
 * do not depend on the system, wants a class with this name.)
 */
public final class CGraphicsDevice extends GraphicsDevice {
    private final AmigaGraphicsConfig config = new AmigaGraphicsConfig(this);

    /** (so that sun.java2d.metal.MTLRenderQueue is used, which does nothing) */
    public static boolean usingMetalPipeline() {
        return true;
    }

    /** What is not free for windows: the title bar of the screen. */
    public Insets getScreenInsets() {
        return new Insets(sun.awt.amiga.Intuition.screen()[3], 0, 0, 0);
    }

    @Override
    public int getType() {
        return TYPE_RASTER_SCREEN;
    }

    @Override
    public String getIDstring() {
        return "Workbench";
    }

    @Override
    public GraphicsConfiguration[] getConfigurations() {
        return new GraphicsConfiguration[] { config };
    }

    @Override
    public GraphicsConfiguration getDefaultConfiguration() {
        return config;
    }
}

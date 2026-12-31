/*
 * File:    java17/desktop/sun/awt/amiga/AmigaGraphicsEnvironment.java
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

package sun.awt.amiga;

import java.awt.GraphicsDevice;
import java.awt.GraphicsEnvironment;
import java.awt.HeadlessException;
import sun.awt.CGraphicsDevice;
import sun.awt.image.SunVolatileImage;
import sun.awt.image.VolatileSurfaceManager;
import sun.java2d.SunGraphicsEnvironment;
import sun.java2d.SurfaceData;
import sun.java2d.SurfaceManagerFactory;

/** One screen, and all pictures are in normal memory. */
public final class AmigaGraphicsEnvironment extends SunGraphicsEnvironment {
    static {
        SurfaceManagerFactory.setInstance(new SurfaceManagerFactory() {
            @Override
            public VolatileSurfaceManager createVolatileManager(SunVolatileImage image, Object context) {
                return new InMemory(image, context);
            }
        });
    }

    private static final class InMemory extends VolatileSurfaceManager {
        InMemory(SunVolatileImage image, Object context) {
            super(image, context);
        }

        @Override
        protected boolean isAccelerationEnabled() {
            return false;
        }

        @Override
        protected SurfaceData initAcceleratedSurface() {
            return null;
        }
    }

    @Override
    protected int getNumScreens() {
        return 1;
    }

    @Override
    protected GraphicsDevice makeScreenDevice(int number) {
        return new CGraphicsDevice();
    }

    @Override
    public synchronized GraphicsDevice[] getScreenDevices() {
        if (GraphicsEnvironment.isHeadless()) throw new HeadlessException();
        return super.getScreenDevices();
    }

    @Override
    public boolean isDisplayLocal() {
        return true;
    }
}

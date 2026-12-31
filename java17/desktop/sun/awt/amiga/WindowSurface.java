/*
 * File:    java17/desktop/sun/awt/amiga/WindowSurface.java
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

import java.awt.GraphicsConfiguration;
import java.awt.Rectangle;
import java.awt.image.BufferedImage;
import java.awt.image.DataBufferInt;
import java.awt.image.Raster;
import sun.awt.image.BufImgSurfaceData;
import sun.awt.image.IntegerInterleavedRaster;
import sun.java2d.StateTrackable;
import sun.java2d.SurfaceData;
import sun.java2d.loops.SurfaceType;

/** The pixels of a window, with those that the borders are on. */
final class WindowSurface extends BufImgSurfaceData {
    private final AmigaWindow window;
    private final int width, height;

    WindowSurface(AmigaWindow window, int width, int height) {
        this(window, new BufferedImage(width, height, BufferedImage.TYPE_INT_RGB));
    }

    private WindowSurface(AmigaWindow window, BufferedImage image) {
        super(image.getRaster().getDataBuffer(), image, SurfaceType.IntRgb, 1, 1);
        this.window = window;
        width = image.getWidth();
        height = image.getHeight();
        IntegerInterleavedRaster raster = (IntegerInterleavedRaster) image.getRaster();
        DataBufferInt data = (DataBufferInt) raster.getDataBuffer();
        // (stealing the array would mark the picture as one that changes at any time: it does)
        initRaster(data.getData(), 0, 0, width, height, 4, raster.getScanlineStride() * 4, null);
        initSolidLoops();
    }

    @Override
    public SurfaceData getReplacement() {
        return window.getScreenSurface();
    }

    @Override
    public GraphicsConfiguration getDeviceConfiguration() {
        return window.getGraphicsDevice().getDefaultConfiguration();
    }

    @Override
    public Raster getRaster(int x, int y, int w, int h) {
        Intuition.touch(this, x, y, w, h);
        return super.getRaster(x, y, w, h);
    }

    @Override
    public Rectangle getBounds() {
        return new Rectangle(width, height);
    }

    @Override
    public Object getDestination() {
        return window.getPeer().getTarget();
    }
}

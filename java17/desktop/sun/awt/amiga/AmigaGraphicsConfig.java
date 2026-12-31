/*
 * File:    java17/desktop/sun/awt/amiga/AmigaGraphicsConfig.java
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

import java.awt.AWTException;
import java.awt.BufferCapabilities;
import java.awt.Component;
import java.awt.Graphics;
import java.awt.GraphicsConfiguration;
import java.awt.GraphicsDevice;
import java.awt.Image;
import java.awt.ImageCapabilities;
import java.awt.Rectangle;
import java.awt.Transparency;
import java.awt.geom.AffineTransform;
import java.awt.image.BufferedImage;
import java.awt.image.ColorModel;
import java.awt.image.DirectColorModel;
import java.awt.image.WritableRaster;
import sun.awt.image.OffScreenImage;
import sun.lwawt.LWComponentPeer;
import sun.lwawt.LWGraphicsConfig;

/** Pixels are 0x00RRGGBB, whatever the screen has. */
public final class AmigaGraphicsConfig extends GraphicsConfiguration implements LWGraphicsConfig {
    private static final ColorModel OPAQUE = new DirectColorModel(24, 0xff0000, 0xff00, 0xff);

    private final GraphicsDevice device;

    public AmigaGraphicsConfig(GraphicsDevice device) {
        this.device = device;
    }

    @Override
    public GraphicsDevice getDevice() {
        return device;
    }

    @Override
    public ColorModel getColorModel() {
        return OPAQUE;
    }

    @Override
    public ColorModel getColorModel(int transparency) {
        switch (transparency) {
        case Transparency.OPAQUE:
            return OPAQUE;
        case Transparency.BITMASK:
            return new DirectColorModel(25, 0xff0000, 0xff00, 0xff, 0x1000000);
        case Transparency.TRANSLUCENT:
            return ColorModel.getRGBdefault();
        default:
            return null;
        }
    }

    @Override
    public AffineTransform getDefaultTransform() {
        return new AffineTransform();
    }

    @Override
    public AffineTransform getNormalizingTransform() {
        return new AffineTransform();
    }

    @Override
    public Rectangle getBounds() {
        int[] screen = Intuition.screen();
        return new Rectangle(0, 0, screen[0], screen[1]);
    }

    @Override
    public int getMaxTextureWidth() {
        return Integer.MAX_VALUE;
    }

    @Override
    public int getMaxTextureHeight() {
        return Integer.MAX_VALUE;
    }

    @Override
    public void assertOperationSupported(int buffers, BufferCapabilities caps) throws AWTException {
        if (buffers > 2) throw new AWTException("Only double buffering is supported");
        if (caps.getFlipContents() == BufferCapabilities.FlipContents.PRIOR) {
            throw new AWTException("FlipContents.PRIOR is not supported");
        }
    }

    @Override
    public Image createBackBuffer(LWComponentPeer<?, ?> peer) {
        Rectangle r = peer.getBounds();
        return new BufferedImage(Math.max(1, r.width), Math.max(1, r.height), BufferedImage.TYPE_INT_RGB);
    }

    @Override
    public void destroyBackBuffer(Image buffer) {
        if (buffer != null) buffer.flush();
    }

    @Override
    public void flip(LWComponentPeer<?, ?> peer, Image buffer, int x1, int y1, int x2, int y2,
                     BufferCapabilities.FlipContents action) {
        Graphics g = peer.getGraphics();
        if (g == null) return;
        try {
            g.drawImage(buffer, x1, y1, x2, y2, x1, y1, x2, y2, null);
        } finally {
            g.dispose();
        }
        if (action == BufferCapabilities.FlipContents.BACKGROUND) {
            Graphics b = buffer.getGraphics();
            b.setColor(peer.getBackground());
            b.fillRect(0, 0, buffer.getWidth(null), buffer.getHeight(null));
            b.dispose();
        }
    }

    @Override
    public Image createAcceleratedImage(Component target, int width, int height) {
        WritableRaster raster = OPAQUE.createCompatibleWritableRaster(width, height);
        return new OffScreenImage(target, OPAQUE, raster, OPAQUE.isAlphaPremultiplied());
    }

    @Override
    public ImageCapabilities getImageCapabilities() {
        return new ImageCapabilities(false);
    }
}

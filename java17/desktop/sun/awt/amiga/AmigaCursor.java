/*
 * File:    java17/desktop/sun/awt/amiga/AmigaCursor.java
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

import java.awt.Cursor;
import java.awt.Graphics2D;
import java.awt.Image;
import java.awt.MediaTracker;
import java.awt.Point;
import java.awt.image.BufferedImage;
import java.awt.image.DataBufferInt;

/** A pointer that a program has drawn; at most 32 x 32 pixels. */
final class AmigaCursor extends Cursor {
    private static final long serialVersionUID = 1L;
    static final int SIZE = 32;

    private final transient BufferedImage picture;
    private final int hotX, hotY;

    AmigaCursor(Image image, Point hot, String name) {
        super(name);
        MediaTracker tracker = new MediaTracker(new java.awt.Component() { });
        tracker.addImage(image, 0);
        try {
            tracker.waitForAll();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        int w = image.getWidth(null), h = image.getHeight(null);
        picture = new BufferedImage(SIZE, SIZE, BufferedImage.TYPE_INT_ARGB);
        if (w > 0 && h > 0) {
            // (larger ones become smaller)
            Graphics2D g = picture.createGraphics();
            g.drawImage(image, 0, 0, Math.min(w, SIZE), Math.min(h, SIZE), null);
            g.dispose();
        }
        hotX = w > SIZE ? hot.x * SIZE / w : hot.x;
        hotY = h > SIZE ? hot.y * SIZE / h : hot.y;
    }

    int[] pixels() {
        return ((DataBufferInt) picture.getRaster().getDataBuffer()).getData();
    }

    int width() {
        return SIZE;
    }

    int height() {
        return SIZE;
    }

    int hotX() {
        return hotX;
    }

    int hotY() {
        return hotY;
    }
}

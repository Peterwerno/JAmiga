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

package de.jamiga.print;

import java.awt.Image;
import java.awt.image.PixelGrabber;

/** The pixels of a picture (0xAARRGGBB) */
final class Picture {
    final int[] pixels;
    final int width, height;
    /** No pixel lets the paper through */
    final boolean opaque;
    private Picture half;

    Picture(int[] pixels, int width, int height) {
        this.pixels = pixels;
        this.width = width;
        this.height = height;
        boolean o = true;
        for(int i = width * height; o && --i >= 0; ) o = pixels[i] >>> 24 == 255;
        opaque = o;
    }

    /** A part of an image, null if it cannot be loaded */
    static Picture of(Image image, int x, int y, int width, int height, java.awt.Color background) {
        int[] p = new int[width * height];
        try {
            if(!new PixelGrabber(image, x, y, width, height, p, 0, width).grabPixels()) return null;
        }
        catch(InterruptedException e) {
            Thread.currentThread().interrupt();
            return null;
        }
        if(background != null) {
            int b = background.getRGB();
            for(int i = 0; i < p.length; i++) if(p[i] >>> 24 != 255) p[i] = 0xFF000000 | mix(p[i], b, p[i] >>> 24);
        }
        return new Picture(p, width, height);
    }

    /** a of the first colour (0 - 255) and the rest of the second one */
    static int mix(int over, int under, int a) {
        a += a >> 7;
        int b = 256 - a;
        return ((over & 0xFF00FF) * a + (under & 0xFF00FF) * b >>> 8) & 0xFF00FF |
               ((over & 0xFF00) * a + (under & 0xFF00) * b >>> 8) & 0xFF00;
    }

    /** With an additional transparency, 0 - 255 */
    Picture faded(int alpha) {
        if(alpha >= 255) return this;
        int[] p = new int[width * height];
        for(int i = 0; i < p.length; i++) p[i] = pixels[i] & 0xFFFFFF | (pixels[i] >>> 24) * alpha / 255 << 24;
        return new Picture(p, width, height);
    }

    /** Half as wide and high, for smaller pictures without gaps */
    synchronized Picture half() {
        if(half == null) {
            int w = Math.max(1, width / 2), h = Math.max(1, height / 2), dx = width > 1 ? 1 : 0, dy = height > 1 ? width : 0;
            int[] p = new int[w * h];
            for(int y = 0, i = 0; y < h; y++)
                for(int x = 0, k = 2 * y * width; x < w; x++, k += 2) {
                    int a = pixels[k], b = pixels[k + dx], c = pixels[k + dy], d = pixels[k + dx + dy];
                    p[i++] = (((a >>> 24) + (b >>> 24) + (c >>> 24) + (d >>> 24) + 2) >> 2) << 24 |
                        ((a & 0xFF00FF) + (b & 0xFF00FF) + (c & 0xFF00FF) + (d & 0xFF00FF) + 0x20002 >>> 2) & 0xFF00FF |
                        ((a & 0xFF00) + (b & 0xFF00) + (c & 0xFF00) + (d & 0xFF00) + 0x200 >>> 2) & 0xFF00;
                }
            half = new Picture(p, w, h);
        }
        return half;
    }
}

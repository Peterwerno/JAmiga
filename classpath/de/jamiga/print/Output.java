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

import java.awt.Shape;
import java.awt.geom.AffineTransform;

/**
 * What a page is drawn on: the dots of a printer, a file, or a list that is
 * drawn later. All coordinates are those of the paper there, y goes down.
 * Whatever is drawn is cut off by all the shapes in clip.
 */
abstract class Output {
    static final Shape[] NONE = new Shape[0];

    /** Draws nothing: to ask a program if there is a page */
    static final Output NOTHING = new Output() {
        void fill(Shape s, int argb, Shape[] clip) {
        }

        void text(int font, String s, AffineTransform t, float[] x, int argb, Shape[] clip) {
        }

        void image(Picture p, AffineTransform t, Shape[] clip) {
        }
    };

    /** Fills a shape with a colour (0xAARRGGBB) */
    abstract void fill(Shape s, int argb, Shape[] clip);

    /**
     * Draws the outline of a shape
     *
     * @param dash lengths of lines and gaps, or null
     */
    void stroke(Shape s, float width, int cap, int join, float limit, float[] dash, float phase, int argb, Shape[] clip) {
        fill(new Stroker(width, cap, join, limit, dash, phase).outline(s), argb, clip);
    }

    /**
     * Draws a text
     *
     * @param font the number in Outlines
     * @param t from a font of the size 1 at 0, 0
     * @param x where each character begins, for a font of the size 1; null: one after the other
     */
    abstract void text(int font, String s, AffineTransform t, float[] x, int argb, Shape[] clip);

    /** Draws a picture; t is from its pixels */
    abstract void image(Picture p, AffineTransform t, Shape[] clip);
}

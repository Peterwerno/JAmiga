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

package de.jamiga.intuition.peer;

import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.font.FontRenderContext;
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;

/**
 * Tells that a text is for paper, where letters have the widths of the fonts
 * of the printer (de.jamiga.print), not those of the Amiga's bitmap fonts.
 * Their outlines can be drawn in any size.
 */
public abstract class PaperContext extends FontRenderContext {
    protected PaperContext() {
        super(null, true, true);
    }

    static PaperContext of(FontRenderContext c) {
        return c instanceof PaperContext ? (PaperContext)c : null;
    }

    private static PaperContext outlines;
    private static boolean searched;

    /**
     * The same fonts for text on the screen that is not in its usual size, or
     * turned. null: extra.zip, where they are, is missing
     */
    static synchronized PaperContext outlines() {
        if(!searched) {
            searched = true;
            try {
                outlines = (PaperContext)Class.forName("de.jamiga.print.PrintContext").newInstance();
            }
            catch(Exception e) {
            }
        }
        return outlines;
    }

    public abstract FontMetrics metrics(Font font);

    /** How wide a character is */
    public abstract float advance(Font font, char c);

    /** Above and below the baseline, and between two lines */
    public abstract float ascent(Font font);

    public abstract float descent(Font font);

    public abstract float leading(Font font);

    /**
     * The dots of a character on the screen: rectangles, four numbers each (x,
     * y, width, height), from the start of the baseline. t is for a font of the
     * size 1; what it moves by does not count. Not to be changed.
     */
    public abstract int[] dots(Font font, char c, AffineTransform t);

    /** Appends the outline of a character that stands at 0, 0 */
    public abstract void append(GeneralPath path, Font font, char c, AffineTransform t);
}

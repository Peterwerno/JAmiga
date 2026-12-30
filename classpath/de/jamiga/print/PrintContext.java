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

import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;
import de.jamiga.intuition.peer.PaperContext;

/**
 * Tells TextLayout and GlyphVector how wide the letters are on paper. Public
 * for PaperContext only, which finds it by name.
 */
public final class PrintContext extends PaperContext {
    public FontMetrics metrics(Font f) {
        return new PaperMetrics(f);
    }

    public float advance(Font f, char c) {
        return Outlines.get(f).advance(c) * f.getSize2D();
    }

    public float ascent(Font f) {
        return Outlines.get(f).ascent * f.getSize2D();
    }

    public float descent(Font f) {
        return Outlines.get(f).descent * f.getSize2D();
    }

    public float leading(Font f) {
        return Outlines.get(f).leading * f.getSize2D();
    }

    public int[] dots(Font f, char c, AffineTransform t) {
        return Letters.get(f, t.getScaleX(), t.getShearY(), t.getShearX(), t.getScaleY()).get(c);
    }

    public void append(GeneralPath path, Font f, char c, AffineTransform t) {
        t = new AffineTransform(t);
        if(f.isTransformed()) t.concatenate(f.getTransform());
        t.scale(f.getSize2D(), f.getSize2D());
        Outlines.get(f).append(path, c, t);
    }
}

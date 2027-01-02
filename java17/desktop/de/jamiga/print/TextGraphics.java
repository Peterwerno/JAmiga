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

import java.awt.Color;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Graphics2D;
import java.awt.Paint;
import java.awt.Shape;
import java.awt.font.FontRenderContext;
import java.awt.font.GlyphVector;
import java.awt.font.TextLayout;
import java.awt.geom.AffineTransform;
import java.awt.geom.NoninvertibleTransformException;
import java.text.AttributedCharacterIterator;
import sun.font.FontDesignMetrics;
import sun.font.FontUtilities;

/**
 * The part of PageGraphics that draws text, for the version with Java 17:
 * fonts are those of the screen, and OpenJDK decides where each letter goes.
 */
abstract class TextGraphics extends Graphics2D {
    final Output out;
    /** From the coordinates of the program to the paper */
    AffineTransform at;
    Shape[] clip;
    Paint paint = Color.black;
    Font font = new Font("Dialog", Font.PLAIN, 12);
    boolean closed;

    TextGraphics(Output out, AffineTransform at) {
        this.out = out;
        this.at = at;
    }

    TextGraphics(TextGraphics g) {
        out = g.out;
        at = new AffineTransform(g.at);
        clip = g.clip;
        paint = g.paint;
        font = g.font;
    }

    /** A colour with the transparency that is set */
    abstract int argb(Color c);

    /** Fills a shape on the paper with the current colour or pattern */
    abstract void paper(Shape s);

    public FontRenderContext getFontRenderContext() {
        return Outlines.CONTEXT;
    }

    public FontMetrics getFontMetrics(Font f) {
        return FontDesignMetrics.getMetrics(f, Outlines.CONTEXT);
    }

    public void drawString(String s, int x, int y) {
        drawString(s, (float)x, (float)y);
    }

    public void drawString(String s, float x, float y) {
        if(out == Output.NOTHING || closed || s.length() == 0) return;
        char[] c = s.toCharArray();
        if(font.hasLayoutAttributes() || FontUtilities.isComplexText(c, 0, c.length)) new TextLayout(s, font, Outlines.CONTEXT).draw(this, x, y);
        else drawGlyphVector(font.createGlyphVector(Outlines.CONTEXT, c), x, y);
    }

    public void drawString(AttributedCharacterIterator i, int x, int y) {
        drawString(i, (float)x, (float)y);
    }

    public void drawString(AttributedCharacterIterator i, float x, float y) {
        if(out == Output.NOTHING || closed || i.getBeginIndex() == i.getEndIndex()) return;
        new TextLayout(i, Outlines.CONTEXT).draw(this, x, y);
    }

    public void drawGlyphVector(GlyphVector v, float x, float y) {
        if(out == Output.NOTHING || closed) return;
        Font f = v.getFont();
        // From a font of the size 1 to that of the text, and the way back for the places
        // (how far the font moves the letters is already part of their places)
        AffineTransform m = f.getTransform(), letters = new AffineTransform(m.getScaleX(), m.getShearY(), m.getShearX(), m.getScaleY(), 0, 0), back;
        letters.scale(f.getSize2D(), f.getSize2D());
        try {
            back = letters.createInverse();
        }
        catch(NoninvertibleTransformException e) {
            return;
        }
        if(!(paint instanceof Color) || (v.getLayoutFlags() & GlyphVector.FLAG_HAS_TRANSFORMS) != 0) {
            fill(v.getOutline(x, y));
            return;
        }
        int argb = argb((Color)paint), n = v.getNumGlyphs();
        if(argb >>> 24 == 0) return;
        int number = Outlines.number(f);
        Outlines o = Outlines.get(number);
        int[] glyphs = v.getGlyphCodes(0, n, null);
        float[] places = v.getGlyphPositions(0, n, null), line = new float[n];
        StringBuilder s = new StringBuilder(n);
        AffineTransform t = new AffineTransform(at);
        t.translate(x, y);
        t.concatenate(letters);
        float height = 0;
        for(int i = 0; i < n; i++) {
            if(!Outlines.isVisible(glyphs[i])) continue;
            double px = places[2 * i], py = places[2 * i + 1];
            float lx = (float)(px * back.getScaleX() + py * back.getShearX()), ly = (float)(px * back.getShearY() + py * back.getScaleY());
            // (letters that stand higher or lower are a text of their own)
            if(Math.abs(ly - height) > 1e-4) {
                text(number, o, s, line, t, height, argb);
                height = ly;
            }
            line[s.length()] = lx;
            s.append(o.code(glyphs[i]));
        }
        text(number, o, s, line, t, height, argb);
    }

    /** Draws letters in one line */
    private void text(int number, Outlines o, StringBuilder s, float[] places, AffineTransform t, float height, int argb) {
        int n = s.length();
        if(n == 0) return;
        t = new AffineTransform(t);
        t.translate(places[0], height);
        // Most texts have each letter where the one before ends
        float[] x = new float[n];
        float at = 0;
        boolean usual = true;
        for(int i = 0; i < n; i++) {
            x[i] = places[i] - places[0];
            if(Math.abs(x[i] - at) > 2e-3f) usual = false;
            at += o.advance(s.charAt(i));
        }
        out.text(number, s.toString(), t, usual ? null : x, argb, clip);
        s.setLength(0);
    }
}

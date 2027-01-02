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

import de.jamiga.intuition.peer.IntuiToolkit;
import de.jamiga.intuition.peer.PaperGraphics;
import java.awt.Color;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Graphics2D;
import java.awt.Paint;
import java.awt.Shape;
import java.awt.Toolkit;
import java.awt.font.FontRenderContext;
import java.awt.font.GlyphVector;
import java.awt.font.TextAttribute;
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;
import java.awt.geom.Rectangle2D;
import java.text.AttributedCharacterIterator;
import java.util.Map;

/**
 * The part of PageGraphics that draws text, with the fonts in Outlines. The
 * version with Java 17 has its own (java17/desktop/de/jamiga/print).
 */
abstract class TextGraphics extends Graphics2D implements PaperGraphics {
    /** Fonts with the widths they have on paper */
    static final FontRenderContext CONTEXT = new PrintContext();

    private static final FontRenderContext SCREEN = new FontRenderContext(null, false, false);

    final Output out;
    /** From the coordinates of the program to the paper */
    AffineTransform at;
    Shape[] clip;
    Paint paint = Color.black;
    Font font = new Font("Dialog", Font.PLAIN, 12);
    boolean closed;
    /** Texts are as wide as on the screen */
    private boolean screen;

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
        screen = g.screen;
    }

    /** A colour with the transparency that is set */
    abstract int argb(Color c);

    /** Fills a shape on the paper with the current colour or pattern */
    abstract void paper(Shape s);

    public boolean isLikeScreen() {
        return screen;
    }

    public void likeScreen() {
        screen = true;
    }

    public FontRenderContext getFontRenderContext() {
        return screen ? SCREEN : CONTEXT;
    }

    public FontMetrics getFontMetrics(Font f) {
        return screen ? Toolkit.getDefaultToolkit().getFontMetrics(f) : new PaperMetrics(f);
    }

    /** From a font of the size 1 to the paper */
    private static AffineTransform letters(Font f, AffineTransform at, double x, double y) {
        AffineTransform t = new AffineTransform(at);
        t.translate(x, y);
        if(f.isTransformed()) t.concatenate(f.getTransform());
        t.scale(f.getSize2D(), f.getSize2D());
        return t;
    }

    private void text(Font f, String s, double x, double y, float[] places) {
        if(out == Output.NOTHING) return;
        if(closed || s.length() == 0) return;
        AffineTransform t = letters(f, at, x, y);
        int number = Outlines.number(f);
        if(screen && places == null) places = fit(f, s, number, t);
        if(paint instanceof Color) {
            int c = argb((Color)paint);
            if(c >>> 24 != 0) out.text(number, s, t, places, c, clip);
        }
        else paper(outline(number, s, t, places));
    }

    /**
     * Makes a text as wide as it is on the screen: by letters that are up to
     * a third narrower or wider, and by the space between them. They are not
     * higher than there, as they would be cut off at the edges of a line.
     *
     * @param t is changed for that
     * @return where each letter is
     */
    private static float[] fit(Font f, String s, int number, AffineTransform t) {
        int n = s.length();
        Outlines o = Outlines.get(number);
        FontMetrics m = Toolkit.getDefaultToolkit().getFontMetrics(f);
        float paper = o.advance(s), want = m.stringWidth(s) / f.getSize2D();
        float high = (m.getAscent() + m.getDescent()) / f.getSize2D() / (o.ascent + o.descent);
        if(paper <= 0 || want <= 0) return null;
        float by = Math.max(0.67f, Math.min(want / paper, 1.33f)), space = (want / by - paper) / n, x = 0;
        t.scale(by, Math.max(0.5f, Math.min(high, 1)));
        float[] places = new float[n];
        for(int i = 0; i < n; i++) {
            places[i] = x;
            x += o.advance(s.charAt(i)) + space;
        }
        return places;
    }

    static GeneralPath outline(int number, String s, AffineTransform t, float[] places) {
        GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
        Outlines o = Outlines.get(number);
        AffineTransform one = new AffineTransform(t);
        double at = 0, x = t.getTranslateX(), y = t.getTranslateY(), dx = t.getScaleX(), dy = t.getShearY();
        for(int i = 0; i < s.length(); i++) {
            if(places != null) at = places[i];
            one.setTransform(dx, dy, t.getShearX(), t.getScaleY(), x + dx * at, y + dy * at);
            o.append(path, s.charAt(i), one);
            at += o.advance(s.charAt(i));
        }
        return path;
    }

    public void drawString(String s, int x, int y) {
        text(font, s, x, y, null);
    }

    public void drawString(String s, float x, float y) {
        text(font, s, x, y, null);
    }

    public void drawString(AttributedCharacterIterator i, int x, int y) {
        drawString(i, (float)x, (float)y);
    }

    public void drawString(AttributedCharacterIterator i, float x, float y) {
        StringBuffer b = new StringBuffer();
        for(char c = i.first(); c != AttributedCharacterIterator.DONE; ) {
            int end = i.getRunLimit();
            b.setLength(0);
            for(; c != AttributedCharacterIterator.DONE && i.getIndex() < end; c = i.next()) b.append(c);
            // (the attributes of the last character)
            int now = i.getIndex();
            i.setIndex(Math.max(i.getBeginIndex(), Math.min(now, i.getEndIndex()) - 1));
            Map m = i.getAttributes();
            i.setIndex(now);
            x += run(b.toString(), m, x, y);
            c = now >= i.getEndIndex() ? AttributedCharacterIterator.DONE : i.current();
        }
    }

    /** Draws characters with the same attributes, and returns their width */
    private float run(String s, Map m, float x, float y) {
        Font f = (Font)m.get(TextAttribute.FONT);
        if(f == null) f = m.get(TextAttribute.FAMILY) != null || m.get(TextAttribute.SIZE) != null || m.get(TextAttribute.WEIGHT) != null ||
                          m.get(TextAttribute.POSTURE) != null ? Font.getFont(m) : font;
        Outlines o = Outlines.get(f);
        float size = f.getSize2D(), w = screen ? Toolkit.getDefaultToolkit().getFontMetrics(f).stringWidth(s) : o.advance(s) * size;
        Paint old = paint, back = (Paint)m.get(TextAttribute.BACKGROUND), fore = (Paint)m.get(TextAttribute.FOREGROUND);
        if(back != null) {
            paint = back;
            fill(new Rectangle2D.Float(x, y - o.ascent * size, w, (o.ascent + o.descent) * size));
        }
        paint = fore != null ? fore : old;
        text(f, s, x, y, null);
        if(m.get(TextAttribute.UNDERLINE) != null)
            fill(new Rectangle2D.Float(x, y + o.underline * size, w, o.thickness * size));
        if(TextAttribute.STRIKETHROUGH_ON.equals(m.get(TextAttribute.STRIKETHROUGH)))
            fill(new Rectangle2D.Float(x, y - 0.3f * size, w, o.thickness * size));
        paint = old;
        return w;
    }

    public void drawGlyphVector(GlyphVector v, float x, float y) {
        if(!IntuiToolkit.draw(this, v, x, y)) fill(v.getOutline(x, y));
    }
}

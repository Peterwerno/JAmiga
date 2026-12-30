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

import gnu.java.awt.peer.ClasspathTextLayoutPeer;
import java.awt.Font;
import java.awt.Graphics2D;
import java.awt.Paint;
import java.awt.Shape;
import java.awt.font.FontRenderContext;
import java.awt.font.TextAttribute;
import java.awt.font.TextHitInfo;
import java.awt.font.TextLayout;
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;
import java.awt.geom.Line2D;
import java.awt.geom.Rectangle2D;
import java.text.AttributedCharacterIterator;
import java.text.AttributedString;
import java.util.ArrayList;

/**
 * One line of text, whose parts can have different fonts and colours
 * (java.awt.font.TextLayout). It runs from left to right.
 */
final class IntuiTextLayout implements ClasspathTextLayoutPeer, Cloneable {
    /** Characters with the same attributes */
    private static final class Run {
        String text;
        Font font;
        int start;
        Object foreground, background;
        boolean underline, strike;
    }

    private final Run[] runs;
    private final FontRenderContext frc;
    /** Where each character begins, and the end */
    private final float[] x;
    private float ascent, descent, height;

    IntuiTextLayout(AttributedString string, FontRenderContext frc) {
        this.frc = frc;
        AttributedCharacterIterator ci = string.getIterator();
        int begin = ci.getBeginIndex(), end = ci.getEndIndex();
        ArrayList list = new ArrayList();
        x = new float[end - begin + 1];
        PaperContext paper = PaperContext.of(frc);
        for(int i = begin; i < end; ) {
            ci.setIndex(i);
            int limit = Math.min(end, ci.getRunLimit());
            Run r = new Run();
            r.start = i - begin;
            Object f = ci.getAttribute(TextAttribute.FONT);
            r.font = f instanceof Font ? (Font)f : new Font(ci.getAttributes());
            r.foreground = ci.getAttribute(TextAttribute.FOREGROUND);
            r.background = ci.getAttribute(TextAttribute.BACKGROUND);
            r.underline = TextAttribute.UNDERLINE_ON.equals(ci.getAttribute(TextAttribute.UNDERLINE));
            r.strike = TextAttribute.STRIKETHROUGH_ON.equals(ci.getAttribute(TextAttribute.STRIKETHROUGH));
            char[] c = new char[limit - i];
            IntuiFontMetrics m = paper == null ? new IntuiFontMetrics(r.font) : null;
            for(; i < limit; i++) {
                int k = i - begin;
                c[k - r.start] = ci.setIndex(i);
                x[k + 1] = x[k] + (m != null ? m.width(c[k - r.start]) : paper.advance(r.font, c[k - r.start]));
            }
            r.text = new String(c);
            ascent = Math.max(ascent, m != null ? m.baseline() : paper.ascent(r.font));
            descent = Math.max(descent, m != null ? m.height() - m.baseline() : paper.descent(r.font));
            list.add(r);
        }
        height = ascent + descent;
        runs = (Run[])list.toArray(new Run[list.size()]);
    }

    private int length() {
        return x.length - 1;
    }

    private float at(int index) {
        return x[Math.max(0, Math.min(length(), index))];
    }

    public void draw(Graphics2D g, float left, float y) {
        Font font = g.getFont();
        Paint paint = g.getPaint();
        for(int i = 0; i < runs.length; i++) {
            Run r = runs[i];
            float from = left + x[r.start];
            float width = x[r.start + r.text.length()] - x[r.start];
            if(r.background instanceof Paint) {
                g.setPaint((Paint)r.background);
                g.fill(new Rectangle2D.Float(from, y - ascent, width, height));
                g.setPaint(paint);
            }
            if(r.foreground instanceof Paint) g.setPaint((Paint)r.foreground);
            g.setFont(r.font);
            g.drawString(r.text, from, y);
            if(r.underline) g.draw(new Line2D.Float(from, y + 1, from + width - 1, y + 1));
            if(r.strike) g.draw(new Line2D.Float(from, y - ascent / 3, from + width - 1, y - ascent / 3));
            if(r.foreground instanceof Paint) g.setPaint(paint);
        }
        g.setFont(font);
    }

    public Shape getOutline(AffineTransform t) {
        GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
        for(int i = 0; i < runs.length; i++)
            path.append(new IntuiGlyphVector(runs[i].font, frc, runs[i].text.toCharArray()).getOutline(x[runs[i].start], 0), false);
        return t == null ? path : t.createTransformedShape(path);
    }

    public byte getBaseline() {
        return Font.ROMAN_BASELINE;
    }

    public float[] getBaselineOffsets() {
        return new float[] { 0, (descent - ascent) / 2f, -ascent };
    }

    public boolean isLeftToRight() {
        return true;
    }

    public boolean isVertical() {
        return false;
    }

    public float getAdvance() {
        return x[length()];
    }

    public float getVisibleAdvance() {
        int last = length();
        for(int i = runs.length; --i >= 0; ) {
            String s = runs[i].text;
            for(int k = s.length(); --k >= 0; last--) if(!Character.isWhitespace(s.charAt(k))) return x[last];
        }
        return 0;
    }

    public float getAscent() {
        return ascent;
    }

    public float getDescent() {
        return descent;
    }

    public float getLeading() {
        return 0;
    }

    public int getCharacterCount() {
        return length();
    }

    public byte getCharacterLevel(int index) {
        return 0;
    }

    public Rectangle2D getBounds() {
        return new Rectangle2D.Float(0, -ascent, x[length()], height);
    }

    private Shape part(int first, int second, float y, float h) {
        float a = at(Math.min(first, second));
        return new Rectangle2D.Float(a, y, at(Math.max(first, second)) - a, h);
    }

    public Shape getBlackBoxBounds(int first, int second) {
        return part(first, second, -ascent, height);
    }

    public Shape getLogicalHighlightShape(int first, int second, Rectangle2D bounds) {
        return part(first, second, (float)bounds.getY(), (float)bounds.getHeight());
    }

    public Shape getVisualHighlightShape(TextHitInfo first, TextHitInfo second, Rectangle2D bounds) {
        return getLogicalHighlightShape(first.getInsertionIndex(), second.getInsertionIndex(), bounds);
    }

    public int[] getLogicalRangesForVisualSelection(TextHitInfo first, TextHitInfo second) {
        int a = first.getInsertionIndex(), b = second.getInsertionIndex();
        return new int[] { Math.min(a, b), Math.max(a, b) };
    }

    public float[] getCaretInfo(TextHitInfo hit, Rectangle2D bounds) {
        return new float[] { at(hit.getInsertionIndex()), 0 };
    }

    public Shape getCaretShape(TextHitInfo hit, Rectangle2D bounds) {
        float c = at(hit.getInsertionIndex());
        return new Line2D.Float(c, (float)(bounds.getY() + bounds.getHeight()), c, (float)bounds.getY());
    }

    public Shape[] getCaretShapes(int offset, Rectangle2D bounds, TextLayout.CaretPolicy policy) {
        return new Shape[] { getCaretShape(TextHitInfo.leading(offset), bounds), null };
    }

    public TextHitInfo getStrongCaret(TextHitInfo a, TextHitInfo b) {
        return b.isLeadingEdge() && !a.isLeadingEdge() ? b : a;
    }

    private TextHitInfo hit(int offset) {
        return offset < length() ? TextHitInfo.leading(offset) : TextHitInfo.trailing(offset - 1);
    }

    public TextHitInfo getNextLeftHit(int offset, TextLayout.CaretPolicy policy) {
        return offset <= 0 ? null : hit(offset - 1);
    }

    public TextHitInfo getNextRightHit(int offset, TextLayout.CaretPolicy policy) {
        return offset >= length() ? null : hit(offset + 1);
    }

    public TextHitInfo getVisualOtherHit(TextHitInfo hit) {
        return hit.getOtherHit();
    }

    public TextHitInfo hitTestChar(float px, float py, Rectangle2D bounds) {
        int n = length();
        if(px < 0) return TextHitInfo.leading(0);
        for(int i = 0; i < n; i++)
            if(px < x[i + 1]) return px < (x[i] + x[i + 1]) / 2f ? TextHitInfo.leading(i) : TextHitInfo.trailing(i);
        return TextHitInfo.trailing(n - 1);
    }

    /** Characters of bitmap fonts stay where they are */
    public TextLayout getJustifiedLayout(float width) {
        AttributedString s = new AttributedString(text());
        for(int i = 0; i < runs.length; i++) {
            Run r = runs[i];
            int end = r.start + r.text.length();
            s.addAttribute(TextAttribute.FONT, r.font, r.start, end);
            if(r.foreground != null) s.addAttribute(TextAttribute.FOREGROUND, r.foreground, r.start, end);
            if(r.background != null) s.addAttribute(TextAttribute.BACKGROUND, r.background, r.start, end);
            if(r.underline) s.addAttribute(TextAttribute.UNDERLINE, TextAttribute.UNDERLINE_ON, r.start, end);
            if(r.strike) s.addAttribute(TextAttribute.STRIKETHROUGH, TextAttribute.STRIKETHROUGH_ON, r.start, end);
        }
        return new TextLayout(s.getIterator(), frc);
    }

    public void handleJustify(float width) {
    }

    private String text() {
        StringBuffer b = new StringBuffer();
        for(int i = 0; i < runs.length; i++) b.append(runs[i].text);
        return b.toString();
    }

    public Object clone() {
        try {
            return super.clone();
        } catch(CloneNotSupportedException e) {
            throw new InternalError();
        }
    }

    public boolean equals(ClasspathTextLayoutPeer other) {
        if(!(other instanceof IntuiTextLayout)) return false;
        IntuiTextLayout t = (IntuiTextLayout)other;
        if(t.runs.length != runs.length) return false;
        for(int i = 0; i < runs.length; i++)
            if(!runs[i].text.equals(t.runs[i].text) || !runs[i].font.equals(t.runs[i].font)) return false;
        return true;
    }

    public String toString() {
        return "TextLayout[" + text() + "]";
    }
}

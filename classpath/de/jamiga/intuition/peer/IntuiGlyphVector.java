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

import java.awt.Color;
import java.awt.Font;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.Rectangle;
import java.awt.Shape;
import java.awt.font.FontRenderContext;
import java.awt.font.GlyphJustificationInfo;
import java.awt.font.GlyphMetrics;
import java.awt.font.GlyphVector;
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;
import java.awt.geom.Point2D;
import java.awt.geom.Rectangle2D;
import java.awt.image.BufferedImage;

/**
 * The characters of a text and where they are. The codes of the glyphs are
 * the characters themselves.
 */
final class IntuiGlyphVector extends GlyphVector {
    private final Font font;
    private final FontRenderContext frc;
    /** One of the two: for the screen or for paper */
    private final IntuiFontMetrics metrics;
    private final PaperContext paper;
    private final char[] chars;
    /** x and y of each glyph, and of the end of the text */
    private final float[] positions;
    private AffineTransform[] transforms;
    /** The program has moved single glyphs */
    private boolean moved;

    IntuiGlyphVector(Font font, FontRenderContext frc, char[] chars) {
        this.font = font;
        this.frc = frc;
        this.chars = chars;
        paper = PaperContext.of(frc);
        metrics = paper == null ? new IntuiFontMetrics(font) : null;
        positions = new float[2 * chars.length + 2];
        performDefaultLayout();
    }

    private float width(int i) {
        return paper != null ? paper.advance(font, chars[i]) : metrics.width(chars[i]);
    }

    public void performDefaultLayout() {
        float x = 0;
        for(int i = 0; i <= chars.length; i++) {
            positions[2 * i] = x;
            positions[2 * i + 1] = 0;
            if(i < chars.length) x += width(i);
        }
        transforms = null;
        moved = false;
    }

    /** Draws the text in the current colour */
    void draw(Graphics2D g, float x, float y) {
        Font old = g.getFont();
        g.setFont(font);
        if(!moved) g.drawString(new String(chars), x, y);
        else for(int i = 0; i < chars.length; i++) {
            float gx = x + positions[2 * i], gy = y + positions[2 * i + 1];
            AffineTransform t = getGlyphTransform(i);
            if(t == null) g.drawString(String.valueOf(chars[i]), gx, gy);
            else {
                AffineTransform before = g.getTransform();
                g.translate(gx, gy);
                g.transform(t);
                g.drawString(String.valueOf(chars[i]), 0, 0);
                g.setTransform(before);
            }
        }
        g.setFont(old);
    }

    public Font getFont() {
        return font;
    }

    public FontRenderContext getFontRenderContext() {
        return frc;
    }

    public int getNumGlyphs() {
        return chars.length;
    }

    public int getLayoutFlags() {
        return (transforms != null ? FLAG_HAS_TRANSFORMS : 0) | (moved ? FLAG_HAS_POSITION_ADJUSTMENTS : 0);
    }

    public int getGlyphCode(int i) {
        return chars[i];
    }

    public int[] getGlyphCodes(int begin, int count, int[] result) {
        if(result == null) result = new int[count];
        for(int i = 0; i < count; i++) result[i] = chars[begin + i];
        return result;
    }

    public int getGlyphCharIndex(int i) {
        return i;
    }

    public int[] getGlyphCharIndices(int begin, int count, int[] result) {
        if(result == null) result = new int[count];
        for(int i = 0; i < count; i++) result[i] = begin + i;
        return result;
    }

    public Point2D getGlyphPosition(int i) {
        return new Point2D.Float(positions[2 * i], positions[2 * i + 1]);
    }

    public float[] getGlyphPositions(int begin, int count, float[] result) {
        if(result == null) result = new float[2 * count];
        System.arraycopy(positions, 2 * begin, result, 0, 2 * count);
        return result;
    }

    public void setGlyphPosition(int i, Point2D p) {
        positions[2 * i] = (float)p.getX();
        positions[2 * i + 1] = (float)p.getY();
        moved = true;
    }

    public AffineTransform getGlyphTransform(int i) {
        return transforms == null ? null : transforms[i];
    }

    public void setGlyphTransform(int i, AffineTransform t) {
        if(transforms == null) transforms = new AffineTransform[chars.length];
        transforms[i] = t;
        moved = true;
    }

    private static Shape at(Shape s, AffineTransform t, float x, float y) {
        if(t != null) s = t.createTransformedShape(s);
        return AffineTransform.getTranslateInstance(x, y).createTransformedShape(s);
    }

    private Rectangle2D box(float width) {
        if(paper == null) return new Rectangle2D.Float(0, -metrics.baseline(), width, metrics.height());
        float a = paper.ascent(font);
        return new Rectangle2D.Float(0, -a, width, a + paper.descent(font) + paper.leading(font));
    }

    public Shape getGlyphLogicalBounds(int i) {
        AffineTransform t = getGlyphTransform(i);
        Rectangle2D b = box(width(i));
        if(t != null) return at(b, t, positions[2 * i], positions[2 * i + 1]);
        return new Rectangle2D.Float(positions[2 * i], positions[2 * i + 1] + (float)b.getY(), (float)b.getWidth(), (float)b.getHeight());
    }

    public Shape getGlyphVisualBounds(int i) {
        if(paper != null) return getGlyphOutline(i).getBounds2D();
        return getGlyphLogicalBounds(i);
    }

    public Rectangle getGlyphPixelBounds(int i, FontRenderContext c, float x, float y) {
        return at(getGlyphLogicalBounds(i), null, x, y).getBounds();
    }

    public Rectangle2D getLogicalBounds() {
        Rectangle2D all = box(moved ? 0 : positions[2 * chars.length]);
        if(moved) for(int i = 0; i < chars.length; i++) all.add(getGlyphLogicalBounds(i).getBounds2D());
        return all;
    }

    public Rectangle2D getVisualBounds() {
        if(paper != null) return getOutline().getBounds2D();
        return getLogicalBounds();
    }

    public Rectangle getPixelBounds(FontRenderContext c, float x, float y) {
        return at(getLogicalBounds(), null, x, y).getBounds();
    }

    public GlyphMetrics getGlyphMetrics(int i) {
        return new GlyphMetrics(width(i), box(width(i)),
                chars[i] == ' ' ? GlyphMetrics.WHITESPACE : GlyphMetrics.STANDARD);
    }

    public GlyphJustificationInfo getGlyphJustificationInfo(int i) {
        boolean space = chars[i] == ' ';
        float w = width(i);
        return new GlyphJustificationInfo(w, false, space ? 1 : 2, w, w, false, space ? 1 : 2, w, w);
    }

    /** Of a font for the screen: the outline of its pixels */
    public Shape getGlyphOutline(int i) {
        GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
        if(paper != null) {
            paper.append(path, font, chars[i], new AffineTransform());
            return at(path, getGlyphTransform(i), positions[2 * i], positions[2 * i + 1]);
        }
        Rectangle b = box(width(i)).getBounds();
        if(b.width > 0 && chars[i] != ' ') {
            BufferedImage image = new BufferedImage(b.width, b.height, BufferedImage.TYPE_INT_RGB);
            Graphics g = image.getGraphics();
            g.setColor(Color.black);
            g.fillRect(0, 0, b.width, b.height);
            g.setColor(Color.white);
            g.setFont(font);
            g.drawString(String.valueOf(chars[i]), 0, -b.y);
            g.dispose();
            for(int y = 0; y < b.height; y++) {
                for(int x = 0; x < b.width; x++) {
                    int from = x;
                    while(x < b.width && (image.getRGB(x, y) & 0xffffff) != 0) x++;
                    if(x == from) continue;
                    path.moveTo(from, b.y + y);
                    path.lineTo(x, b.y + y);
                    path.lineTo(x, b.y + y + 1);
                    path.lineTo(from, b.y + y + 1);
                    path.closePath();
                }
            }
        }
        return at(path, getGlyphTransform(i), positions[2 * i], positions[2 * i + 1]);
    }

    public Shape getGlyphOutline(int i, float x, float y) {
        return at(getGlyphOutline(i), null, x, y);
    }

    public Shape getOutline() {
        return getOutline(0, 0);
    }

    public Shape getOutline(float x, float y) {
        GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
        for(int i = 0; i < chars.length; i++) path.append(getGlyphOutline(i, x, y), false);
        return path;
    }

    public boolean equals(GlyphVector other) {
        if(!(other instanceof IntuiGlyphVector)) return false;
        IntuiGlyphVector v = (IntuiGlyphVector)other;
        if(!font.equals(v.font) || !java.util.Arrays.equals(chars, v.chars)
            || !java.util.Arrays.equals(positions, v.positions)) return false;
        for(int i = 0; i < chars.length; i++) {
            AffineTransform a = getGlyphTransform(i), b = v.getGlyphTransform(i);
            if(a == null ? b != null : !a.equals(b)) return false;
        }
        return true;
    }
}

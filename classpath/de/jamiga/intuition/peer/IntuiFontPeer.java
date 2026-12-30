/*
 * IntuiFontPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import gnu.java.awt.peer.ClasspathFontPeer;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Rectangle;
import java.awt.font.*;
import java.awt.geom.Rectangle2D;
import java.text.CharacterIterator;
import java.util.Locale;
import java.util.Map;

/**
 * Holds name, style and size of a java.awt.Font, and the Amiga font that
 * belongs to them
 */
public class IntuiFontPeer extends ClasspathFontPeer {
    private Face face;
    private boolean found;

    /** The Amiga font to draw with, null: the one that windows have */
    static Face face(Font font) {
        Object peer = font == null ? null : font.getPeer();
        if(!(peer instanceof IntuiFontPeer)) return null;
        IntuiFontPeer p = (IntuiFontPeer)peer;
        if(!p.found) {
            p.face = Face.find(p.getName(font), p.getStyle(font), Math.round(p.getSize(font)));
            p.found = true;
        }
        return p.face;
    }

    public IntuiFontPeer(String name, Map attrs) {
        super(name, attrs);
    }

    public boolean canDisplay(Font font, char c) {
        return c < 256;
    }

    public int canDisplayUpTo(Font font, CharacterIterator i, int start, int limit) {
        for(int k = start; k < limit; k++) if(i.setIndex(k) >= 256) return k;
        return -1;
    }

    public String getSubFamilyName(Font font, Locale locale) {
        return "";
    }

    public String getPostScriptName(Font font) {
        return getName(font);
    }

    public int getNumGlyphs(Font font) {
        return 256;
    }

    public int getMissingGlyphCode(Font font) {
        return '?';
    }

    public byte getBaselineFor(Font font, char c) {
        return Font.ROMAN_BASELINE;
    }

    public String getGlyphName(Font font, int glyphIndex) {
        return String.valueOf((char)glyphIndex);
    }

    public GlyphVector createGlyphVector(Font font, FontRenderContext frc, CharacterIterator i) {
        char[] chars = new char[i.getEndIndex() - i.getBeginIndex()];
        for(int k = 0; k < chars.length; k++) chars[k] = i.setIndex(i.getBeginIndex() + k);
        return new IntuiGlyphVector(font, frc, chars);
    }

    public GlyphVector createGlyphVector(Font font, FontRenderContext ctx, int[] glyphCodes) {
        char[] chars = new char[glyphCodes.length];
        for(int k = 0; k < chars.length; k++) chars[k] = (char)glyphCodes[k];
        return new IntuiGlyphVector(font, ctx, chars);
    }

    public GlyphVector layoutGlyphVector(Font font, FontRenderContext frc, char[] chars, int start, int limit, int flags) {
        char[] part = new char[limit - start];
        System.arraycopy(chars, start, part, 0, part.length);
        return new IntuiGlyphVector(font, frc, part);
    }

    public FontMetrics getFontMetrics(Font font) {
        return new IntuiFontMetrics(font);
    }

    public boolean hasUniformLineMetrics(Font font) {
        return true;
    }

    /** Most fonts have none */
    public boolean isTransformed(Font font) {
        return transform != null && !transform.isIdentity();
    }

    public LineMetrics getLineMetrics(Font font, CharacterIterator ci, int begin, int limit, FontRenderContext rc) {
        PaperContext p = PaperContext.of(rc);
        if(p != null) return new Line(p.ascent(font), p.descent(font), p.leading(font), limit - begin);
        return new Line(new IntuiFontMetrics(font), limit - begin);
    }

    /** The sizes of a line of text */
    private static final class Line extends LineMetrics {
        private final float ascent, descent, leading;
        private final int chars;

        Line(IntuiFontMetrics m, int chars) {
            this(m.getAscent(), m.getDescent(), 0, chars);
        }

        Line(float ascent, float descent, float leading, int chars) {
            this.ascent = ascent;
            this.descent = descent;
            this.leading = leading;
            this.chars = chars;
        }

        public float getAscent() {
            return ascent;
        }

        public float getDescent() {
            return descent;
        }

        public float getHeight() {
            return ascent + descent + leading;
        }

        public float getLeading() {
            return leading;
        }

        public int getNumChars() {
            return chars;
        }

        public int getBaselineIndex() {
            return Font.ROMAN_BASELINE;
        }

        public float[] getBaselineOffsets() {
            return new float[] { 0, (descent - ascent) / 2, -ascent };
        }

        public float getStrikethroughOffset() {
            return -ascent / 3;
        }

        public float getStrikethroughThickness() {
            return 1;
        }

        public float getUnderlineOffset() {
            return 1;
        }

        public float getUnderlineThickness() {
            return 1;
        }
    }

    public Rectangle2D getMaxCharBounds(Font font, FontRenderContext rc) {
        PaperContext p = PaperContext.of(rc);
        if(p != null) {
            float w = 0;
            for(char c = ' '; c < 256; c++) w = Math.max(w, p.advance(font, c));
            return bounds(p, font, w);
        }
        IntuiFontMetrics m = new IntuiFontMetrics(font);
        return bounds(m, m.getMaxAdvance());
    }

    public Rectangle2D getStringBounds(Font font, CharacterIterator ci, int begin, int limit, FontRenderContext frc) {
        PaperContext p = PaperContext.of(frc);
        if(p != null) {
            float w = 0;
            for(int k = begin; k < limit; k++) w += p.advance(font, ci.setIndex(k));
            return bounds(p, font, w);
        }
        IntuiFontMetrics m = new IntuiFontMetrics(font);
        int w = 0;
        for(int k = begin; k < limit; k++) w += m.width(ci.setIndex(k));
        return bounds(m, w);
    }

    private static Rectangle2D bounds(PaperContext p, Font font, float width) {
        return new Rectangle2D.Float(0, -p.ascent(font), width, p.ascent(font) + p.descent(font) + p.leading(font));
    }

    /** The box around a text whose baseline starts at 0, 0 */
    private static Rectangle2D bounds(IntuiFontMetrics m, int width) {
        return new Rectangle(0, -m.baseline(), width, m.height());
    }
}

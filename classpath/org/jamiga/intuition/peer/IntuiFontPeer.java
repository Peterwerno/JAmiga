/*
 * IntuiFontPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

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
 * Holds name, style and size of a java.awt.Font. Text is always drawn in
 * the window's font, so all sizes are those of IntuiFontMetrics.
 */
public class IntuiFontPeer extends ClasspathFontPeer {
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
        throw new UnsupportedOperationException();
    }

    public GlyphVector createGlyphVector(Font font, FontRenderContext ctx, int[] glyphCodes) {
        throw new UnsupportedOperationException();
    }

    public GlyphVector layoutGlyphVector(Font font, FontRenderContext frc, char[] chars, int start, int limit, int flags) {
        throw new UnsupportedOperationException();
    }

    public FontMetrics getFontMetrics(Font font) {
        return new IntuiFontMetrics(font);
    }

    public boolean hasUniformLineMetrics(Font font) {
        return true;
    }

    public LineMetrics getLineMetrics(Font font, CharacterIterator ci, int begin, int limit, FontRenderContext rc) {
        throw new UnsupportedOperationException();
    }

    public Rectangle2D getMaxCharBounds(Font font, FontRenderContext rc) {
        return bounds(getFontMetrics(font).getMaxAdvance());
    }

    public Rectangle2D getStringBounds(Font font, CharacterIterator ci, int begin, int limit, FontRenderContext frc) {
        int w = 0;
        for(int k = begin; k < limit; k++) w += IntuiFontMetrics.width(ci.setIndex(k));
        return bounds(w);
    }

    private static Rectangle2D bounds(int width) {
        return new Rectangle(0, -IntuiFontMetrics.baseline() - 1, width, IntuiFontMetrics.height());
    }
}

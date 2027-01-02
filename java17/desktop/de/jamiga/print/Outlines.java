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
import java.awt.Shape;
import java.awt.font.FontRenderContext;
import java.awt.font.GlyphVector;
import java.awt.font.TextAttribute;
import java.awt.font.TransformAttribute;
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;
import java.awt.geom.PathIterator;
import java.awt.geom.Rectangle2D;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import sun.font.CharToGlyphMapper;
import sun.font.Font2D;
import sun.font.FontUtilities;

/**
 * The letters of a font for printing: those of the screen. Each letter that
 * was used has a code, which is what the texts of an Output consist of. Where
 * there is a character of ISO 8859-1 for it, that is its code; others count
 * from 256 on.
 */
final class Outlines {
    /** The size in which the outlines are asked for (that of the DejaVu fonts, so that there is nothing to round) */
    static final int UNIT = 2048;
    /** Widths as they are in the font */
    static final FontRenderContext CONTEXT = new FontRenderContext(null, false, true);

    /** Characters to look for, to tell a PDF program what a letter means: first and last ones */
    private static final char[] KNOWN = { ' ', '~', '\u00A0', '\u052F', '\u1E00', '\u1FFF', '\u2010', '\u2044', '\u2070', '\u2122', '\u2150', '\u22FF', '\u2500', '\u26FF', '\uFB00', '\uFB06' };

    private record Key(Font2D font, int style) {
    }

    private static final Map<Key, Integer> numbers = new HashMap<>();
    private static final List<Outlines> all = new ArrayList<>();

    private static final class Letter {
        int glyph;
        /** 0: not known */
        char character;
        float advance;
        Shape outline;
    }

    private final Font font;
    private final Map<Integer, Character> codes = new HashMap<>(), characters = new HashMap<>();
    private final Map<Character, Letter> letters = new HashMap<>();
    private char next = 256;

    private Outlines(Font f) {
        Map<TextAttribute, Object> plain = new HashMap<>();
        plain.put(TextAttribute.SIZE, (float)UNIT);
        plain.put(TextAttribute.TRANSFORM, TransformAttribute.IDENTITY);
        plain.put(TextAttribute.SUPERSCRIPT, 0);
        plain.put(TextAttribute.WIDTH, TextAttribute.WIDTH_REGULAR);
        plain.put(TextAttribute.TRACKING, 0f);
        font = f.deriveFont(plain);
        for(int i = 0; i < KNOWN.length; i += 2) {
            char[] c = new char[KNOWN[i + 1] - KNOWN[i] + 1];
            for(int k = 0; k < c.length; k++) c[k] = (char)(KNOWN[i] + k);
            int[] glyphs = font.createGlyphVector(CONTEXT, c).getGlyphCodes(0, c.length, null);
            for(int k = 0; k < c.length; k++) if(isVisible(glyphs[k]) && glyphs[k] != font.getMissingGlyphCode()) characters.putIfAbsent(glyphs[k], c[k]);
        }
    }

    /** The number of a font, which stays the same */
    static synchronized int number(Font f) {
        Key k = new Key(FontUtilities.getFont2D(f), f.getStyle());
        Integer n = numbers.get(k);
        if(n == null) {
            numbers.put(k, n = all.size());
            all.add(new Outlines(f));
        }
        return n;
    }

    static synchronized Outlines get(int number) {
        return all.get(number);
    }

    /** Control characters, and the second halves of characters that Java counts as two, have a glyph that is none */
    static boolean isVisible(int glyph) {
        return (glyph & 0xFFFF) < CharToGlyphMapper.INVISIBLE_GLYPHS;
    }

    /** The code for a glyph of this font */
    synchronized char code(int glyph) {
        Character c = codes.get(glyph);
        if(c == null) {
            Letter l = new Letter();
            l.glyph = glyph;
            Character known = characters.get(glyph);
            if(known != null) l.character = known;
            c = known != null && known < 256 ? l.character : next++;
            GlyphVector v = font.createGlyphVector(CONTEXT, new int[] { glyph });
            l.advance = v.getGlyphMetrics(0).getAdvanceX() / UNIT;
            l.outline = v.getGlyphOutline(0);
            codes.put(glyph, c);
            letters.put(c, l);
        }
        return c;
    }

    private synchronized Letter letter(char code) {
        return letters.get(code);
    }

    /** The character that a code stands for, or 0 */
    char character(char code) {
        return letter(code).character;
    }

    /** The width of a letter, for a font of the size 1 */
    float advance(char code) {
        return letter(code).advance;
    }

    /** Appends the outline of a letter; t is for a font of the size 1, y goes down */
    void append(GeneralPath path, char code, AffineTransform t) {
        AffineTransform u = new AffineTransform(t);
        u.scale(1.0 / UNIT, 1.0 / UNIT);
        path.append(letter(code).outline.getPathIterator(u), false);
    }

    /* ----- as a part of a font in PDF and PostScript (type 3) ----- */

    private static StringBuilder number(StringBuilder b, double d) {
        return b.append(Math.round(d)).append(' ');
    }

    /**
     * How to draw a letter: its width and the box around it, a command that
     * takes them, and the outline. The unit is 1/2048 of the height, y goes up.
     *
     * @param box is enlarged to hold this letter, too; may be null
     */
    String draw(char code, String command, Rectangle2D box) {
        Letter l = letter(code);
        Rectangle2D r = l.outline.getBounds2D();
        int x1 = (int)Math.floor(r.getX()), x2 = (int)Math.ceil(r.getMaxX()), y1 = (int)Math.floor(-r.getMaxY()), y2 = (int)Math.ceil(-r.getY());
        if(box != null) box.add(new Rectangle2D.Double(x1, y1, x2 - x1, y2 - y1));
        StringBuilder b = new StringBuilder();
        number(b, l.advance * UNIT).append("0 ").append(x1).append(' ').append(y1).append(' ').append(x2).append(' ').append(y2).append(' ').append(command).append('\n');
        PathIterator i = l.outline.getPathIterator(null);
        float[] c = new float[6];
        double x = 0, y = 0;
        boolean any = false;
        for(; !i.isDone(); i.next()) {
            any = true;
            switch(i.currentSegment(c)) {
                case PathIterator.SEG_MOVETO -> number(number(b, x = c[0]), -(y = c[1])).append("m\n");
                case PathIterator.SEG_LINETO -> number(number(b, x = c[0]), -(y = c[1])).append("l\n");
                case PathIterator.SEG_QUADTO -> {
                    number(number(b, (x + 2 * c[0]) / 3), -(y + 2 * c[1]) / 3);
                    number(number(b, (c[2] + 2 * c[0]) / 3), -(c[3] + 2 * c[1]) / 3);
                    number(number(b, x = c[2]), -(y = c[3])).append("c\n");
                }
                case PathIterator.SEG_CUBICTO -> {
                    number(number(b, c[0]), -c[1]);
                    number(number(b, c[2]), -c[3]);
                    number(number(b, x = c[4]), -(y = c[5])).append("c\n");
                }
                default -> b.append("h\n");
            }
        }
        if(any) b.append("f\n");
        return b.toString();
    }
}

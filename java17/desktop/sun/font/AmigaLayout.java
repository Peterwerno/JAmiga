/*
 * File:    java17/desktop/sun/font/AmigaLayout.java
 * Project: JAmiga
 *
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
 *
 */

package sun.font;

import java.awt.geom.Point2D;

/**
 * Puts the letters of a text beside each other (SunLayoutEngine, for
 * TextLayout and GlyphVectors). Each character gets its own letter: there are
 * no ligatures, and the letters of Arabic are not joined.
 */
final class AmigaLayout {
    private static final int RIGHT_TO_LEFT = 0x80000000;

    private AmigaLayout() {
    }

    /** Called by font.c. slot: which font of a composite one, in the upper bits of each number. */
    static void layout(Font2D font, FontStrike strike, char[] text, GlyphLayout.GVData data, int start, int limit,
                       int baseIndex, Point2D.Float at, int flags, int slot) {
        boolean backwards = (flags & RIGHT_TO_LEFT) != 0;
        CharToGlyphMapper mapper = font.getMapper();
        float x = at.x, y = at.y;
        int i = backwards ? limit : start;
        while (backwards ? i > start : i < limit) {
            int first, c;
            if (backwards) {
                c = Character.codePointBefore(text, i, start);
                i -= Character.charCount(c);
                first = i;
                c = mirrored(c);
            } else {
                first = i;
                c = Character.codePointAt(text, i, limit);
                i += Character.charCount(c);
            }
            // (each half of a pair has a glyph, the second one invisible)
            int pair = Character.charCount(c);
            for (int k = 0; k < pair; k++) {
                boolean main = backwards ? k == pair - 1 : k == 0;
                int glyph = main ? mapper.charToGlyph(c) : CharToGlyphMapper.INVISIBLE_GLYPH_ID;
                if (data._count >= data._glyphs.length) data.grow();
                data._glyphs[data._count] = glyph | slot;
                data._indices[data._count] = baseIndex + first - start + (backwards ? pair - 1 - k : k);
                data._positions[2 * data._count] = x;
                data._positions[2 * data._count + 1] = y;
                data._count++;
                if (main && glyph != CharToGlyphMapper.INVISIBLE_GLYPH_ID) {
                    Point2D.Float advance = strike.getGlyphMetrics(glyph);
                    x += advance.x;
                    y += advance.y;
                }
            }
        }
        data._positions[2 * data._count] = x;
        data._positions[2 * data._count + 1] = y;
        at.x = x;
        at.y = y;
    }

    /** Brackets look the other way in text from right to left. */
    private static int mirrored(int c) {
        if (!Character.isMirrored(c)) return c;
        int i = "()<>[]{}\u00ab\u00bb\u2039\u203a".indexOf(c);
        return i < 0 ? c : "()<>[]{}\u00ab\u00bb\u2039\u203a".charAt(i ^ 1);
    }
}

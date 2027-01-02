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

import java.awt.geom.AffineTransform;

/** Text in PostScript, with the fonts that every printer has */
final class PostScriptFonts {
    static final String PROLOG =
        // font matrix text: every letter as wide as it is; the places come with xs
        "/T{q concat exch findfont setfont 0 0 moveto show Q}bind def\n" +
        "/X{q concat 3 -1 roll findfont setfont 0 0 moveto exch xshow Q}bind def\n" +
        // The characters of Windows
        "/E ISOLatin1Encoding 256 array copy def E 39/quotesingle put E 45/hyphen put E 96/grave put E 173/hyphen put\n" +
        "E 128[/Euro/.notdef/quotesinglbase/florin/quotedblbase/ellipsis/dagger/daggerdbl/circumflex/perthousand/Scaron\n" +
        "/guilsinglleft/OE/.notdef/Zcaron/.notdef/.notdef/quoteleft/quoteright/quotedblleft/quotedblright/bullet/endash\n" +
        "/emdash/tilde/trademark/scaron/guilsinglright/oe/.notdef/zcaron/Ydieresis]putinterval\n" +
        "/F{findfont dup length dict begin{1 index/FID ne{def}{pop pop}ifelse}forall/Encoding E def currentdict end\n" +
        "definefont pop}bind def\n";

    private final PostScriptFile file;
    private final boolean[] fonts = new boolean[Outlines.NAMES.length];

    PostScriptFonts(PostScriptFile file) {
        this.file = file;
    }

    /** At the start of a page */
    void page() {
        for(int i = 0; i < fonts.length; i++) fonts[i] = false;
    }

    void text(int font, String s, AffineTransform t, float[] x) {
        s = PageFile.codes(s);
        StringBuffer b = file.b;
        String name = "/F" + font;
        if(!fonts[font]) {
            // Outside of what the clip saves; fonts stay until the end of the page
            b.append(name).append('/').append(Outlines.NAMES[font]).append(" F\n");
            fonts[font] = true;
        }
        b.append(name).append(' ');
        if(x != null) {
            // The ways from letter to letter
            b.append('[');
            for(int i = 0; i < s.length(); i++) file.number(i + 1 < x.length && i + 1 < s.length() ? x[i + 1] - x[i] : 0, 4);
            b.append("] ");
        }
        file.quote(s, 0, s.length());
        double dx = t.getScaleX(), dy = t.getShearY(), left = t.getTranslateX(), top = t.getTranslateY();
        if(x != null) {
            left += x[0] * dx;
            top += x[0] * dy;
        }
        b.append('[');
        file.number(dx, 4).number(dy, 4).number(-t.getShearX(), 4).number(-t.getScaleY(), 4).number(left, 1).number(top, 1);
        b.append(x == null ? "]T\n" : "]X\n");
    }
}

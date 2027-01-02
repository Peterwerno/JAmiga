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
import java.util.BitSet;
import java.util.HashMap;
import java.util.Map;

/**
 * Text in PostScript, for the version with Java 17: the letters are defined
 * (in fonts of type 3) before they are used first on a page. Each font there
 * has up to 256 of them, those whose codes differ only in the lower 8 bits.
 */
final class PostScriptFonts {
    static final String PROLOG =
        // font text matrix: every letter as wide as it is; the places come with xs
        "/T{q concat exch findfont setfont 0 0 moveto show Q}bind def\n" +
        "/X{q concat 3 -1 roll findfont setfont 0 0 moveto exch xshow Q}bind def\n" +
        // name: a font without letters
        "/N{8 dict begin/FontType 3 def/FontMatrix[1 2048 div 0 0 1 2048 div 0 0]def/FontBBox[0 0 0 0]def\n" +
        "/Encoding 256 array def/Procs 256 array def 0 1 255{dup Encoding exch/.notdef put Procs exch{0 0 setcharwidth}put}for\n" +
        "/BuildChar{exch/Procs get exch get exec}bind def currentdict end definefont pop}bind def\n" +
        // font code name procedure: one letter more
        "/A{4 -1 roll findfont begin Procs 3 index 3 -1 roll put Encoding 3 1 roll put end}bind def\n" +
        "/d/setcachedevice load def\n";

    private final PostScriptFile file;
    /** The letters on this page, by the number of the font * 256 + the upper bits of the code */
    private final Map<Integer, BitSet> parts = new HashMap<>();

    PostScriptFonts(PostScriptFile file) {
        this.file = file;
    }

    /** At the start of a page */
    void page() {
        parts.clear();
    }

    void text(int font, String s, AffineTransform t, float[] x) {
        StringBuffer b = file.b;
        Outlines o = Outlines.get(font);
        double dx = t.getScaleX(), dy = t.getShearY(), left = t.getTranslateX(), top = t.getTranslateY(), at = 0;
        for(int i = 0, end; i < s.length(); i = end) {
            int part = s.charAt(i) >> 8;
            for(end = i + 1; end < s.length() && s.charAt(end) >> 8 == part; ) end++;
            part += font << 8;
            BitSet used = parts.get(part);
            if(used == null) {
                parts.put(part, used = new BitSet(256));
                b.append("/F").append(part).append(" N\n");
            }
            StringBuilder low = new StringBuilder(end - i);
            double start = at;
            for(int k = i; k < end; k++) {
                char c = s.charAt(k);
                int code = c & 255;
                low.append((char)code);
                at += o.advance(c);
                if(used.get(code)) continue;
                used.set(code);
                b.append("/F").append(part).append(' ').append(code);
                if(o.character(c) != 0) b.append(String.format("/uni%04X{", (int)o.character(c)));
                else b.append("/a").append((int)c).append('{');
                b.append(o.draw(c, "d", null)).append("}A\n");
            }
            if(x != null) start = x[i];
            b.append("/F").append(part).append(' ');
            if(x != null) {
                // The ways from letter to letter
                b.append('[');
                for(int k = i; k < end; k++) file.number(k + 1 < end ? x[k + 1] - x[k] : 0, 4);
                b.append("] ");
            }
            file.quote(low.toString(), 0, low.length());
            b.append('[');
            file.number(dx, 4).number(dy, 4).number(-t.getShearX(), 4).number(-t.getScaleY(), 4).number(left + start * dx, 1).number(top + start * dy, 1);
            b.append(x == null ? "]T\n" : "]X\n");
        }
    }
}

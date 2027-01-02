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
import java.io.IOException;

/** Text in a PDF file, with the fonts that every PDF program has */
final class PdfFonts {
    private final PdfFile file;
    /** The number of the object for each font that was used */
    private final int[] fonts = new int[Outlines.NAMES.length];

    PdfFonts(PdfFile file) {
        this.file = file;
    }

    /** For a page: the names of the fonts and their objects */
    void list(StringBuffer s) {
        for(int i = 0; i < fonts.length; i++) if(fonts[i] != 0) s.append(" /F").append(i).append(' ').append(fonts[i]).append(" 0 R");
    }

    /** After the last page */
    void finish() throws IOException {
    }

    void text(int font, String s, AffineTransform t, float[] x) throws IOException {
        s = PageFile.codes(s);
        StringBuffer b = file.b;
        if(fonts[font] == 0) {
            int n = file.object();
            file.object(n, "<< /Type /Font /Subtype /Type1 /BaseFont /" + Outlines.NAMES[font] + " /Encoding /WinAnsiEncoding >>");
            fonts[font] = n;
        }
        b.append("BT /F").append(font).append(" 1 Tf ");
        double dx = t.getScaleX(), dy = t.getShearY(), left = t.getTranslateX(), top = t.getTranslateY();
        if(x != null) {
            left += x[0] * dx;
            top += x[0] * dy;
        }
        file.number(dx, 4).number(dy, 4).number(-t.getShearX(), 4).number(-t.getScaleY(), 4).number(left, 1).number(top, 1).b.append("Tm ");
        if(x == null) {
            file.quote(s, 0, s.length());
            b.append(" Tj ET\n");
            return;
        }
        // Spaces between letters, in thousandths
        Outlines o = Outlines.get(font);
        b.append('[');
        int from = 0;
        double at = x[0];
        for(int i = 0; i < s.length(); i++) {
            int space = (int)Math.round((at - x[i]) * 1000);
            if(space != 0) {
                file.quote(s, from, i);
                b.append(space);
                from = i;
                at = x[i];
            }
            at += o.advance(s.charAt(i) >= 128 && s.charAt(i) < 160 ? PageFile.MORE.charAt(s.charAt(i) - 128) : s.charAt(i));
        }
        file.quote(s, from, s.length());
        b.append("] TJ ET\n");
    }
}

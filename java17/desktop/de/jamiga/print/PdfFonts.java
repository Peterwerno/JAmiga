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
import java.awt.geom.Rectangle2D;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.BitSet;
import java.util.Map;
import java.util.TreeMap;
import java.util.zip.Deflater;
import java.util.zip.DeflaterOutputStream;

/**
 * Text in a PDF file, for the version with Java 17: the file has the letters
 * that are used in it (fonts of type 3). Each font there has up to 256 of them,
 * those whose codes differ only in the lower 8 bits.
 */
final class PdfFonts {
    /** 1 / Outlines.UNIT (PDF knows no 4.9E-4) */
    private static final String SCALE = "0.00048828125";

    private static final class Part {
        int object;
        final BitSet used = new BitSet(256);
    }

    private final PdfFile file;
    /** By the number of the font * 256 + the upper bits of the code */
    private final Map<Integer, Part> parts = new TreeMap<>();

    PdfFonts(PdfFile file) {
        this.file = file;
    }

    /** For a page: the names of the fonts and their objects */
    void list(StringBuffer s) {
        for(Map.Entry<Integer, Part> e : parts.entrySet()) s.append(" /F").append(e.getKey()).append(' ').append(e.getValue().object).append(" 0 R");
    }

    void text(int font, String s, AffineTransform t, float[] x) throws IOException {
        StringBuffer b = file.b;
        Outlines o = Outlines.get(font);
        double dx = t.getScaleX(), dy = t.getShearY(), left = t.getTranslateX(), top = t.getTranslateY();
        b.append("BT ");
        int current = -1;
        double at = 0;
        for(int i = 0, end; i < s.length(); i = end) {
            int part = s.charAt(i) >> 8;
            for(end = i + 1; end < s.length() && s.charAt(end) >> 8 == part; ) end++;
            part += font << 8;
            Part p = parts.get(part);
            if(p == null) {
                parts.put(part, p = new Part());
                // (it is written at the end, when all letters are known)
                p.object = file.object();
            }
            b.append("/F").append(part).append(" 1 Tf ");
            if(current < 0) file.number(dx, 4).number(dy, 4).number(-t.getShearX(), 4).number(-t.getScaleY(), 4).number(left, 1).number(top, 1).b.append("Tm ");
            current = part;
            StringBuilder low = new StringBuilder(end - i);
            for(int k = i; k < end; k++) {
                low.append((char)(s.charAt(k) & 255));
                p.used.set(s.charAt(k) & 255);
            }
            b.append('[');
            int from = i;
            if(x != null) for(int k = i; k < end; k++) {
                // Spaces between letters, in thousandths
                int space = (int)Math.round((at - x[k]) * 1000);
                if(space != 0) {
                    if(k > from) file.quote(low.toString(), from - i, k - i);
                    b.append(space);
                    from = k;
                    at -= space / 1000.0;
                }
                at += o.advance(s.charAt(k));
            }
            file.quote(low.toString(), from - i, end - i);
            b.append("] TJ ");
        }
        b.append("ET\n");
    }

    private final Deflater deflater = new Deflater(3);

    private int stream(String s) throws IOException {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        deflater.reset();
        try(DeflaterOutputStream d = new DeflaterOutputStream(b, deflater)) {
            d.write(s.getBytes(StandardCharsets.ISO_8859_1));
        }
        return file.stream("", b.toByteArray());
    }

    /** After the last page */
    void finish() throws IOException {
        for(Map.Entry<Integer, Part> e : parts.entrySet()) {
            Outlines o = Outlines.get(e.getKey() >> 8);
            int high = (e.getKey() & 255) << 8;
            BitSet used = e.getValue().used;
            StringBuilder procedures = new StringBuilder(), names = new StringBuilder(), widths = new StringBuilder(), meanings = new StringBuilder();
            Rectangle2D box = new Rectangle2D.Double();
            int known = 0;
            for(int i = used.nextSetBit(0), last = -2; i >= 0; i = used.nextSetBit(i + 1)) {
                char code = (char)(high + i);
                procedures.append("/a").append(i).append(' ').append(stream(o.draw(code, "d1", box))).append(" 0 R\n");
                if(i != last + 1) names.append(i);
                names.append("/a").append(i).append('\n');
                for(int k = last < 0 ? i : last + 1; k < i; k++) widths.append("0 ");
                widths.append(Math.round(o.advance(code) * Outlines.UNIT)).append('\n');
                if(o.character(code) != 0) {
                    // (not more than 100 in one table)
                    if(known++ % 100 == 0) meanings.append(known == 1 ? "" : "endbfchar\n").append("@ beginbfchar\n");
                    meanings.append(String.format("<%02X> <%04X>\n", i, (int)o.character(code)));
                }
                last = i;
            }
            StringBuilder font = new StringBuilder("<< /Type /Font /Subtype /Type3 /FontBBox [");
            font.append((int)box.getX()).append(' ').append((int)box.getY()).append(' ').append((int)box.getMaxX()).append(' ').append((int)box.getMaxY())
                .append("] /FontMatrix [").append(SCALE).append(" 0 0 ").append(SCALE).append(" 0 0] /Resources << >>\n/FirstChar ")
                .append(used.nextSetBit(0)).append(" /LastChar ").append(used.length() - 1).append(" /Widths [").append(widths)
                .append("]\n/Encoding << /Type /Encoding /Differences [").append(names).append("] >>\n/CharProcs <<\n").append(procedures).append(">>");
            if(known > 0) {
                // How many follow is in front of each table
                StringBuilder tables = new StringBuilder();
                int left = known;
                for(String s : meanings.toString().split("@")) {
                    if(s.isEmpty()) continue;
                    tables.append(Math.min(left, 100)).append(s);
                    left -= 100;
                }
                font.append(" /ToUnicode ").append(stream("/CIDInit /ProcSet findresource begin\n12 dict begin\nbegincmap\n" +
                    "/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> def\n/CMapName /Adobe-Identity-UCS def\n/CMapType 2 def\n" +
                    "1 begincodespacerange\n<00> <FF>\nendcodespacerange\n" + tables +
                    "endbfchar\nendcmap\nCMapName currentdict /CMap defineresource pop\nend\nend\n")).append(" 0 R");
            }
            file.object(e.getValue().object, font.append(" >>").toString());
        }
        deflater.end();
    }
}

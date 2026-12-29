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
import java.io.OutputStream;

/** Pages in PostScript (level 2), for printers and as a file */
final class PostScriptFile extends PageFile {
    private static final String[] WORDS = {
        "m\n", "l\n", "c\n", "h\n", "f\n", "ef\n", "s\n", "w\n", "ew\n", "q\n", "Q\n", "lw ", "lc ", "lj ", "ml ", "sd\n", "re\n"
    };

    private static final String PROLOG =
        "/m/moveto load def /l/lineto load def /c/curveto load def /h/closepath load def\n" +
        "/f/fill load def /ef/eofill load def /s/stroke load def /w{clip newpath}bind def /ew{eoclip newpath}bind def\n" +
        "/q/gsave load def /Q/grestore load def /lw/setlinewidth load def /lc/setlinecap load def\n" +
        "/lj/setlinejoin load def /ml/setmiterlimit load def /sd/setdash load def /g/setgray load def /rg/setrgbcolor load def\n" +
        "/re{4 2 roll moveto 1 index 0 rlineto 0 exch rlineto neg 0 rlineto closepath}bind def\n" +
        // font matrix text: every letter as wide as it is; the places come with xs
        "/T{q concat exch findfont setfont 0 0 moveto show Q}bind def\n" +
        "/X{q concat 3 -1 roll findfont setfont 0 0 moveto exch xshow Q}bind def\n" +
        // width height colours matrix: the data follow
        "/P{q concat 4 dict begin/n exch def/ih exch def/iw exch def/r currentfile/ASCII85Decode filter/RunLengthDecode filter def\n" +
        "/z iw n mul string def iw ih 8[1 0 0 1 0 0]{r z readstring pop}false n colorimage\n" +
        "r flushfile end Q}bind def\n" +
        // The characters of Windows
        "/E ISOLatin1Encoding 256 array copy def E 39/quotesingle put E 45/hyphen put E 96/grave put E 173/hyphen put\n" +
        "E 128[/Euro/.notdef/quotesinglbase/florin/quotedblbase/ellipsis/dagger/daggerdbl/circumflex/perthousand/Scaron\n" +
        "/guilsinglleft/OE/.notdef/Zcaron/.notdef/.notdef/quoteleft/quoteright/quotedblleft/quotedblright/bullet/endash\n" +
        "/emdash/tilde/trademark/scaron/guilsinglright/oe/.notdef/zcaron/Ydieresis]putinterval\n" +
        "/F{findfont dup length dict begin{1 index/FID ne{def}{pop pop}ifelse}forall/Encoding E def currentdict end\n" +
        "definefont pop}bind def\n";

    private final OutputStream out;
    private int pages;
    private final boolean[] fonts = new boolean[Outlines.NAMES.length];
    private final String title;

    PostScriptFile(OutputStream out, String title) {
        this.out = out;
        this.title = title;
    }

    String word(int what) {
        return WORDS[what];
    }

    void write(byte[] data, int length) throws IOException {
        out.write(data, 0, length);
    }

    void begin(double width, double height) throws IOException {
        if(pages == 0) {
            b.append("%!PS-Adobe-3.0\n%%Creator: JAmiga\n");
            if(title != null) {
                b.append("%%Title: ");
                quote(title.length() > 100 ? title.substring(0, 100) : title.replace('\n', ' '), 0, Math.min(100, title.length()));
                b.append('\n');
            }
            b.append("%%LanguageLevel: 2\n%%DocumentData: Clean7Bit\n%%Pages: (atend)\n%%EndComments\n%%BeginProlog\n/JAmiga 40 dict def JAmiga begin\n");
            b.append(PROLOG).append("end\n%%EndProlog\n");
        }
        pages++;
        int w = (int)Math.round(width), h = (int)Math.round(height);
        b.append("%%Page: ").append(pages).append(' ').append(pages).append("\n%%PageBoundingBox: 0 0 ").append(w).append(' ').append(h);
        // A printer without this paper takes what it has
        b.append("\n%%BeginPageSetup\n{<</PageSize[").append(w).append(' ').append(h).append("]>>setpagedevice}stopped{clear}if\n%%EndPageSetup\n");
        b.append("JAmiga begin save 0 ").append(h).append(" translate .1 -.1 scale\n");
        // (what is defined on a page is gone after it)
        for(int i = 0; i < fonts.length; i++) fonts[i] = false;
        reset();
    }

    void end() throws IOException {
        uncut();
        b.append("restore end showpage\n");
        flush();
        if(error != null) throw error;
    }

    void finish() throws IOException {
        b.append("%%Trailer\n%%Pages: ").append(pages).append("\n%%EOF\n");
        flush();
        if(error != null) throw error;
        out.flush();
    }

    void color(int argb) {
        // Nothing shines through here: as on white paper
        int c = Picture.mix(argb, 0xFFFFFF, argb >>> 24), red = c >> 16 & 255, green = c >> 8 & 255, blue = c & 255;
        if(red == green && green == blue) number(red / 255.0, 4).b.append("g\n");
        else number(red / 255.0, 4).number(green / 255.0, 4).number(blue / 255.0, 4).b.append("rg\n");
    }

    void letters(int font, String s, AffineTransform t, float[] x) {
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
            for(int i = 0; i < s.length(); i++) number(i + 1 < x.length && i + 1 < s.length() ? x[i + 1] - x[i] : 0, 4);
            b.append("] ");
        }
        quote(s, 0, s.length());
        double dx = t.getScaleX(), dy = t.getShearY(), left = t.getTranslateX(), top = t.getTranslateY();
        if(x != null) {
            left += x[0] * dx;
            top += x[0] * dy;
        }
        b.append('[');
        number(dx, 4).number(dy, 4).number(-t.getShearX(), 4).number(-t.getScaleY(), 4).number(left, 1).number(top, 1);
        b.append(x == null ? "]T\n" : "]X\n");
    }

    void picture(Picture p, AffineTransform t) throws IOException {
        if(!p.opaque) {
            // Without a mask of its own: the picture is cut off where the paper is to be seen
            b.append("q[");
            matrix(t).append("]concat\n");
            int[] v = p.pixels;
            for(int y = 0; y < p.height; y++)
                for(int x = 0, i = y * p.width; x < p.width; x++) {
                    if(v[i + x] >>> 24 < 8) continue;
                    int from = x;
                    while(x < p.width && v[i + x] >>> 24 >= 8) x++;
                    // Only one box where rows are the same
                    if(y > 0 && same(v, i - p.width, from, x, p.width)) continue;
                    int end = y + 1;
                    while(end < p.height && same(v, end * p.width, from, x, p.width)) end++;
                    b.append(from).append(' ').append(y).append(' ').append(x - from).append(' ').append(end - y).append(" re\n");
                    if(b.length() > 1500) flush();
                }
            b.append("0 0 m w\n");
            t = new AffineTransform();
        }
        boolean grey = isGrey(p);
        b.append(p.width).append(' ').append(p.height).append(grey ? " 1[" : " 3[");
        matrix(t).append("]P\n");
        flush();
        Packed data = new Packed(out);
        byte[] row = new byte[grey ? p.width : 3 * p.width];
        for(int y = 0; y < p.height; y++) {
            row(p, y, grey, row);
            if(!p.opaque) paper(p, y, grey, row);
            data.pack(row);
        }
        data.end();
        if(!p.opaque) b.append("Q\n");
    }

    /** Are exactly the pixels from - to visible, and not the ones beside them? */
    private static boolean same(int[] v, int row, int from, int to, int width) {
        if(from > 0 && v[row + from - 1] >>> 24 >= 8 || to < width && v[row + to] >>> 24 >= 8) return false;
        for(int x = from; x < to; x++) if(v[row + x] >>> 24 < 8) return false;
        return true;
    }

    /** What is only partly visible is mixed with white */
    private static void paper(Picture p, int y, boolean grey, byte[] row) {
        for(int x = 0, i = y * p.width; x < p.width; x++, i++) {
            int a = p.pixels[i] >>> 24;
            if(a == 255) continue;
            int c = Picture.mix(p.pixels[i], 0xFFFFFF, a);
            if(grey) row[x] = (byte)c;
            else {
                row[3 * x] = (byte)(c >> 16);
                row[3 * x + 1] = (byte)(c >> 8);
                row[3 * x + 2] = (byte)c;
            }
        }
    }

    private StringBuffer matrix(AffineTransform t) {
        number(t.getScaleX(), 4).number(t.getShearY(), 4).number(t.getShearX(), 4).number(t.getScaleY(), 4)
            .number(t.getTranslateX(), 4).number(t.getTranslateY(), 4);
        return b;
    }

    /** Run lengths, written with five printable characters for four bytes */
    private static final class Packed {
        private final OutputStream out;
        private final byte[] line = new byte[80];
        private int n, value, count;

        Packed(OutputStream out) {
            this.out = out;
        }

        void pack(byte[] d) throws IOException {
            for(int i = 0; i < d.length; ) {
                int run = 1;
                while(i + run < d.length && run < 128 && d[i + run] == d[i]) run++;
                if(run > 2) {
                    put(257 - run);
                    put(d[i]);
                    i += run;
                    continue;
                }
                int from = i;
                for(i += run; i < d.length && i - from < 127; i++)
                    if(i + 2 < d.length && d[i] == d[i + 1] && d[i] == d[i + 2]) break;
                put(i - from - 1);
                for(; from < i; from++) put(d[from]);
            }
        }

        private void put(int v) throws IOException {
            value = value << 8 | v & 255;
            if(++count == 4) {
                group(5);
                value = count = 0;
            }
        }

        private void group(int digits) throws IOException {
            if(value == 0 && digits == 5) line[n++] = 'z';
            else {
                long v = value & 0xFFFFFFFFL;
                for(int i = 4; i >= 0; i--) {
                    if(i < digits) line[n + i] = (byte)('!' + v % 85);
                    v /= 85;
                }
                n += digits;
            }
            if(n > 70) {
                line[n++] = '\n';
                out.write(line, 0, n);
                n = 0;
            }
        }

        void end() throws IOException {
            put(128);
            if(count > 0) {
                int digits = count + 1;
                value <<= 8 * (4 - count);
                group(digits);
            }
            line[n++] = '~';
            line[n++] = '>';
            line[n++] = '\n';
            out.write(line, 0, n);
        }
    }
}

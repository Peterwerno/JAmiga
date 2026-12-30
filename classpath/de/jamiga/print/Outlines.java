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
import java.awt.geom.AffineTransform;
import java.awt.geom.GeneralPath;
import java.io.DataInputStream;
import java.io.IOException;
import java.io.InputStream;

/**
 * The outlines of the letters for printing (made by ci/printfonts.py). They
 * are as wide as those of Helvetica, Times and Courier, the fonts that every
 * PostScript printer and every program for PDF files has.
 */
final class Outlines {
    static final int SANS = 0, SERIF = 4, MONO = 8;

    /** The names in PostScript; the number of a font is its place in here */
    static final String[] NAMES = {
        "Helvetica", "Helvetica-Bold", "Helvetica-Oblique", "Helvetica-BoldOblique",
        "Times-Roman", "Times-Bold", "Times-Italic", "Times-BoldItalic",
        "Courier", "Courier-Bold", "Courier-Oblique", "Courier-BoldOblique"
    };

    private static final Outlines[] all = new Outlines[12];

    /** The parts of a line, in letter heights */
    final float ascent, descent, leading, underline, thickness;
    private final float unit;
    private final char[] chars;
    /** The number of each character below 256 */
    private final short[] quick = new short[256];
    private final short[] widths;
    /** The width of each character in letter heights */
    private final float[] advances;
    private final char[] offsets;
    private final byte[] data;

    private Outlines(DataInputStream in) throws IOException {
        if(in.readInt() != 0x4A504631) throw new IOException("Not a font for printing");
        unit = 1f / in.readShort();
        ascent = in.readShort() * unit;
        descent = in.readShort() * unit;
        leading = in.readShort() * unit;
        underline = in.readShort() * unit;
        thickness = in.readShort() * unit;
        chars = new char[in.readShort()];
        widths = new short[in.readShort()];
        offsets = new char[widths.length + 1];
        for(int i = 0; i < chars.length; i++) {
            chars[i] = in.readChar();
            if(chars[i] < 256) quick[chars[i]] = (short)(i + 1);
        }
        advances = new float[widths.length];
        for(int i = 0; i < widths.length; i++) advances[i] = (widths[i] = in.readShort()) * unit;
        for(int i = 0; i < offsets.length; i++) offsets[i] = in.readChar();
        data = new byte[offsets[widths.length]];
        in.readFully(data);
    }

    /** A font by its number */
    static synchronized Outlines get(int number) {
        if(all[number] == null) {
            String name = "fonts/" + (number < 4 ? "sans" : number < 8 ? "serif" : "mono") + (number & 3);
            InputStream in = Outlines.class.getResourceAsStream(name);
            if(in == null) throw new Error("de/jamiga/print/" + name + " is missing");
            try {
                try {
                    all[number] = new Outlines(new DataInputStream(new java.io.BufferedInputStream(in, 4096)));
                }
                finally {
                    in.close();
                }
            }
            catch(IOException e) {
                throw new Error("de/jamiga/print/" + name + ": " + e);
            }
        }
        return all[number];
    }

    /** The number of the font that is most like this one */
    static int number(Font f) {
        String n = f.getName().toLowerCase(java.util.Locale.ENGLISH);
        int family = SANS;
        if(n.startsWith("mono") || n.startsWith("dialoginput") || n.indexOf("courier") >= 0 || n.startsWith("topaz") ||
           n.startsWith("letter") || n.indexOf("typewriter") >= 0) family = MONO;
        else if((n.startsWith("serif") || n.indexOf("times") >= 0 || n.startsWith("garnet") || n.indexOf("roman") >= 0) &&
                n.indexOf("sans") < 0) family = SERIF;
        return family + (f.isBold() ? 1 : 0) + (f.isItalic() ? 2 : 0);
    }

    static Outlines get(Font f) {
        return get(number(f));
    }

    /** Is there this character? */
    boolean has(char c) {
        return glyph(c) != 0;
    }

    private int glyph(char c) {
        if(c < 256) return quick[c];
        int a = 0, b = chars.length - 1;
        while(a <= b) {
            int m = (a + b) >> 1;
            if(chars[m] == c) return m + 1;
            if(chars[m] < c) a = m + 1;
            else b = m - 1;
        }
        return 0;
    }

    /** The width of a character, for a font of the size 1 */
    float advance(char c) {
        int g = glyph(c);
        return g == 0 && c < ' ' ? 0 : advances[g];
    }

    float advance(String s) {
        float w = 0;
        for(int i = 0, n = s.length(); i < n; i++) w += advance(s.charAt(i));
        return w;
    }

    /** Appends the outline of a character; t is for a font of the size 1, y goes down */
    void append(GeneralPath path, char c, AffineTransform t) {
        int g = glyph(c);
        if(g == 0 && c < ' ') return;
        float a = (float)t.getScaleX() * unit, b = (float)t.getShearY() * unit;
        float d = -(float)t.getShearX() * unit, e = -(float)t.getScaleY() * unit;
        append(path, g, 0, 0, a, b, d, e, (float)t.getTranslateX(), (float)t.getTranslateY());
    }

    /** The same for dots; the matrix is for a font of the size 1 */
    void append(Letters.Dots dots, char ch, float a, float b, float c, float d) {
        int g = glyph(ch);
        if(g == 0 && ch < ' ') return;
        float k = 256 * unit;
        append(dots, g, 0, 0, a * k, b * k, -c * k, -d * k, 0, 0);
    }

    /** @param to a GeneralPath or Dots */
    private void append(Object to, int glyph, int x, int y, float a, float b, float c, float d, float e, float f) {
        int p = offsets[glyph], n = data[p++] & 255;
        if(n == 255) {
            for(n = data[p++]; n > 0; n--, p += 6)
                append(to, word(p), x + (short)word(p + 2), y + (short)word(p + 4), a, b, c, d, e, f);
            return;
        }
        int sizes = p;
        p += n;
        float[] px = new float[64], py = new float[64];
        boolean[] on = new boolean[64];
        for(int i = 0; i < n; i++) {
            int count = data[sizes + i] & 255;
            if(count > px.length) {
                px = new float[count];
                py = new float[count];
                on = new boolean[count];
            }
            for(int k = 0; k < count; k++) {
                int v = 0, shift = 0, q;
                do {
                    q = data[p++];
                    v |= (q & 127) << shift;
                    shift += 7;
                } while(q < 0);
                on[k] = (v & 2) != 0;
                x += (v & 1) != 0 ? -(v >> 2) : v >> 2;
                v = shift = 0;
                do {
                    q = data[p++];
                    v |= (q & 127) << shift;
                    shift += 7;
                } while(q < 0);
                y += (v & 1) != 0 ? -(v >> 1) : v >> 1;
                px[k] = x * a + y * c + e;
                py[k] = x * b + y * d + f;
            }
            if(to instanceof GeneralPath) contour((GeneralPath)to, px, py, on, count);
            else contour((Letters.Dots)to, px, py, on, count);
        }
    }

    /** Between two points that are not on the curve there is one that is */
    private static void contour(GeneralPath path, float[] x, float[] y, boolean[] on, int n) {
        int first = 0;
        while(first < n && !on[first]) first++;
        float sx, sy;
        if(first == n) {
            first = 0;
            sx = (x[n - 1] + x[0]) / 2;
            sy = (y[n - 1] + y[0]) / 2;
        }
        else {
            sx = x[first];
            sy = y[first];
            if(++first == n) first = 0;
        }
        path.moveTo(sx, sy);
        float cx = 0, cy = 0;
        boolean control = false;
        for(int i = 0, k = first; i < n; i++) {
            if(on[k]) {
                if(control) path.quadTo(cx, cy, x[k], y[k]);
                else path.lineTo(x[k], y[k]);
                control = false;
            }
            else {
                if(control) path.quadTo(cx, cy, (cx + x[k]) / 2, (cy + y[k]) / 2);
                cx = x[k];
                cy = y[k];
                control = true;
            }
            if(++k == n) k = 0;
        }
        if(control) path.quadTo(cx, cy, sx, sy);
        path.closePath();
    }

    private static void contour(Letters.Dots dots, float[] px, float[] py, boolean[] on, int n) {
        int[] x = new int[n], y = new int[n];
        for(int i = 0; i < n; i++) {
            x[i] = (int)px[i];
            y[i] = (int)py[i];
        }
        int first = 0;
        while(first < n && !on[first]) first++;
        int sx, sy;
        if(first == n) {
            first = 0;
            sx = x[n - 1] + x[0] >> 1;
            sy = y[n - 1] + y[0] >> 1;
        }
        else {
            sx = x[first];
            sy = y[first];
            if(++first == n) first = 0;
        }
        dots.move(sx, sy);
        int cx = 0, cy = 0;
        boolean control = false;
        for(int i = 0, k = first; i < n; i++) {
            if(on[k]) {
                if(control) dots.curve(cx, cy, x[k], y[k]);
                else dots.line(x[k], y[k]);
                control = false;
            }
            else {
                if(control) dots.curve(cx, cy, cx + x[k] >> 1, cy + y[k] >> 1);
                cx = x[k];
                cy = y[k];
                control = true;
            }
            if(++k == n) k = 0;
        }
        if(control) dots.curve(cx, cy, sx, sy);
        else dots.line(sx, sy);
    }

    private int word(int p) {
        return (data[p] & 255) << 8 | data[p + 1] & 255;
    }
}

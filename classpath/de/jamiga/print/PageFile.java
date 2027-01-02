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

import java.awt.Rectangle;
import java.awt.Shape;
import java.awt.geom.AffineTransform;
import java.awt.geom.PathIterator;
import java.awt.geom.Rectangle2D;
import java.io.IOException;
import java.io.OutputStream;

/**
 * What PostScript and PDF have in common: pages that are described with
 * shapes and texts, and look the same in every size. The coordinates here
 * are tenths of points.
 */
abstract class PageFile extends Output {
    static final int UNITS = 10;

    /** What a page consists of goes in here, see flush() */
    final StringBuffer b = new StringBuffer();
    /** The first error; drawing cannot throw it */
    IOException error;

    /** Starts a page; the size is in points */
    abstract void begin(double width, double height) throws IOException;

    abstract void end() throws IOException;

    /** After the last page. The stream stays open. */
    abstract void finish() throws IOException;

    /** Writes what is in b */
    abstract void write(byte[] data, int length) throws IOException;

    private byte[] bytes = new byte[2048];

    final void flush() {
        int n = b.length();
        if(n > bytes.length) bytes = new byte[n + 1024];
        for(int i = 0; i < n; i++) bytes[i] = (byte)b.charAt(i);
        b.setLength(0);
        if(error == null) try {
            write(bytes, n);
        }
        catch(IOException e) {
            error = e;
        }
    }

    private void full() {
        if(b.length() > 1500) flush();
    }

    /** A number with up to one, or with digits up to four places after the point */
    final PageFile number(double d, int digits) {
        int k = digits == 1 ? 10 : 10000;
        long v = Math.round(d * k);
        if(v < 0) {
            b.append('-');
            v = -v;
        }
        int whole = (int)(v / k), rest = (int)(v % k);
        b.append(whole);
        if(rest != 0) {
            b.append('.');
            for(k /= 10; rest != 0; k /= 10) {
                b.append((char)('0' + rest / k));
                rest %= k;
            }
        }
        b.append(' ');
        return this;
    }

    /* ----- the words of the language ----- */

    /** PDF and PostScript name what they do differently */
    abstract String word(int what);

    static final int MOVE = 0, LINE = 1, CURVE = 2, CLOSE = 3, FILL = 4, FILL_ODD = 5, STROKE = 6, CLIP = 7, CLIP_ODD = 8,
        SAVE = 9, RESTORE = 10, WIDTH = 11, CAP = 12, JOIN = 13, LIMIT = 14, DASH = 15, RECTANGLE = 16;

    private int argb;
    private Shape[] clip;

    /** For the start of a page */
    final void reset() {
        argb = 0xFF000000;
        clip = NONE;
        state(false);
    }

    /** What a colour is when there is an alpha value */
    abstract void color(int argb);

    /** Called after everything goes back to the beginning of the page (clips can only become smaller) */
    void state(boolean restored) {
    }

    private void prepare(int argb, Shape[] clip) {
        cut(clip);
        if(argb != this.argb) {
            color(argb);
            this.argb = argb;
        }
        full();
    }

    private void cut(Shape[] clip) {
        if(clip == this.clip) return;
        boolean same = clip.length == this.clip.length;
        for(int i = 0; same && i < clip.length; i++) same = clip[i] == this.clip[i];
        if(!same) {
            if(this.clip.length > 0) b.append(word(RESTORE));
            if(clip.length > 0) b.append(word(SAVE));
            for(int i = 0; i < clip.length; i++) b.append(word(path(clip[i]) ? CLIP_ODD : CLIP));
            argb = 0xFF000000;
            state(true);
        }
        this.clip = clip;
    }

    /** At the end of a page */
    final void uncut() {
        cut(NONE);
    }

    /** @return true: what is inside is decided by the even-odd rule */
    private boolean path(Shape s) {
        if(s instanceof Rectangle2D) {
            Rectangle2D r = (Rectangle2D)s;
            number(r.getX(), 1).number(r.getY(), 1).number(r.getWidth(), 1).number(r.getHeight(), 1);
            b.append(word(RECTANGLE));
            return false;
        }
        PathIterator i = s.getPathIterator(null);
        float[] c = new float[6];
        float x = 0, y = 0;
        boolean any = false;
        for(; !i.isDone(); i.next()) {
            any = true;
            switch(i.currentSegment(c)) {
                case PathIterator.SEG_MOVETO:
                    number(x = c[0], 1).number(y = c[1], 1);
                    b.append(word(MOVE));
                    break;
                case PathIterator.SEG_LINETO:
                    number(x = c[0], 1).number(y = c[1], 1);
                    b.append(word(LINE));
                    break;
                case PathIterator.SEG_QUADTO:
                    number((x + 2 * c[0]) / 3, 1).number((y + 2 * c[1]) / 3, 1).number((c[2] + 2 * c[0]) / 3, 1).number((c[3] + 2 * c[1]) / 3, 1)
                        .number(x = c[2], 1).number(y = c[3], 1);
                    b.append(word(CURVE));
                    break;
                case PathIterator.SEG_CUBICTO:
                    number(c[0], 1).number(c[1], 1).number(c[2], 1).number(c[3], 1).number(x = c[4], 1).number(y = c[5], 1);
                    b.append(word(CURVE));
                    break;
                case PathIterator.SEG_CLOSE:
                    b.append(word(CLOSE));
                    break;
            }
            full();
        }
        // Nothing is inside of nothing
        if(!any) b.append("0 0 ").append(word(MOVE)).append(word(CLOSE));
        return i.getWindingRule() == PathIterator.WIND_EVEN_ODD;
    }

    void fill(Shape s, int argb, Shape[] clip) {
        prepare(argb, clip);
        b.append(word(path(s) ? FILL_ODD : FILL));
    }

    void stroke(Shape s, float width, int cap, int join, float limit, float[] dash, float phase, int argb, Shape[] clip) {
        prepare(argb, clip);
        b.append(word(SAVE));
        number(width, 1).b.append(word(WIDTH));
        if(cap != 0) b.append(cap).append(' ').append(word(CAP));
        if(join != 0) b.append(join).append(' ').append(word(JOIN));
        else if(limit != 10) number(Math.max(1, limit), 1).b.append(word(LIMIT));
        if(dash != null) {
            b.append("[ ");
            for(int i = 0; i < dash.length; i++) number(dash[i], 1);
            b.append("] ");
            number(phase, 1).b.append(word(DASH));
        }
        path(s);
        b.append(word(STROKE));
        b.append(word(RESTORE));
    }

    void text(int font, String s, AffineTransform t, float[] x, int argb, Shape[] clip) {
        prepare(argb, clip);
        try {
            letters(font, s, t, x);
        }
        catch(IOException e) {
            if(error == null) error = e;
        }
    }

    abstract void letters(int font, String s, AffineTransform t, float[] x) throws IOException;

    void image(Picture p, AffineTransform t, Shape[] clip) {
        // Not more than about 300 pixels for an inch
        while(p.width > 1 && p.height > 1 && Math.sqrt(Math.abs(t.getDeterminant())) < 72.0 * UNITS / 600) {
            Picture h = p.half();
            t = new AffineTransform(t);
            t.scale((double)p.width / h.width, (double)p.height / h.height);
            p = h;
        }
        if(clip.length > 0) {
            Rectangle2D r = t.createTransformedShape(new Rectangle(0, 0, p.width, p.height)).getBounds2D();
            for(int i = 0; i < clip.length; i++) if(!r.intersects(clip[i].getBounds2D())) return;
        }
        prepare(argb, clip);
        flush();
        if(error == null) try {
            picture(p, t);
        }
        catch(IOException e) {
            error = e;
        }
    }

    abstract void picture(Picture p, AffineTransform t) throws IOException;

    /* ----- characters ----- */

    /** The characters 0x80 to 0x9F of the character set 1252 */
    static final String MORE = "\u20AC\0\u201A\u0192\u201E\u2026\u2020\u2021\u02C6\u2030\u0160\u2039\u0152\0\u017D\0" +
        "\0\u2018\u2019\u201C\u201D\u2022\u2013\u2014\u02DC\u2122\u0161\u203A\u0153\0\u017E\u0178";

    static String codes(String s) {
        StringBuffer b = new StringBuffer(s.length());
        for(int i = 0; i < s.length(); i++) b.append((char)code(s.charAt(i)));
        return b.toString();
    }

    private static int code(char c) {
        if(c >= ' ' && c < 127 || c >= 160 && c < 256) return c;
        int i = c < ' ' ? -1 : MORE.indexOf(c);
        // (characters that there are not: a box or a space)
        return i >= 0 ? 128 + i : c < ' ' ? ' ' : '?';
    }

    /** Appends a text in brackets */
    final void quote(String s, int from, int to) {
        b.append('(');
        for(int i = from; i < to; i++) {
            char c = s.charAt(i);
            if(c == '(' || c == ')' || c == '\\') b.append('\\').append(c);
            else if(c >= ' ' && c < 127) b.append(c);
            else b.append('\\').append((char)('0' + (c >> 6))).append((char)('0' + (c >> 3 & 7))).append((char)('0' + (c & 7)));
        }
        b.append(')');
    }

    /** Is it black and white with everything between? */
    static boolean isGrey(Picture p) {
        int[] v = p.pixels;
        for(int i = p.width * p.height; --i >= 0; ) {
            int c = v[i];
            if((c >> 8 & 255) != (c & 255) || (c >> 16 & 255) != (c & 255)) return false;
        }
        return true;
    }

    /** Copies one row, with one or three bytes for each pixel */
    static void row(Picture p, int y, boolean grey, byte[] to) {
        for(int x = 0, i = y * p.width, k = 0; x < p.width; x++) {
            int c = p.pixels[i++];
            if(!grey) {
                to[k++] = (byte)(c >> 16);
                to[k++] = (byte)(c >> 8);
            }
            to[k++] = (byte)c;
        }
    }
}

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
import java.awt.geom.GeneralPath;
import java.awt.geom.NoninvertibleTransformException;
import java.awt.geom.Rectangle2D;
import java.util.Hashtable;

/**
 * The dots of a printer: some rows of the page (a band) at a time, as there
 * is hardly memory for a whole page. Each band is drawn on its own.
 */
final class Raster extends Output {
    private final int width;
    /** 0x00RRGGBB, for the rows top to bottom (exclusive) */
    final int[] pixels;
    private int top, bottom;

    Raster(int width, int rows) {
        this.width = width;
        pixels = new int[width * rows];
    }

    /** Starts the next band with white paper */
    void start(int top, int rows) {
        this.top = top;
        bottom = top + rows;
        int[] p = pixels;
        int n = width * rows, done = Math.min(n, 256);
        for(int i = 0; i < done; i++) p[i] = 0xFFFFFF;
        while(done < n) {
            int k = Math.min(done, n - done);
            System.arraycopy(p, 0, p, done, k);
            done += k;
        }
        maskFor = null;
    }

    /* ----- what is cut off ----- */

    private Shape[] maskFor;
    /** The box around all, and for clips that are no rectangles the pixels of each row, else null */
    private int left, right, upper, lower;
    private int[][] mask;

    private void prepare(Shape[] clip) {
        if(same(clip, maskFor)) return;
        maskFor = clip;
        mask = null;
        left = 0;
        right = width;
        upper = top;
        lower = bottom;
        for(int i = 0; i < clip.length; i++) {
            Rectangle2D r = clip[i].getBounds2D();
            left = Math.max(left, round(r.getX()));
            right = Math.min(right, round(r.getMaxX()));
            upper = Math.max(upper, round(r.getY()));
            lower = Math.min(lower, round(r.getMaxY()));
        }
        for(int i = 0; i < clip.length; i++) {
            if(clip[i] instanceof Rectangle2D) continue;
            final int[][] before = mask, rows = new int[bottom - top][];
            new Scan() {
                void row(int y, int[] pairs, int n) {
                    int[] r = new int[n];
                    System.arraycopy(pairs, 0, r, 0, n);
                    if(before != null) r = both(r, before[y - top]);
                    rows[y - top] = r;
                }
            }.run(clip[i], upper, lower, false);
            mask = rows;
        }
    }

    private static boolean same(Shape[] a, Shape[] b) {
        if(a == b) return true;
        if(a == null || b == null || a.length != b.length) return false;
        for(int i = 0; i < a.length; i++) if(a[i] != b[i]) return false;
        return true;
    }

    private static int[] both(int[] a, int[] b) {
        if(b == null) return null;
        int[] r = new int[a.length + b.length];
        int n = 0;
        for(int i = 0, k = 0; i < a.length && k < b.length; ) {
            int from = Math.max(a[i], b[k]), to = Math.min(a[i + 1], b[k + 1]);
            if(from < to) {
                r[n++] = from;
                r[n++] = to;
            }
            if(a[i + 1] < b[k + 1]) i += 2;
            else k += 2;
        }
        int[] s = new int[n];
        System.arraycopy(r, 0, s, 0, n);
        return s;
    }

    private static int round(double d) {
        return (int)Math.floor(d + 0.5);
    }

    /** Can something with these bounds be seen? */
    private boolean visible(double x, double y, double right, double bottom) {
        return y <= lower && bottom >= upper && x <= this.right && right >= left;
    }

    /* ----- colours ----- */

    /** Pixels in one row; x and right are not checked against the box yet */
    private void span(int y, int x, int right, int argb) {
        if(x < left) x = left;
        if(right > this.right) right = this.right;
        if(x >= right) return;
        if(mask == null) paint(y, x, right, argb);
        else {
            int[] m = mask[y - top];
            if(m == null) return;
            for(int i = 0; i < m.length && m[i] < right; i += 2)
                if(m[i + 1] > x) paint(y, Math.max(x, m[i]), Math.min(right, m[i + 1]), argb);
        }
    }

    private void paint(int y, int x, int right, int argb) {
        int[] p = pixels;
        int i = (y - top) * width, end = i + right, a = argb >>> 24;
        i += x;
        if(a == 255) {
            argb &= 0xFFFFFF;
            while(i < end) p[i++] = argb;
        }
        else for(; i < end; i++) p[i] = Picture.mix(argb, p[i], a);
    }

    private int colour;
    private final Scan filler = new Scan() {
        void row(int y, int[] pairs, int n) {
            for(int i = 0; i < n; i += 2) span(y, pairs[i], pairs[i + 1], colour);
        }
    };

    void fill(Shape s, int argb, Shape[] clip) {
        if(argb >>> 24 == 0) return;
        prepare(clip);
        Rectangle2D r = s instanceof Rectangle2D ? (Rectangle2D)s : s.getBounds2D();
        if(!visible(r.getX(), r.getY(), r.getMaxX(), r.getMaxY())) return;
        if(s == r) {
            int x = round(r.getX()), y = round(r.getY()), x2 = round(r.getMaxX()), y2 = round(r.getMaxY());
            // A thin line does not vanish
            if(x2 == x && r.getWidth() > 0) x2++;
            if(y2 == y && r.getHeight() > 0) y2++;
            y2 = Math.min(y2, lower);
            for(y = Math.max(y, upper); y < y2; y++) span(y, x, x2, argb);
            return;
        }
        colour = argb;
        filler.run(s, upper, lower, false);
    }

    /* ----- text ----- */

    /** The pixels of the letters of one font in one size */
    private static final class Letters extends Scan {
        final Outlines outlines;
        final AffineTransform t;
        /** For each character: first row, last row + 1, then for each row the number of values, and the values */
        final Hashtable all = new Hashtable();
        private int[] data = new int[256];
        private int n, y;

        Letters(int font, AffineTransform t) {
            outlines = Outlines.get(font);
            this.t = t;
        }

        int[] get(char c) {
            Character key = new Character(c);
            int[] r = (int[])all.get(key);
            if(r == null) {
                GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
                outlines.append(path, c, t);
                Rectangle b = path.getBounds();
                n = 2;
                y = b.y;
                run(path, b.y, b.y + b.height + 1, true);
                r = new int[n];
                System.arraycopy(data, 0, r, 0, n);
                r[0] = b.y;
                r[1] = y;
                all.put(key, r);
            }
            return r;
        }

        void row(int y, int[] pairs, int count) {
            int need = n + count + 1 + y - this.y;
            if(need > data.length) {
                int[] d = new int[2 * need];
                System.arraycopy(data, 0, d, 0, n);
                data = d;
            }
            while(this.y < y) {
                data[n++] = 0;
                this.y++;
            }
            data[n++] = count;
            System.arraycopy(pairs, 0, data, n, count);
            n += count;
            this.y++;
        }
    }

    private final Hashtable fonts = new Hashtable();
    private Letters letters;
    private int lettersFont = -1;

    private Letters letters(int font, AffineTransform t) {
        double a = t.getScaleX(), b = t.getShearY(), c = t.getShearX(), d = t.getScaleY();
        if(letters != null && font == lettersFont) {
            AffineTransform o = letters.t;
            if(a == o.getScaleX() && b == o.getShearY() && c == o.getShearX() && d == o.getScaleY()) return letters;
        }
        String key = font + " " + (float)a + " " + (float)b + " " + (float)c + " " + (float)d;
        Letters l = (Letters)fonts.get(key);
        if(l == null) {
            if(fonts.size() >= 12) fonts.clear();
            fonts.put(key, l = new Letters(font, new AffineTransform(a, b, c, d, 0, 0)));
        }
        lettersFont = font;
        return letters = l;
    }

    void text(int font, String s, AffineTransform t, float[] x, int argb, Shape[] clip) {
        if(argb >>> 24 == 0) return;
        prepare(clip);
        double ax = t.getScaleX(), ay = t.getShearY(), px = t.getTranslateX(), py = t.getTranslateY();
        // How far a letter can reach from its place
        double size = 1.2 * (Math.abs(ax) + Math.abs(ay) + Math.abs(t.getShearX()) + Math.abs(t.getScaleY()));
        // Letters as high as the paper are better drawn at once
        boolean large = size > 1500;
        Letters l = large ? null : letters(font, t);
        Outlines o = Outlines.get(font);
        if(ay == 0 && !visible(-1e9, py - size, 1e9, py + size)) return;
        double at = 0;
        for(int i = 0, n = s.length(); i < n; i++) {
            char c = s.charAt(i);
            if(x != null) at = x[i];
            double gx = px + ax * at, gy = py + ay * at;
            at += o.advance(c);
            if(c <= ' ' || !visible(gx - size, gy - size, gx + size, gy + size)) continue;
            if(large) {
                GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
                o.append(path, c, new AffineTransform(ax, ay, t.getShearX(), t.getScaleY(), gx, gy));
                fill(path, argb, clip);
                continue;
            }
            int[] d = l.get(c);
            int dx = round(gx), dy = round(gy), end = Math.min(d[1] + dy, lower);
            for(int y = d[0] + dy, k = 2; y < end; y++) {
                int count = d[k++];
                if(y >= upper) for(int j = k; j < k + count; j += 2) span(y, d[j] + dx, d[j + 1] + dx, argb);
                k += count;
            }
        }
    }

    /* ----- pictures ----- */

    void image(Picture p, AffineTransform t, Shape[] clip) {
        prepare(clip);
        // Smaller ones: the average of the pixels, not only some of them
        while(p.width > 1 && p.height > 1 && Math.sqrt(Math.abs(t.getDeterminant())) <= 0.55) {
            Picture h = p.half();
            t = new AffineTransform(t);
            t.scale((double)p.width / h.width, (double)p.height / h.height);
            p = h;
        }
        final AffineTransform back;
        try {
            back = t.createInverse();
        }
        catch(NoninvertibleTransformException e) {
            return;
        }
        Shape area = t.createTransformedShape(new Rectangle(0, 0, p.width, p.height));
        Rectangle2D r = area.getBounds2D();
        if(!visible(r.getX(), r.getY(), r.getMaxX(), r.getMaxY())) return;
        final int[] from = p.pixels;
        final int w = p.width, h = p.height, ux = (int)(back.getScaleX() * 65536), uy = (int)(back.getShearY() * 65536);
        final double sx = back.getShearX(), sy = back.getScaleY(), x0 = back.getTranslateX(), y0 = back.getTranslateY();
        new Scan() {
            void row(int y, int[] pairs, int n) {
                for(int i = 0; i < n; i += 2) {
                    int a = Math.max(left, pairs[i]), b = Math.min(right, pairs[i + 1]);
                    if(mask == null) part(y, a, b);
                    else {
                        int[] m = mask[y - top];
                        if(m == null) return;
                        for(int k = 0; k < m.length && m[k] < b; k += 2)
                            if(m[k + 1] > a) part(y, Math.max(a, m[k]), Math.min(b, m[k + 1]));
                    }
                }
            }

            private void part(int y, int x, int end) {
                if(x >= end) return;
                int fx = (int)(((x + 0.5) * back.getScaleX() + (y + 0.5) * sx + x0) * 65536);
                int fy = (int)(((x + 0.5) * back.getShearY() + (y + 0.5) * sy + y0) * 65536);
                int[] to = pixels;
                int line = (y - top) * width;
                for(int i = line + x; i < line + end; i++, fx += ux, fy += uy) {
                    int px = fx >> 16, py = fy >> 16;
                    if(px < 0) px = 0;
                    else if(px >= w) px = w - 1;
                    if(py < 0) py = 0;
                    else if(py >= h) py = h - 1;
                    int c = from[py * w + px], a = c >>> 24;
                    if(a == 255) to[i] = c & 0xFFFFFF;
                    else if(a != 0) to[i] = Picture.mix(c, to[i], a);
                }
            }
        }.run(area, upper, lower, false);
    }
}

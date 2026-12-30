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
import java.util.Hashtable;

/**
 * Letters as dots, for text on the screen that is scaled or turned. Each is
 * calculated only once in a size; the last few fonts are kept.
 */
final class Letters {
    private static final Letters[] kept = new Letters[16];
    private static int next;

    private final int number;
    private final double a, b, c, d;
    private final int[][] quick = new int[256][];
    private final Hashtable others = new Hashtable();

    private Letters(int number, double a, double b, double c, double d) {
        this.number = number;
        this.a = a;
        this.b = b;
        this.c = c;
        this.d = d;
    }

    /** @param a the matrix, for a font of the size 1: a and b for x, c and d for y */
    static synchronized Letters get(Font f, double a, double b, double c, double d) {
        int n = Outlines.number(f);
        for(int i = 0; i < kept.length; i++) {
            Letters l = kept[i];
            if(l != null && l.number == n && l.a == a && l.b == b && l.c == c && l.d == d) return l;
        }
        next = (next + 1) % kept.length;
        return kept[next] = new Letters(n, a, b, c, d);
    }

    /** Rectangles, four numbers each: x, y, width and height, from the start of the baseline */
    synchronized int[] get(char ch) {
        int[] r = ch < 256 ? quick[ch] : (int[])others.get(new Character(ch));
        if(r != null) return r;
        Dots s = new Dots(Math.abs(d) + Math.abs(c) < 12);
        Outlines.get(number).append(s, ch, (float)a, (float)b, (float)c, (float)d);
        r = s.rectangles();
        if(ch < 256) quick[ch] = r;
        else others.put(new Character(ch), r);
        return r;
    }

    /** Collects lines, in 1/256 of dots, and finds out what is inside */
    static final class Dots {
        private int[] edges = new int[256];
        private int used, x, y;
        /** Two lines through each row of dots, or thin parts of small letters would be lost */
        private final boolean small;

        Dots(boolean small) {
            this.small = small;
        }

        void move(int x, int y) {
            this.x = x;
            this.y = y;
        }

        void line(int toX, int toY) {
            if(toY != y) {
                if(used + 4 > edges.length) {
                    int[] more = new int[2 * used];
                    System.arraycopy(edges, 0, more, 0, used);
                    edges = more;
                }
                edges[used] = x;
                edges[used + 1] = y;
                edges[used + 2] = toX;
                edges[used + 3] = toY;
                used += 4;
            }
            x = toX;
            y = toY;
        }

        void curve(int cx, int cy, int toX, int toY) {
            int x0 = x, y0 = y, bend = Math.abs(x0 - 2 * cx + toX) + Math.abs(y0 - 2 * cy + toY);
            int shift = bend < 200 ? 0 : bend < 800 ? 1 : bend < 6000 ? 2 : 3, n = 1 << shift;
            for(int i = 1; i < n; i++) {
                int j = n - i;
                line(j * j * x0 + 2 * i * j * cx + i * i * toX >> 2 * shift, j * j * y0 + 2 * i * j * cy + i * i * toY >> 2 * shift);
            }
            line(toX, toY);
        }

        int[] rectangles() {
            if(used == 0) return new int[0];
            int left = Integer.MAX_VALUE, right = Integer.MIN_VALUE, top = left, bottom = right;
            for(int i = 0; i < used; i += 2) {
                if(edges[i] < left) left = edges[i];
                if(edges[i] > right) right = edges[i];
                if(edges[i + 1] < top) top = edges[i + 1];
                if(edges[i + 1] > bottom) bottom = edges[i + 1];
            }
            left >>= 8;
            right = (right >> 8) + 1;
            top >>= 8;
            bottom = (bottom >> 8) + 1;
            int width = right - left + 1;
            // The last row, to make one rectangle of equal ones
            int[] result = new int[64], cross = new int[used >> 2];
            int n = 0;
            boolean[] row = new boolean[width + 1];
            int before = 0, beforeEnd = 0;
            for(int y = top; y < bottom; y++) {
                for(int i = 0; i < width; i++) row[i] = false;
                if(small) {
                    scan(row, left, (y << 8) + 64, cross);
                    scan(row, left, (y << 8) + 192, cross);
                }
                else scan(row, left, (y << 8) + 128, cross);
                int start = n;
                for(int x = 0; x < width; x++) {
                    if(!row[x]) continue;
                    int from = x;
                    while(row[x]) x++;
                    int k = before;
                    while(k < beforeEnd && (result[k] != from + left || result[k + 2] != x - from || result[k + 1] + result[k + 3] != y)) k += 4;
                    if(k < beforeEnd) {
                        result[k + 3]++;
                        continue;
                    }
                    if(n + 4 > result.length) {
                        int[] more = new int[2 * n];
                        System.arraycopy(result, 0, more, 0, n);
                        result = more;
                    }
                    result[n] = from + left;
                    result[n + 1] = y;
                    result[n + 2] = x - from;
                    result[n + 3] = 1;
                    n += 4;
                }
                // (those that go on may be from a row further up)
                before = start > 32 ? start - 32 : 0;
                beforeEnd = n;
            }
            int[] r = new int[n];
            System.arraycopy(result, 0, r, 0, n);
            return r;
        }

        /** Marks the dots that a line at this height meets inside */
        private void scan(boolean[] row, int left, int at, int[] cross) {
            int n = 0;
            for(int i = 0; i < used; i += 4) {
                int y1 = edges[i + 1], y2 = edges[i + 3];
                if(y1 <= at ? y2 <= at : y2 > at) continue;
                int x1 = edges[i], v = x1 + (int)((long)(edges[i + 2] - x1) * (at - y1) / (y2 - y1));
                // The direction is in the lowest bit
                v = v << 1 | (y2 > y1 ? 1 : 0);
                int k = n++;
                while(k > 0 && cross[k - 1] > v) {
                    cross[k] = cross[k - 1];
                    k--;
                }
                cross[k] = v;
            }
            int winding = 0;
            for(int i = 0; i < n; i++) {
                int old = winding;
                winding += (cross[i] & 1) != 0 ? 1 : -1;
                if(old != 0 || i + 1 >= n) continue;
                // From here to where it is 0 again
                int from = cross[i] >> 1;
                while(winding != 0 && ++i < n) winding += (cross[i] & 1) != 0 ? 1 : -1;
                int to = cross[i < n ? i : n - 1] >> 1;
                int x1 = (from + 127 >> 8) - left, x2 = (to + 127 >> 8) - left;
                // (nothing gets lost)
                if(x2 <= x1) x2 = (x1 = (from + to >> 9) - left) + 1;
                for(int x = x1; x < x2; x++) row[x] = true;
            }
        }
    }
}

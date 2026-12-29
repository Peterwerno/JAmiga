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

import java.awt.Shape;
import java.awt.geom.PathIterator;

/**
 * Finds the pixels in a shape: those whose centre is inside. For each row the
 * method row() gets where they begin and end, in pairs from left to right.
 */
abstract class Scan {
    /** x in 1/65536 pixels, what it changes by from row to row, last row, 1 or -1 */
    private int[] x = new int[64], step = new int[64], last = new int[64], next = new int[64];
    private byte[] way = new byte[64];
    private int n;
    /** The first edge that begins in each row */
    private int[] first;
    private int top, bottom, lowest, highest;
    private int[] active = new int[32], pairs = new int[32];

    /** pairs[0] to pairs[1] (exclusive), pairs[2] to pairs[3], ... count: the number of values */
    abstract void row(int y, int[] pairs, int count);

    /**
     * Goes through the rows of a shape from top to bottom (exclusive)
     *
     * @param thin what is narrower than a pixel gets one, too
     */
    final void run(Shape s, int top, int bottom, boolean thin) {
        if(top >= bottom) return;
        this.top = top;
        this.bottom = bottom;
        if(first == null || first.length < bottom - top) first = new int[bottom - top];
        for(int i = bottom - top; --i >= 0; ) first[i] = -1;
        n = 0;
        lowest = bottom;
        highest = top;
        PathIterator i = s.getPathIterator(null, 0.2);
        boolean odd = i.getWindingRule() == PathIterator.WIND_EVEN_ODD;
        float[] c = new float[6];
        float sx = 0, sy = 0, px = 0, py = 0;
        for(; !i.isDone(); i.next()) {
            switch(i.currentSegment(c)) {
                case PathIterator.SEG_MOVETO:
                    if(px != sx || py != sy) edge(px, py, sx, sy);
                    px = sx = c[0];
                    py = sy = c[1];
                    break;
                case PathIterator.SEG_LINETO:
                    edge(px, py, px = c[0], py = c[1]);
                    break;
                case PathIterator.SEG_CLOSE:
                    if(px != sx || py != sy) edge(px, py, sx, sy);
                    px = sx;
                    py = sy;
                    break;
            }
        }
        if(px != sx || py != sy) edge(px, py, sx, sy);
        rows(odd, thin);
    }

    private void edge(float x1, float y1, float x2, float y2) {
        int way = 1;
        if(y1 > y2) {
            float t = x1;
            x1 = x2;
            x2 = t;
            t = y1;
            y1 = y2;
            y2 = t;
            way = -1;
        }
        // The rows whose middle is between them
        if(y2 <= top || y1 >= bottom) return;
        int from = (int)Math.ceil(y1 - 0.5f), to = (int)Math.ceil(y2 - 0.5f);
        if(from < top) from = top;
        if(to > bottom) to = bottom;
        if(from >= to) return;
        if(n == x.length) grow();
        double slope = (double)(x2 - x1) / (y2 - y1), at = x1 + (from + 0.5 - y1) * slope;
        x[n] = fixed(at);
        step[n] = fixed(slope);
        // (nearly level edges: at the end it must not be beyond the end)
        last[n] = to;
        this.way[n] = (byte)way;
        next[n] = first[from - top];
        first[from - top] = n++;
        if(from < lowest) lowest = from;
        if(to > highest) highest = to;
    }

    private static int fixed(double d) {
        return d >= 32000 ? 32000 << 16 : d <= -32000 ? -32000 << 16 : (int)(d * 65536);
    }

    private void grow() {
        int m = 2 * n;
        x = longer(x, m);
        step = longer(step, m);
        last = longer(last, m);
        next = longer(next, m);
        byte[] w = new byte[m];
        System.arraycopy(way, 0, w, 0, n);
        way = w;
    }

    private static int[] longer(int[] a, int n) {
        int[] b = new int[n];
        System.arraycopy(a, 0, b, 0, a.length);
        return b;
    }

    private void rows(boolean odd, boolean thin) {
        int[] x = this.x, active = this.active;
        int count = 0;
        for(int y = lowest; y < highest; y++) {
            // Edges that end, and those that begin
            int k = 0;
            for(int i = 0; i < count; i++) if(last[active[i]] > y) active[k++] = active[i];
            count = k;
            for(int e = first[y - top]; e >= 0; e = next[e]) {
                if(count == active.length) this.active = active = longer(active, 2 * count);
                active[count++] = e;
            }
            if(count == 0) continue;
            // Mostly they are in order already
            for(int i = 1; i < count; i++) {
                int e = active[i], v = x[e], j = i;
                for(; j > 0 && x[active[j - 1]] > v; j--) active[j] = active[j - 1];
                active[j] = e;
            }
            if(pairs.length < count + 2) pairs = new int[2 * count + 2];
            int[] pairs = this.pairs;
            int wind = 0, p = 0;
            for(int i = 0; i < count; i++) {
                int e = active[i], before = wind;
                wind = odd ? wind ^ 1 : wind + way[e];
                if((before == 0) == (wind == 0)) continue;
                int at = x[e] + 0x7FFF >> 16;
                if(wind != 0) {
                    if(p > 0 && pairs[p - 1] >= at) p--;     // goes on
                    else pairs[p++] = at;
                }
                else {
                    int from = pairs[p - 1];
                    if((p & 1) == 0) continue;
                    if(at > from) pairs[p++] = at;
                    else if(thin) pairs[p++] = from + 1;
                    else p--;
                }
            }
            if((p & 1) != 0) p--;
            if(p > 0) row(y, pairs, p);
            for(int i = 0; i < count; i++) x[active[i]] += step[active[i]];
        }
    }
}

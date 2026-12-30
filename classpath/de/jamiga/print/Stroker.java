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

import java.awt.BasicStroke;
import java.awt.Shape;
import java.awt.geom.GeneralPath;
import java.awt.geom.PathIterator;

/** Makes areas of lines: a polygon for each piece, and one for each corner */
final class Stroker {
    private final float limit;
    private final double h;
    private final int cap, join;
    private final float[] dash;
    private final float phase;
    private GeneralPath path;

    /** The points of the line, and its directions */
    private double[] x = new double[32], y = new double[32];
    private int n;

    Stroker(float width, int cap, int join, float limit, float[] dash, float phase) {
        h = width / 2;
        this.cap = cap;
        this.join = join;
        this.limit = limit;
        double sum = 0;
        if(dash != null) for(int i = 0; i < dash.length; i++) sum += dash[i];
        this.dash = sum > 0.5 ? dash : null;
        this.phase = phase;
    }

    /** Overlapping polygons that all turn the same way */
    GeneralPath outline(Shape s) {
        path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
        float[] c = new float[6];
        double sx = 0, sy = 0;
        n = 0;
        for(PathIterator i = s.getPathIterator(null, 0.2); !i.isDone(); i.next()) {
            switch(i.currentSegment(c)) {
                case PathIterator.SEG_MOVETO:
                    end(false);
                    add(sx = c[0], sy = c[1]);
                    break;
                case PathIterator.SEG_LINETO:
                    if(n == 0) add(sx, sy);
                    add(c[0], c[1]);
                    break;
                case PathIterator.SEG_CLOSE:
                    end(true);
                    break;
            }
        }
        end(false);
        return path;
    }

    private void add(double px, double py) {
        if(n > 0 && Math.abs(x[n - 1] - px) < 0.001 && Math.abs(y[n - 1] - py) < 0.001) return;
        if(n == x.length) {
            double[] a = new double[2 * n], b = new double[2 * n];
            System.arraycopy(x, 0, a, 0, n);
            System.arraycopy(y, 0, b, 0, n);
            x = a;
            y = b;
        }
        x[n] = px;
        y[n++] = py;
    }

    private void end(boolean closed) {
        int count = n;
        n = 0;
        if(count == 0) return;
        if(closed && count > 1 && Math.abs(x[count - 1] - x[0]) < 0.001 && Math.abs(y[count - 1] - y[0]) < 0.001) count--;
        if(closed && count < 3 && count > 1 && dash == null) closed = false;
        if(dash == null || count < 2) line(x, y, count, closed);
        else dashes(count, closed);
    }

    private void dashes(int count, boolean closed) {
        double sum = 0;
        for(int i = 0; i < dash.length; i++) sum += dash[i];
        int k = 0;
        boolean on = true;
        double rest = phase % (sum * 2);
        while(rest >= dash[k]) {
            rest -= dash[k];
            k = (k + 1) % dash.length;
            on = !on;
        }
        rest = dash[k] - rest;
        double[] px = new double[count + 2], py = new double[count + 2];
        int p = 0;
        if(on) {
            px[0] = x[0];
            py[0] = y[0];
            p = 1;
        }
        for(int i = 1; i < count + (closed ? 1 : 0); i++) {
            int to = i % count;
            double ax = x[i - 1], ay = y[i - 1], dx = x[to] - ax, dy = y[to] - ay, length = Math.sqrt(dx * dx + dy * dy), at = 0;
            while(length - at > rest) {
                at += rest;
                px[p] = ax + dx * at / length;
                py[p] = ay + dy * at / length;
                if(on) {
                    line(px, py, p + 1, false);
                    p = 0;
                }
                else p = 1;
                on = !on;
                k = (k + 1) % dash.length;
                rest = dash[k];
            }
            rest -= length - at;
            if(on) {
                px[p] = x[to];
                py[p++] = y[to];
            }
        }
        if(on && p > 1) line(px, py, p, false);
    }

    private void line(double[] x, double[] y, int n, boolean closed) {
        if(n == 1) {
            if(cap == BasicStroke.CAP_ROUND) dot(x[0], y[0]);
            else if(cap == BasicStroke.CAP_SQUARE) piece(x[0] - h, y[0], x[0] + h, y[0], 0, h);
            return;
        }
        int count = closed ? n : n - 1;
        double[] dx = new double[count], dy = new double[count];
        for(int i = 0; i < count; i++) {
            int k = (i + 1) % n;
            double a = x[k] - x[i], b = y[k] - y[i], length = Math.sqrt(a * a + b * b);
            if(length < 1e-6) {
                dx[i] = i > 0 ? dx[i - 1] : 1;
                dy[i] = i > 0 ? dy[i - 1] : 0;
                continue;
            }
            dx[i] = a / length;
            dy[i] = b / length;
        }
        for(int i = 0; i < count; i++) {
            int k = (i + 1) % n;
            double ax = x[i], ay = y[i], bx = x[k], by = y[k];
            if(cap == BasicStroke.CAP_SQUARE && !closed) {
                if(i == 0) {
                    ax -= dx[i] * h;
                    ay -= dy[i] * h;
                }
                if(i == count - 1) {
                    bx += dx[i] * h;
                    by += dy[i] * h;
                }
            }
            piece(ax, ay, bx, by, -dy[i] * h, dx[i] * h);
            if(closed || i < count - 1) {
                int j = (i + 1) % count;
                corner(x[k], y[k], dx[i], dy[i], dx[j], dy[j]);
            }
        }
        if(cap == BasicStroke.CAP_ROUND && !closed) {
            dot(x[0], y[0]);
            dot(x[n - 1], y[n - 1]);
        }
    }

    /** From one point to the other; nx, ny leads to the edge */
    private void piece(double x1, double y1, double x2, double y2, double nx, double ny) {
        polygon(new double[] { x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny }, 4);
    }

    private void dot(double px, double py) {
        int n = Math.max(6, Math.min(48, (int)(5 * Math.sqrt(h)) + 4));
        double[] p = new double[2 * n];
        for(int i = 0; i < n; i++) {
            double a = 2 * Math.PI * i / n;
            p[2 * i] = px + h * Math.cos(a);
            p[2 * i + 1] = py + h * Math.sin(a);
        }
        polygon(p, n);
    }

    /** The outer side of a corner */
    private void corner(double px, double py, double ax, double ay, double bx, double by) {
        double cross = ax * by - ay * bx, dot = ax * bx + ay * by;
        if(Math.abs(cross) < 0.001 && dot > 0) return;
        if(join == BasicStroke.JOIN_ROUND) {
            // Many short lines of a curve: the gap is too small to be seen
            if(Math.abs(cross) * h > 0.3 || dot < 0) dot(px, py);
            else wedge(px, py, ax, ay, bx, by, cross, dot, false);
            return;
        }
        // The length of the tip in line widths is 1 / sin(angle / 2)
        wedge(px, py, ax, ay, bx, by, cross, dot, join == BasicStroke.JOIN_MITER && 2 <= limit * limit * (1 + dot) && dot > -0.9999);
    }

    private void wedge(double px, double py, double ax, double ay, double bx, double by, double cross, double dot, boolean tip) {
        double s = cross > 0 ? h : -h;
        double x1 = px + ay * s, y1 = py - ax * s, x2 = px + by * s, y2 = py - bx * s;
        if(tip) {
            double f = s / (1 + dot);
            polygon(new double[] { px, py, x1, y1, px + (ay + by) * f, py - (ax + bx) * f, x2, y2 }, 4);
        }
        else polygon(new double[] { px, py, x1, y1, x2, y2 }, 3);
    }

    private void polygon(double[] p, int n) {
        double area = 0;
        for(int i = 0; i < n; i++) {
            int k = (i + 1) % n;
            area += p[2 * i] * p[2 * k + 1] - p[2 * k] * p[2 * i + 1];
        }
        for(int i = 0; i < n; i++) {
            int k = area >= 0 ? i : n - 1 - i;
            if(i == 0) path.moveTo((float)p[2 * k], (float)p[2 * k + 1]);
            else path.lineTo((float)p[2 * k], (float)p[2 * k + 1]);
        }
        path.closePath();
    }
}

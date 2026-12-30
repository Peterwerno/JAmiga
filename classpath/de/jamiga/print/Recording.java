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
import java.awt.geom.AffineTransform;
import java.awt.geom.Rectangle2D;
import java.util.Vector;

/** Keeps what was drawn, to draw it several times: once for each band of a page */
final class Recording extends Output {
    private static final class Entry {
        Shape shape;
        Picture picture;
        String text;
        AffineTransform t;
        float[] x;
        int number, argb;
        Shape[] clip;
    }

    private final Vector entries = new Vector();
    private int room;
    private boolean full;

    /** @param room how many pixels of pictures it may keep */
    Recording(int room) {
        this.room = room;
    }

    /** There was too much: only the program can draw the page again */
    boolean isFull() {
        return full;
    }

    private Entry add(int argb, Shape[] clip) {
        Entry e = new Entry();
        e.argb = argb;
        e.clip = clip;
        entries.addElement(e);
        return e;
    }

    void fill(Shape s, int argb, Shape[] clip) {
        if(!full) add(argb, clip).shape = s;
    }

    void text(int font, String s, AffineTransform t, float[] x, int argb, Shape[] clip) {
        if(full) return;
        Entry e = add(argb, clip);
        e.number = font;
        e.text = s;
        e.t = t;
        e.x = x;
    }

    void image(Picture p, AffineTransform t, Shape[] clip) {
        if(full) return;
        room -= p.width * p.height;
        if(room < 0) {
            full = true;
            entries.removeAllElements();
            return;
        }
        Entry e = add(0, clip);
        e.picture = p;
        e.t = t;
    }

    void play(Output out) {
        for(int i = 0, n = entries.size(); i < n; i++) {
            Entry e = (Entry)entries.elementAt(i);
            if(e.shape != null) out.fill(e.shape, e.argb, e.clip);
            else if(e.text != null) out.text(e.number, e.text, e.t, e.x, e.argb, e.clip);
            else out.image(e.picture, e.t, e.clip);
        }
    }

    private static Shape transform(Shape s, AffineTransform t) {
        if(s instanceof Rectangle2D && t.getShearX() == 0 && t.getShearY() == 0) {
            Rectangle2D r = (Rectangle2D)s;
            double[] p = { r.getX(), r.getY(), r.getMaxX(), r.getMaxY() };
            t.transform(p, 0, p, 0, 2);
            return new Rectangle2D.Double(p[0], p[1], p[2] - p[0], p[3] - p[1]);
        }
        return t.createTransformedShape(s);
    }

    /** The same on another paper; t does not mirror */
    void play(Output out, AffineTransform t) {
        Shape[] last = Output.NONE, clip = Output.NONE;
        for(int i = 0, n = entries.size(); i < n; i++) {
            Entry e = (Entry)entries.elementAt(i);
            if(e.clip != last) {
                last = e.clip;
                clip = new Shape[last.length];
                for(int k = 0; k < clip.length; k++) clip[k] = transform(last[k], t);
            }
            if(e.shape != null) {
                out.fill(transform(e.shape, t), e.argb, clip);
                continue;
            }
            AffineTransform all = new AffineTransform(t);
            all.concatenate(e.t);
            if(e.text != null) out.text(e.number, e.text, all, e.x, e.argb, clip);
            else out.image(e.picture, all, clip);
        }
    }
}

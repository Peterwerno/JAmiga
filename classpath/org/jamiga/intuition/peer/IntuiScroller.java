/*
 * IntuiScroller.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;


/**
 * A scroll bar with two arrows at its end, as on the Workbench. Used by
 * Scrollbar, List and TextArea; the owner passes on the mouse events.
 */
class IntuiScroller {
    /** Upright pixels are twice as high as wide, so are the arrows */
    static final int THICK_V = 18, THICK_H = 10, ARROW_V = 10, ARROW_H = 18;
    /** Parts of the scroll bar */
    static final int NONE = 0, LESS = 1, MORE = 2, PAGE_LESS = 3, PAGE_MORE = 4, KNOB = 5;

    final boolean vertical;
    int x, y, w, h;
    int value, visible = 1, min, max = 1, unit = 1, block = 10;
    /** The part the mouse button went down on */
    int part = NONE;
    /** Distance from the knob's start to the pointer while dragging */
    private int grab;

    IntuiScroller(boolean vertical) {
        this.vertical = vertical;
    }

    void setBounds(int x, int y, int w, int h) {
        this.x = x; this.y = y; this.w = w; this.h = h;
    }

    void setValues(int value, int visible, int min, int max) {
        this.visible = visible; this.min = min; this.max = max;
        this.value = limit(value);
    }

    int limit(int v) {
        if(v > max - visible) v = max - visible;
        return v < min ? min : v;
    }

    boolean contains(int px, int py) {
        return px >= x && py >= y && px < x + w && py < y + h;
    }

    /** Length of the way the knob moves on, without the frame */
    private int track() {
        return Math.max(1, vertical ? h - 2 * ARROW_V - 4 : w - 2 * ARROW_H - 8);
    }

    private int knobLength() {
        int t = track(), range = max - min;
        if(range <= 0 || visible >= range) return t;
        return Math.min(t, Math.max(vertical ? 5 : 10, (int)((long)t * visible / range)));
    }

    private int knobStart() {
        int range = max - min - visible;
        return range <= 0 ? 0 : (int)((long)(track() - knobLength()) * (value - min) / range);
    }

    void draw(IntuiWindowGfx g) {
        shownPart = part;
        if(vertical) {
            int th = h - 2 * ARROW_V;
            IntuiControlPeer.bevel(g, x, y, w, th, true);
            arrow(g, x, y + th, w, ARROW_V, part == LESS, 0);
            arrow(g, x, y + th + ARROW_V, w, ARROW_V, part == MORE, 1);
        }
        else {
            int tw = w - 2 * ARROW_H;
            IntuiControlPeer.bevel(g, x, y, tw, h, true);
            arrow(g, x + tw, y, ARROW_H, h, part == LESS, 2);
            arrow(g, x + tw + ARROW_H, y, ARROW_H, h, part == MORE, 3);
        }
        knob(g);
    }

    /** The place of the knob and the pressed arrow as last drawn */
    private int shownStart, shownLength, shownPart = NONE;

    private void knob(IntuiWindowGfx g) {
        int s = shownStart = knobStart(), l = shownLength = knobLength();
        if(vertical) IntuiControlPeer.fill(g, IntuiControlPeer.FILL, x + 4, y + 2 + s, w - 8, l);
        else IntuiControlPeer.fill(g, IntuiControlPeer.FILL, x + 4 + s, y + 2, l, h - 4);
    }

    /**
     * Draws what is not on the screen yet after new values or a press.
     * (Not inside of begin() and end().)
     */
    void redraw(IntuiWindowGfx g) {
        boolean less = part == LESS, more = part == MORE;
        if(less != (shownPart == LESS) || more != (shownPart == MORE)) {
            // both arrows
            if(vertical) {
                int ay = y + h - 2 * ARROW_V;
                g.begin(x, ay, w, 2 * ARROW_V);
                arrow(g, x, ay, w, ARROW_V, less, 0);
                arrow(g, x, ay + ARROW_V, w, ARROW_V, more, 1);
            }
            else {
                int ax = x + w - 2 * ARROW_H;
                g.begin(ax, y, 2 * ARROW_H, h);
                arrow(g, ax, y, ARROW_H, h, less, 2);
                arrow(g, ax + ARROW_H, y, ARROW_H, h, more, 3);
            }
            g.end();
        }
        shownPart = part;
        if(knobStart() != shownStart || knobLength() != shownLength) {
            if(vertical) g.begin(x + 2, y + 1, w - 4, h - 2 * ARROW_V - 2);
            else g.begin(x + 2, y + 1, w - 2 * ARROW_H - 4, h - 2);
            knob(g);
            g.end();
        }
    }

    /** An arrow gadget, dir: 0 up, 1 down, 2 left, 3 right */
    private static void arrow(IntuiWindowGfx g, int x, int y, int w, int h, boolean down, int dir) {
        if(down) IntuiControlPeer.fill(g, IntuiControlPeer.FILL, x + 2, y + 1, w - 4, h - 2);
        IntuiControlPeer.bevel(g, x, y, w, h, !down);
        int cx = x + w / 2, cy = y + h / 2;
        int pen = down ? IntuiControlPeer.FILLTEXT : IntuiControlPeer.TEXT;
        for(int i = 0; i < 2; i++) {
            if(dir < 2) {
                int a = dir == 0 ? cy + 1 : cy - 2, b = dir == 0 ? cy - 2 : cy + 1;
                g.line(pen, cx - 5 + i, a, cx - 1 + i, b);
                g.line(pen, cx - 1 + i, b, cx + 3 + i, a);
            }
            else {
                int a = dir == 2 ? cx + 2 : cx - 4, b = dir == 2 ? cx - 4 : cx + 2;
                g.line(pen, a + i, cy - 3, b + i, cy);
                g.line(pen, b + i, cy, a + i, cy + 3);
            }
        }
    }

    /**
     * The mouse button went down
     *
     * @return the new value
     */
    int press(int px, int py) {
        int p = vertical ? py - y - 2 : px - x - 4;
        int end = vertical ? h - 2 * ARROW_V - 2 : w - 2 * ARROW_H - 4;
        int s = knobStart();
        if(p >= end + (vertical ? ARROW_V : ARROW_H)) part = MORE;
        else if(p >= end) part = LESS;
        else if(p < s) part = PAGE_LESS;
        else if(p >= s + knobLength()) part = PAGE_MORE;
        else {
            part = KNOB;
            grab = p - s;
        }
        switch(part) {
            case LESS: return limit(value - unit);
            case MORE: return limit(value + unit);
            case PAGE_LESS: return limit(value - block);
            case PAGE_MORE: return limit(value + block);
        }
        return value;
    }

    /**
     * The mouse moved with the button held down
     *
     * @return the new value
     */
    int drag(int px, int py) {
        int way = track() - knobLength();
        if(part != KNOB || way <= 0) return value;
        int s = (vertical ? py - y - 2 : px - x - 4) - grab;
        if(s < 0) s = 0;
        if(s > way) s = way;
        return limit(min + (int)(((long)s * (max - min - visible) + way / 2) / way));
    }
}

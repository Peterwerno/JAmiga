/*
 * Recorder.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import de.jamiga.intuition.*;

/**
 * Collects what paint() draws, so that all of it gets into the window at
 * once: faster than many small calls, and nothing flickers. Swing paints its
 * components this way (see JComponent.paint()). A Graphics and the ones that
 * create() makes of it share a recorder.
 */
final class Recorder {
    private final RastPort rastPort;
    /** The part of the window that is painted, corners included */
    private final int x1, y1, x2, y2;
    /** The clip rectangle of the last command */
    private int cx1, cy1, cx2, cy2;
    private DrawList list;
    private boolean empty;

    Recorder(RastPort rastPort, int x1, int y1, int x2, int y2) {
        this.rastPort = rastPort;
        this.x1 = x1;
        this.y1 = y1;
        this.x2 = x2;
        this.y2 = y2;
        list = IntuiWindowGfx.takeList();
        start();
    }

    private void start() {
        list.start(0, 0, x1, y1, x2, y2);
        // without a background: what the window shows stays below
        list.region(-1, x1, y1, x2 - x1 + 1, y2 - y1 + 1);
        cx1 = x1;
        cy1 = y1;
        cx2 = x2;
        cy2 = y2;
        empty = true;
    }

    /** Draws what was collected; for what a list cannot do */
    void flush() {
        if(empty) return;
        rastPort.paint(list);
        start();
    }

    void end() {
        flush();
        drop();
    }

    /** The end, without drawing */
    void drop() {
        list.release();
        IntuiWindowGfx.giveList(list);
        list = null;
    }

    /** Sets the clip rectangle for the next command; false: nothing is in sight */
    private boolean clip(IntuiWindowGfx g, int left, int top, int right, int bottom) {
        int a = x1, b = y1, c = x2, d = y2;
        if(g.clipped) {
            if(g.clipX1 > a) a = g.clipX1;
            if(g.clipY1 > b) b = g.clipY1;
            if(g.clipX2 < c) c = g.clipX2;
            if(g.clipY2 < d) d = g.clipY2;
        }
        if(left > c || right < a || top > d || bottom < b || a > c || b > d) return false;
        // Not needed for what lies inside, if the last clip shows it too
        if(left >= a && right <= c && top >= b && bottom <= d &&
           left >= cx1 && right <= cx2 && top >= cy1 && bottom <= cy2) return true;
        if(a != cx1 || b != cy1 || c != cx2 || d != cy2) {
            list.clip(a, b, c - a + 1, d - b + 1);
            cx1 = a;
            cy1 = b;
            cx2 = c;
            cy2 = d;
        }
        return true;
    }

    /** A rectangle in RastPort coordinates, corners included and clipped */
    void fill(int pen, int left, int top, int right, int bottom) {
        if(left < x1) left = x1;
        if(top < y1) top = y1;
        if(right > x2) right = x2;
        if(bottom > y2) bottom = y2;
        if(left > right || top > bottom) return;
        if(left == x1 && top == y1 && right == x2 && bottom == y2) {
            // Hides everything before it
            start();
            list.region(pen, x1, y1, x2 - x1 + 1, y2 - y1 + 1);
            empty = false;
            return;
        }
        if(left < cx1 || right > cx2 || top < cy1 || bottom > cy2) {
            list.clip(x1, y1, x2 - x1 + 1, y2 - y1 + 1);
            cx1 = x1;
            cy1 = y1;
            cx2 = x2;
            cy2 = y2;
        }
        list.fill(pen, left, top, right - left + 1, bottom - top + 1);
        empty = false;
    }

    void line(IntuiWindowGfx g, int pen, int ax, int ay, int bx, int by) {
        if(!clip(g, Math.min(ax, bx), Math.min(ay, by), Math.max(ax, bx), Math.max(ay, by))) return;
        list.line(pen, ax, ay, bx, by);
        empty = false;
    }

    /** A part of a picture, see DrawList.picture() */
    boolean picture(IntuiWindowGfx g, BitMap b, int sx1, int sy1, int sx2, int sy2, int x, int y, int width, int height) {
        if(!clip(g, x, y, x + width - 1, y + height - 1)) return true;
        if(!list.picture(b, sx1, sy1, sx2, sy2, x, y, width, height)) return false;
        empty = false;
        return true;
    }

    /** A text with its upper left corner at x, y; its letters are between left and right */
    void text(IntuiWindowGfx g, java.awt.Font font, int pen, String s, int x, int y, int left, int right, int height) {
        if(!clip(g, left, y, right, y + height - 1)) return;
        IntuiWindowGfx.listFont(list, font);
        list.text(pen, s, 0, 0, x, y, right - x + 1, height);
        empty = false;
    }
}

/*
 * IntuiCursor.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.image.PixelGrabber;

/**
 * Pictures for the mouse pointer: those that Java knows by number, and the
 * ones that programs make. The hardware shows 16 pixels per row in the
 * colours 17 - 19 of the screen, twice as wide as those of a hires screen.
 */
final class IntuiCursor extends Cursor {
    static final int SIZE = 16;

    /** The two bitplanes of each row, the first one in the upper half */
    private final int[] rows;
    private final int x, y;
    /** Made by Window.createPointer() when it is needed */
    private int pointer;

    private IntuiCursor(String name, int[] rows, int x, int y) {
        super(name);
        this.rows = rows;
        this.x = x;
        this.y = y;
    }

    // # is colour 17, o is 18 and . is 19
    private static final String[] TEXT = {
        "##.##", ".#.#.", "..#..", " .#.", " .#.", " .#.", " .#.", " .#.", "..#..", ".#.#.", "##.##" };
    private static final String[] CROSS = {
        "     .#.", "     .#.", "     .#.", "     .#.", "     .#.", "......#......", "######.######", "......#......",
        "     .#.", "     .#.", "     .#.", "     .#.", "     .#." };
    private static final String[] HAND = {
        "    oo", "   o##o", "   o##o", "   o##o", "   o##ooo", "   o##o##ooo", " ooo##o##o##o", "o##o########o",
        "o###########o", " o##########o", "  o########o", "   o#######o", "   o#######o", "   ooooooooo" };
    private static final String[] MOVE = {
        "      #", "     ###", "    #####", "     .#.", "  #  .#.  #", " ##...#...##", "#############", " ##...#...##",
        "  #  .#.  #", "     .#.", "    #####", "     ###", "      #" };
    private static final String[] VERTICAL = {
        "   #", "  ###", " #####", "#######", "  .#.", "  .#.", "  .#.", "  .#.", "#######", " #####", "  ###", "   #" };
    private static final String[] HORIZONTAL = {
        "   #      #", "  ##      ##", " ###......###", "##############", " ###......###", "  ##      ##", "   #      #" };
    private static final String[] FALLING = {
        "#####", "####.", "###.", "##.#.", "#. .#.", "    .#. .#", "     .#.##", "      .###", "     .####", "     #####" };

    private static final IntuiCursor[] known = new IntuiCursor[MOVE_CURSOR + 1];

    /** The picture for a cursor; null: the normal pointer, or the busy one */
    static synchronized IntuiCursor of(Cursor c) {
        if(c instanceof IntuiCursor) return (IntuiCursor)c;
        int type = c.getType();
        if(type <= DEFAULT_CURSOR || type == WAIT_CURSOR || type >= known.length) return null;
        IntuiCursor i = known[type];
        if(i == null) {
            String[] art;
            boolean mirror = false;
            switch(type) {
                case TEXT_CURSOR: art = TEXT; break;
                case CROSSHAIR_CURSOR: art = CROSS; break;
                case HAND_CURSOR: art = HAND; break;
                case MOVE_CURSOR: art = MOVE; break;
                case N_RESIZE_CURSOR: case S_RESIZE_CURSOR: art = VERTICAL; break;
                case W_RESIZE_CURSOR: case E_RESIZE_CURSOR: art = HORIZONTAL; break;
                case SW_RESIZE_CURSOR: case NE_RESIZE_CURSOR: mirror = true;
                default: art = FALLING;
            }
            int[] rows = new int[art.length];
            int width = 0;
            for(int y = 0; y < art.length; y++) width = Math.max(width, art[y].length());
            for(int y = 0; y < art.length; y++)
                for(int x = 0; x < art[y].length(); x++)
                    rows[y] |= bits(mirror ? width - 1 - x : x, " #o.".indexOf(art[y].charAt(x)));
            // The finger points with its tip, the others with their middle
            i = known[type] = type == HAND_CURSOR ? new IntuiCursor("", rows, 4, 0) : new IntuiCursor("", rows, width / 2, art.length / 2);
        }
        return i;
    }

    /** A picture with a sign at a place in it (null: none) */
    static IntuiCursor draw(String name, String[] art, String[] sign, int sx, int sy) {
        int[] rows = new int[sign == null ? art.length : Math.max(art.length, sy + sign.length)];
        draw(rows, art, 0, 0);
        if(sign != null) draw(rows, sign, sx, sy);
        return new IntuiCursor(name, rows, 0, 0);
    }

    private static void draw(int[] rows, String[] art, int dx, int dy) {
        for(int y = 0; y < art.length; y++)
            for(int x = 0; x < art[y].length(); x++) {
                int c = " #o.".indexOf(art[y].charAt(x));
                if(c > 0) rows[y + dy] = rows[y + dy] & ~bits(x + dx, 3) | bits(x + dx, c);
            }
    }

    private static int bits(int x, int colour) {
        return ((colour & 1) << 16 | colour >> 1) << 15 - x;
    }

    /** A cursor from a picture; what is too large is left out */
    static Cursor create(Image image, Point hot, String name) {
        PixelGrabber g = new PixelGrabber(image, 0, 0, -1, -1, true);
        try {
            g.grabPixels();
        }
        catch(InterruptedException e) {}
        int w = g.getWidth(), h = g.getHeight();
        int[] rows = new int[Math.max(1, Math.min(SIZE, h))];
        if(w > 0 && h > 0 && g.getPixels() instanceof int[]) {
            int[] p = (int[])g.getPixels();
            for(int y = 0; y < rows.length; y++)
                for(int x = 0; x < Math.min(SIZE, w); x++) {
                    int c = p[y * w + x];
                    if(c >= 0) continue;        // transparent
                    int light = ((c >> 16 & 255) * 3 + (c >> 8 & 255) * 6 + (c & 255)) / 10;
                    rows[y] |= bits(x, light < 85 ? 2 : light < 170 ? 1 : 3);
                }
        }
        return new IntuiCursor(name, rows, hot.x, hot.y);
    }

    synchronized void set(de.jamiga.intuition.Window win) {
        if(pointer == 0) pointer = de.jamiga.intuition.Window.createPointer(rows);
        if(pointer != 0) win.setPointer(pointer, rows.length, x, y);
    }
}

/*
 * DrawList.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition;

/**
 * A list of drawing commands for a rectangular part of a window.
 * RastPort.paint() carries them out in one native call: it draws them into
 * memory and copies the result to the window with one blit, which is much
 * faster than a call of graphics.library for each of them and does not
 * flicker. The commands use coordinates relative to an origin.
 */
public final class DrawList {
    // The layout of the list, the same as in jamiga/jamint/drawlist.c
    private static final int HEAD = 11, COMMAND = 5;
    private static final int FILL = 1, BEVEL = 2, TEXT = 3, LINE = 4, GHOST = 5, CLIP = 6, ORIGIN = 7, FONT = 8, PICTURE = 9;

    /** Flags for text(): where it goes in its box, a line below it, and
     *  whether characters that do not fit are left out */
    public static final int CENTER = 1, RIGHT = 2, MIDDLE = 4, UNDERLINE = 8, FIT = 16;

    int[] list = new int[HEAD + 24 * COMMAND];
    int commands;
    String[] texts = new String[16];
    private int size, strings;
    /** Those that the commands draw; they are not freed until release() */
    private BitMap[] pictures = new BitMap[4];
    private int nPictures;
    /** What font() has set */
    private Font font;
    private int style;

    /**
     * Starts a new list
     *
     * @param originX (int) the origin of the commands in the RastPort
     * @param originY (int)
     * @param x1 (int) nothing is drawn outside of these corners (RastPort)
     * @param y1 (int)
     * @param x2 (int)
     * @param y2 (int)
     */
    public void start(int originX, int originY, int x1, int y1, int x2, int y2) {
        release();
        int[] l = list;
        l[0] = originX;
        l[1] = originY;
        l[2] = x1;
        l[3] = y1;
        l[4] = x2;
        l[5] = y2;
        size = HEAD;
        commands = strings = 0;
        font = null;
        style = 0;
    }

    /**
     * Sets the part to draw; all of it is first filled with the pen
     */
    public void region(int pen, int x, int y, int width, int height) {
        int[] l = list;
        l[6] = x;
        l[7] = y;
        l[8] = width;
        l[9] = height;
        l[10] = pen;
    }

    private void add(int command, int x, int y, int width, int height) {
        int[] l = list;
        int n = size;
        if(n + COMMAND > l.length) {
            int[] longer = new int[2 * n];
            System.arraycopy(l, 0, longer, 0, n);
            list = l = longer;
        }
        l[n] = command;
        l[n + 1] = x;
        l[n + 2] = y;
        l[n + 3] = width;
        l[n + 4] = height;
        size = n + COMMAND;
        commands++;
    }

    public void fill(int pen, int x, int y, int width, int height) {
        add(FILL | pen << 8, x, y, width, height);
    }

    /** The frame of a gadget: one pen for left and top, one for the rest */
    public void bevel(int leftTop, int rightBottom, int x, int y, int width, int height) {
        add(BEVEL | leftTop << 8 | rightBottom << 16, x, y, width, height);
    }

    /**
     * A text in a box
     *
     * @param pen (int) the pen
     * @param s (String) the text
     * @param flags (int) CENTER and the others
     * @param underline (int) the line of UNDERLINE is at least this far
     *                  above the end of the box
     */
    public void text(int pen, String s, int flags, int underline, int x, int y, int width, int height) {
        if(strings == texts.length) {
            String[] longer = new String[2 * strings];
            System.arraycopy(texts, 0, longer, 0, strings);
            texts = longer;
        }
        texts[strings++] = s;
        add(TEXT | pen << 8 | flags << 16 | underline << 24, x, y, width, height);
    }

    public void line(int pen, int x1, int y1, int x2, int y2) {
        add(LINE | pen << 8, x1, y1, x2, y2);
    }

    /** The dots over a disabled gadget */
    public void ghost(int pen, int x, int y, int width, int height) {
        add(GHOST | pen << 8, x, y, width, height);
    }

    /** Limits the commands that follow to a rectangle */
    public void clip(int x, int y, int width, int height) {
        add(CLIP, x, y, width, height);
    }

    /**
     * The font for the texts that follow
     *
     * @param font (Font) an open font, null: the font of the window
     * @param style (int) Font.FONT_STYLE_BOLD and FONT_STYLE_ITALIC, if the
     *              letters are to be changed that way
     */
    public void font(Font font, int style) {
        if(font == this.font && style == this.style) return;
        this.font = font;
        this.style = style;
        add(FONT, font == null ? 0 : font.textFontPtr, style, 0, 0);
    }

    /**
     * A part of a picture, in this size or another one
     *
     * @param x1 (int) the corners in the picture; the second one is the
     *                 first pixel after it (x2 < x1: mirrored)
     * @return false when it cannot be drawn by a list
     */
    public boolean picture(BitMap b, int x1, int y1, int x2, int y2, int x, int y, int width, int height) {
        // A program could change one to draw into until the list is drawn
        if(b.getRastPort() != null) return false;
        int ptr = b.use();
        if(ptr == 0) return false;
        if(nPictures == pictures.length) {
            BitMap[] longer = new BitMap[2 * nPictures];
            System.arraycopy(pictures, 0, longer, 0, nPictures);
            pictures = longer;
        }
        pictures[nPictures++] = b;
        add(PICTURE, ptr, x1, y1, x2);
        add(y2, x, y, width, height);
        return true;
    }

    /** The list was drawn, or never will be */
    public void release() {
        while(nPictures > 0) {
            pictures[--nPictures].unuse();
            pictures[nPictures] = null;
        }
    }

    /** The commands that follow are relative to this place in the RastPort */
    public void origin(int x, int y) {
        add(ORIGIN, x, y, 0, 0);
    }
}

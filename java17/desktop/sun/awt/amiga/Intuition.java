/*
 * File:    java17/desktop/sun/awt/amiga/Intuition.java
 * Project: JAmiga
 *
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
 *
 */

package sun.awt.amiga;

import sun.java2d.SurfaceData;

/**
 * Windows of Intuition (java17/window.c). A window is known by its address.
 * All of them send their messages to one port, which the thread of the toolkit
 * reads with next(). What Java draws goes into memory; that thread copies what
 * has changed to the window.
 */
public final class Intuition {
    private Intuition() {
    }

    /** Events: the kind, the window, then values. */
    static final int NOTHING = 0;
    /** The user wants to close it. */
    static final int CLOSE = 1;
    /** x, y, width, height. */
    static final int SHAPE = 2;
    static final int ACTIVE = 3;
    /** The window that gets the keys now, or 0. */
    static final int INACTIVE = 4;
    /** Number of the button, 1 down or 0 up, x, y, qualifier; the place is that in the window. */
    static final int BUTTON = 5;
    /** x, y, qualifier. */
    static final int MOVE = 6;
    /** Raw code, 1 down or 0 up, character or -1, the same without shift and others, qualifier. */
    static final int KEY = 7;
    /** x, y, steps down, qualifier. */
    static final int WHEEL = 8;
    static final int ICONIFY = 9;
    static final int RESTORE = 10;
    /** Number of the item (its place in setMenus()). */
    static final int MENU = 11;
    /** Icons of the Workbench were dropped on it: x, y; icons() has their files. */
    static final int ICONS = 12;

    /** How a window looks. */
    static final int TITLED = 1, RESIZABLE = 2, ACTIVATE = 4, ON_TOP = 8;

    private static int[] screen;

    /** Is there a screen for windows? */
    public static synchronized boolean available() {
        return screen()[0] > 0;
    }

    /** Width, height, bits of a pixel, height of the title bar, milliseconds of a double click. */
    public static synchronized int[] screen() {
        if (screen == null) {
            int[] values = new int[5];
            screenInfo(values);
            screen = values;
        }
        return screen;
    }

    private static native void screenInfo(int[] values);

    /** Left, top, right and bottom border of a window that is not open yet. */
    static native void borders(int look, int[] borders);

    static native long open(byte[] title, int x, int y, int width, int height, int look);

    static native void close(long window);

    /** From now on events of the window can be handled. */
    static native void ready(long window);

    static native void setTitle(long window, byte[] title);

    static native void setShape(long window, int x, int y, int width, int height);

    static native void setLimits(long window, int minWidth, int minHeight, int maxWidth, int maxHeight);

    static native void toFront(long window);

    static native void toBack(long window);

    static native void activate(long window);

    /** The window of this program that is in front at a place of the screen, or 0. */
    static native long at(int x, int y);

    /**
     * The menus of a window: for each line its text, its kind (0 menu, 1
     * item, 2 item of a submenu), the character of its shortcut or 0, and 1:
     * off, 2: with a check mark, 4: checked. A text null is a line.
     */
    static native void setMenus(long window, byte[][] texts, int[] values);

    /** Does the window get the right button, or is it for its menus? setMenus() sets it, too. */
    static native void rightButton(long window, boolean ours);

    /** Pictures of the pointer: numbers of java.awt.Cursor. */
    static native void setPointer(long window, int type);

    /** A pointer of the program: its pixels, or null for none. */
    static native void setPicture(long window, int[] argb, int width, int height, int hotX, int hotY);

    /** Makes a pointer with 16 pixels and three colours; a row has the first bitplane in its upper half. 0: no memory. */
    static native int sprite(int[] rows);

    static native void setSprite(long window, int sprite, int height);

    /** Can icons of the Workbench be dropped on the window? */
    static native void takeIcons(long window, boolean takes);

    /** The files of the last ICONS, null for an icon without one. */
    static native byte[][] icons();

    /** The window shows this from now on (or nothing). */
    static native void show(long window, SurfaceData data);

    /** Somebody is about to draw there without the native loops. */
    static native void touch(SurfaceData data, int x, int y, int width, int height);

    /** Copies what has changed now. */
    static native void flush();

    /** x and y of the mouse on the screen. */
    static native void mouse(int[] place);

    /** Waits for an event. */
    static native void next(int[] event);

    /** The first call of the thread that calls next(), and the last one. */
    static native void begin();

    static native void end();

    /** Ends the waiting of next() with NOTHING. */
    static native void wake();

    static native void beep();

    /** A file requester. Returns path and name, or null. */
    static native byte[] requestFile(long window, byte[] title, byte[] drawer, byte[] file, boolean saves);

    /** The text in the clipboard, or null. */
    static native byte[] clipText();

    static native void setClipText(byte[] text);

    /** Counts the changes of the clipboard by any program. */
    static native int clipNumber();

    /** For java.awt.Robot: like the mouse and the keyboard. */
    static native void moveMouse(int x, int y);

    static native void press(int code, boolean down, boolean button);

    static native void readScreen(int x, int y, int width, int height, int[] argb);
}

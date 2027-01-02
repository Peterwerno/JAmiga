/*
 * File:    java17/desktop/sun/awt/amiga/AmigaDrop.java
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

import java.awt.Component;
import java.awt.Container;
import java.awt.dnd.DnDConstants;
import java.awt.dnd.DropTarget;
import java.io.File;
import java.nio.charset.StandardCharsets;
import sun.awt.SunToolkit;
import sun.awt.dnd.DirectDropPeer;
import sun.awt.dnd.SunDropTargetEvent;

/**
 * What is over the windows of this program and may be dropped there: that of an
 * AmigaDrag, or icons of the Workbench. It finds the component under the mouse
 * and tells its DropTarget. All of it in the dispatch thread.
 */
final class AmigaDrop extends DirectDropPeer {
    private final int actions;
    private final long[] formats;
    /** Icons: their files as text/uri-list. */
    private final byte[] files;

    /** Where the mouse is now, null: nowhere. */
    private Component over;
    private DropTarget target;
    /** The place in the component that find() returned. */
    private int hitX, hitY;
    /** The target knows that the mouse is there, but was not told "over" yet. */
    private boolean entered;
    /** What the user wants. */
    private int wanted;
    /** What would happen there. */
    private int current;
    private int done;
    private boolean success;

    AmigaDrop(int actions, long[] formats, byte[] files) {
        this.actions = actions;
        this.formats = formats;
        this.files = files;
    }

    /** The topmost component with an active DropTarget at a place on the screen. */
    private Component find(int x, int y) {
        AmigaWindow w = AmigaWindow.find(Intuition.at(x, y));
        return w == null || w.isBlocked() ? null : find(w.target(), x - w.getLocationOnScreen().x, y - w.getLocationOnScreen().y);
    }

    private Component find(Component c, int x, int y) {
        if (c instanceof Container) {
            for (Component in : ((Container) c).getComponents()) {
                int ix = x - in.getX(), iy = y - in.getY();
                if (!in.isVisible() || !in.contains(ix, iy)) continue;
                in = find(in, ix, iy);
                if (in != null) return in;
            }
        }
        DropTarget t = c.getDropTarget();
        if (t == null || !t.isActive()) return null;
        hitX = x;
        hitY = y;
        return c;
    }

    private int tell(int id, int action) {
        return tell(over, id, hitX, hitY, action, actions, formats);
    }

    /**
     * The mouse is at a place on the screen.
     *
     * @param action what the user wants
     * @return what the target takes, ACTION_NONE also if there is none
     */
    int move(int x, int y, int action) {
        Component c = find(x, y);
        if (over != null && (c != over || c.getDropTarget() != target)) leave();
        if (c == null) return current = DnDConstants.ACTION_NONE;
        wanted = action;
        if (over != null) return over();
        over = c;
        target = c.getDropTarget();
        entered = true;
        return current = tell(SunDropTargetEvent.MOUSE_ENTERED, action);
    }

    private int over() {
        entered = false;
        return current = tell(SunDropTargetEvent.MOUSE_DRAGGED, wanted);
    }

    /** The mouse is not there any more. */
    void leave() {
        if (over == null) return;
        try {
            // (when its window closes, DropTarget.removeNotify() has told it already)
            if (over.isDisplayable()) tell(SunDropTargetEvent.MOUSE_EXITED, DnDConstants.ACTION_NONE);
        } finally {
            over = null;
            target = null;
            current = DnDConstants.ACTION_NONE;
        }
    }

    /** The button was released where the mouse was last. */
    void drop() {
        // (so that a program that was slow also gets "over" before "drop")
        if (over != null && entered) over();
        if (current == DnDConstants.ACTION_NONE) {
            leave();
            return;
        }
        try {
            tell(SunDropTargetEvent.MOUSE_DROPPED, current);
        } finally {
            over = null;
            target = null;
        }
    }

    /** What the target did with it. */
    int action() {
        return done;
    }

    boolean success() {
        return success;
    }

    @Override
    protected void doDropDone(boolean success, int action, boolean isLocal) {
        this.success = success;
        done = action;
    }

    @Override
    protected Object getNativeData(long format) {
        return files;
    }

    /**
     * The user dropped icons on a window (thread of the toolkit).
     *
     * @param names their files
     * @param x     the place on the screen
     */
    static void icons(AmigaWindow w, byte[][] names, int x, int y) {
        StringBuilder list = new StringBuilder();
        for (byte[] name : names) {
            if (name != null) list.append(new File(new String(name, AmigaWindow.charset())).toURI().toASCIIString()).append("\r\n");
        }
        if (list.length() == 0) return;
        AmigaDrop d = new AmigaDrop(DnDConstants.ACTION_COPY, new long[] { AmigaClipboard.FILES }, list.toString().getBytes(StandardCharsets.UTF_8));
        // (the Workbench only tells when they are dropped)
        SunToolkit.executeOnEventHandlerThread(w.target(), () -> {
            d.move(x, y, DnDConstants.ACTION_COPY);
            d.drop();
        });
    }
}

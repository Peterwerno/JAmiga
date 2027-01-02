/*
 * File:    java17/desktop/sun/awt/amiga/AmigaDrag.java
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
import java.awt.Cursor;
import java.awt.Toolkit;
import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.awt.dnd.DnDConstants;
import java.awt.dnd.DragGestureEvent;
import java.awt.dnd.DragGestureListener;
import java.awt.dnd.DragSource;
import java.awt.dnd.DragSourceContext;
import java.awt.dnd.DragSourceDragEvent;
import java.awt.dnd.DragSourceEvent;
import java.awt.dnd.InvalidDnDOperationException;
import java.awt.dnd.MouseDragGestureRecognizer;
import java.awt.event.InputEvent;
import java.awt.event.MouseEvent;
import java.util.Map;
import sun.awt.PeerEvent;
import sun.awt.SunToolkit;
import sun.awt.dnd.SunDragSourceContextPeer;
import sun.awt.dnd.SunDropTargetContextPeer;

/**
 * One drag, from the start until something is dropped.
 *
 * Intuition has no drag and drop between windows, but it tells the active
 * window about the mouse also when that is outside of it. So while there is a
 * drag, the thread of the toolkit brings all input here and only notes where the
 * mouse is; run() then tells the DropTargets (AmigaDrop) and the DragSource, in
 * the dispatch thread. A slow program so gets fewer events, not later ones.
 */
final class AmigaDrag extends SunDragSourceContextPeer implements Runnable {
    private static final int NONE = DnDConstants.ACTION_NONE, ESCAPE = 0x45;

    /** The one that is going on. */
    private static volatile AmigaDrag now;

    AmigaDrag(DragGestureEvent e) {
        super(e);
    }

    // ---- The begin ----

    /** The window that shows the pointer. */
    private AmigaWindow owner;
    private AmigaDrop drop;
    private int sourceActions;

    @Override
    protected void startDrag(Transferable data, long[] formats, Map<Long, DataFlavor> map) {
        if (now != null) throw new InvalidDnDOperationException("Drag and drop in progress");
        owner = AmigaWindow.of(getComponent());
        if (owner == null) throw new InvalidDnDOperationException("The source has no window");
        SunDropTargetContextPeer.setCurrentJVMLocalSourceTransferable(data);
        sourceActions = getDragSourceContext().getSourceActions();
        drop = new AmigaDrop(sourceActions, formats, null);
        int[] place = new int[2];
        Intuition.mouse(place);
        x = place[0];
        y = place[1];
        show(getCursor());
        now = this;
        // On a slow Amiga the button may be up again already
        if (!AmigaWindow.isButtonDown()) AmigaWindow.releasedAt(AmigaDrag::released);
    }

    @Override
    protected void setNativeCursor(long context, Cursor c, int type) {
        show(c);
    }

    private void show(Cursor c) {
        if (owner != null && !done) owner.setDragCursor(c == null ? Cursor.getDefaultCursor() : c);
    }

    // ---- The thread of the toolkit ----

    /** The last input: place on the screen, keys and what happened. */
    private int x, y, mods = InputEvent.BUTTON1_DOWN_MASK;
    private boolean released, cancelled;
    /** run() was not called for it yet. */
    private boolean posted;

    /**
     * Gets the events of all windows.
     *
     * @return false when the window has to handle it, too
     */
    static boolean input(AmigaWindow w, int[] e) {
        AmigaDrag d = now;
        if (d == null) return false;
        switch (e[0]) {
        case Intuition.MOVE:
            d.input(w.screenX(e[2]), w.screenY(e[3]), w.modifiers(e[4]), false, false);
            return true;
        case Intuition.BUTTON:
            // Another button, or this one again after its release was lost, ends it, too
            boolean down = e[3] != 0;
            AmigaWindow.letGo(down ? 0 : e[2]);
            if (down || !AmigaWindow.isButtonDown()) d.input(w.screenX(e[4]), w.screenY(e[5]), w.modifiers(e[6]), !down, down);
            return true;
        case Intuition.KEY:
            boolean up = e[3] == 0;
            int m = w.modifiers(e[6]);
            if (!up) m |= e[2] == 0x60 || e[2] == 0x61 ? InputEvent.SHIFT_DOWN_MASK : e[2] == 0x63 ? InputEvent.CTRL_DOWN_MASK : 0;
            boolean escape = e[2] == ESCAPE && !up;
            if (escape) AmigaWindow.letGo(0);
            d.input(m, escape);
            // (a key that was down before belongs to the window)
            return !up;
        case Intuition.INACTIVE:
            // No window of this program gets the input any more
            if (e[2] == 0) cancel();
            return false;
        default:
            return false;
        }
    }

    /** The button went up before the drag was there. */
    static void released(int x, int y, int mods) {
        AmigaDrag d = now;
        if (d != null) d.input(x, y, mods, true, false);
    }

    /** The window is closed. */
    static void closed(AmigaWindow w, boolean active) {
        AmigaDrag d = now;
        if (d != null && (active || d.owner == w)) cancel();
    }

    private static void cancel() {
        AmigaDrag d = now;
        if (d == null) return;
        AmigaWindow.letGo(0);
        d.input(0, true);
    }

    private synchronized void input(int mods, boolean cancel) {
        input(x, y, mods, false, cancel);
    }

    private synchronized void input(int x, int y, int mods, boolean up, boolean cancel) {
        if (released || cancelled) return;
        this.x = x;
        this.y = y;
        this.mods = mods | InputEvent.BUTTON1_DOWN_MASK;
        released = up;
        cancelled = cancel;
        if (up || cancel) now = null;
        post();
    }

    private void post() {
        // (not as an event of the component: they are thrown away when its window closes)
        if (!posted) SunToolkit.postEvent(SunToolkit.targetToAppContext(getComponent()),
                new PeerEvent(Toolkit.getDefaultToolkit(), this, PeerEvent.PRIORITY_EVENT));
        posted = true;
    }

    // ---- The dispatch thread ----

    private boolean busy;
    private volatile boolean done;
    /** What the user wanted and the place, last time. */
    private int lastWanted, lastX, lastY;
    private boolean moved;
    /** The source knows that something can be dropped here. */
    private boolean told;

    /** Tells everybody where the mouse is now. */
    @Override
    public void run() {
        int x, y, mods;
        boolean up, cancel;
        synchronized (this) {
            posted = false;
            // (busy: a listener opened a dialog, whose events come here)
            if (done || busy) return;
            busy = true;
            x = this.x;
            y = this.y;
            mods = this.mods;
            up = released;
            cancel = cancelled;
        }
        boolean fine = false;
        try {
            if (cancel) drop.leave();
            else {
                move(x, y, mods);
                if (up) drop.drop();
            }
            fine = true;
        } finally {
            // (an error in a program must not leave the windows without input)
            if (up || cancel) end(fine, x, y);
            synchronized (this) {
                busy = false;
                if (!done && (x != this.x || y != this.y || mods != this.mods || released || cancelled)) post();
            }
        }
    }

    private void move(int x, int y, int mods) {
        int wanted = convertModifiersToDropAction(mods, sourceActions);
        boolean changed = moved && wanted != lastWanted, other = !moved || x != lastX || y != lastY;
        moved = true;
        lastWanted = wanted;
        lastX = x;
        lastY = y;
        int action = drop.move(x, y, wanted);

        DragSourceContext source = getDragSourceContext();
        if (action != NONE || !told) {
            DragSourceDragEvent e = new DragSourceDragEvent(source, wanted, action & sourceActions, mods, x, y);
            if (action != NONE) {
                if (!told) source.dragEnter(e);
                else if (changed) source.dropActionChanged(e);
                else source.dragOver(e);
            } else if (changed) source.dropActionChanged(e);
        } else source.dragExit(new DragSourceEvent(source, x, y));
        told = action != NONE;
        if (other) source.dragMouseMoved(new DragSourceDragEvent(source, wanted, action & sourceActions, mods, x, y));
    }

    private void end(boolean fine, int x, int y) {
        done = true;
        owner.setDragCursor(null);
        dragDropFinished(fine && drop.success(), fine ? drop.action() : NONE, x, y);
    }

    // ---- How it is recognized ----

    static final class Gesture extends MouseDragGestureRecognizer {
        private static final long serialVersionUID = 1L;

        Gesture(DragSource source, Component c, int actions, DragGestureListener listener) {
            super(source, c, actions, listener);
        }

        /** What the user wants to do; not with the button for the menus. */
        private int action(MouseEvent e) {
            return (e.getModifiersEx() & InputEvent.BUTTON3_DOWN_MASK) != 0 ? NONE
                    : convertModifiersToDropAction(e.getModifiersEx(), getSourceActions());
        }

        @Override
        public void mousePressed(MouseEvent e) {
            events.clear();
            if (action(e) != NONE) appendEvent(e);
        }

        @Override
        public void mouseReleased(MouseEvent e) {
            events.clear();
        }

        @Override
        public void mouseDragged(MouseEvent e) {
            if (events.isEmpty()) return;
            int action = action(e), far = DragSource.getDragThreshold();
            if (action == NONE) return;
            MouseEvent first = (MouseEvent) events.get(0);
            if (Math.abs(e.getX() - first.getX()) > far || Math.abs(e.getY() - first.getY()) > far) fireDragGestureRecognized(action, first.getPoint());
            else appendEvent(e);
        }
    }
}

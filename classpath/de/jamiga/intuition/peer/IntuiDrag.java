/*
 * IntuiDrag.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.dnd.*;
import java.awt.dnd.peer.*;
import java.awt.event.*;
import java.io.File;
import java.util.ArrayList;

/**
 * One drag, from the start until something is dropped.
 *
 * Intuition has no drag and drop between windows, but it tells the active
 * window about the mouse also when that is outside of it. So the window in
 * which the drag began (the owner) sends all its input here. Its listener only
 * notes where the mouse is; run() then tells the DropTargets and the
 * DragSource about it, in the dispatch thread. A slow program so gets fewer
 * events, not later ones.
 *
 * It is also used for icons of the Workbench: that sends one message when the
 * user has dropped them, see icons().
 *
 * The rules (which action is chosen, who is told what) are those of the JDK.
 */
final class IntuiDrag implements DragSourceContextPeer, DropTargetContextPeer, Runnable {
    private static final int NONE = DnDConstants.ACTION_NONE, COPY = DnDConstants.ACTION_COPY,
                             MOVE = DnDConstants.ACTION_MOVE, LINK = DnDConstants.ACTION_LINK;

    /** The keys for the action */
    private static final int KEYS = InputEvent.SHIFT_MASK | InputEvent.CTRL_MASK;

    final IntuiWindowPeer owner;
    /** null: icons */
    private DragSourceContext source;
    private Transferable data;
    private int sourceActions;
    private Cursor cursor;

    IntuiDrag(IntuiWindowPeer owner) {
        this.owner = owner;
    }

    /* ----- the listener process of the owner ----- */

    /** The last input: place on the screen, keys and what happened */
    private int x, y, mods;
    private boolean released, cancelled;
    /** run() was not called for it yet */
    private boolean posted;

    /**
     * Gets the input while something is dragged
     *
     * @return false when the window has to handle it, too
     */
    boolean input(int type, int code, int mouseX, int mouseY, int mods) {
        boolean cancel = false, up = false, other = false;
        if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS) != 0) {
            up = (code & 0x80) != 0;
            cancel = !up;               // another button
        }
        else if((type & de.jamiga.intuition.Window.WINDOW_EVENT_VANILLAKEY) != 0) cancel = (code & 0xFF) == 27;
        else if((type & de.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY) != 0) {
            // (the qualifier of these keys themselves)
            int key = code == 0x60 || code == 0x61 ? InputEvent.SHIFT_MASK : code == 0x63 ? InputEvent.CTRL_MASK : 0;
            mods |= key;
            cancel = code == 0x45;
        }
        else if((type & de.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW) != 0) {
            // The window gets no input any more
            cancel = other = true;
            mouseX = x - owner.win.getX();
            mouseY = y - owner.win.getY();
        }
        else if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE) == 0) return false;
        input(mouseX, mouseY, mods, up, cancel);
        return !other;
    }

    /** (place in the owner) */
    synchronized void input(int mouseX, int mouseY, int mods, boolean up, boolean cancel) {
        if(released || cancelled) return;
        x = owner.win.getX() + mouseX;
        y = owner.win.getY() + mouseY;
        this.mods = mods & ~(InputEvent.BUTTON1_MASK | InputEvent.BUTTON2_MASK | InputEvent.BUTTON3_MASK) | InputEvent.BUTTON1_MASK;
        released = up;
        cancelled = cancel;
        if(up || cancel) owner.dragEnds(this);
        if(!posted) IntuiToolkit.systemEventQueue.postEvent(new InvocationEvent(owner.component, this));
        posted = true;
    }

    /* ----- the dispatch thread ----- */

    private boolean done, busy;
    private int lastX = Integer.MIN_VALUE, lastY, lastMods;

    /** Tells everybody where the mouse is now, also when what is under it has moved */
    public void run() {
        int x, y, mods;
        boolean up, cancel;
        synchronized(this) {
            // (busy: a listener opened a dialog, whose events come here)
            if(done || busy) return;
            posted = false;
            x = this.x;
            y = this.y;
            mods = this.mods;
            up = released;
            cancel = cancelled;
            busy = true;
        }
        try {
            if(cancel) {
                leave();
                end(NONE, false, x, y);
                return;
            }
            move(x, y, mods);
            if(up) drop(x, y);
        }
        finally {
            synchronized(this) {
                busy = false;
                if((released || cancelled) && !done && !posted) {
                    posted = true;
                    IntuiToolkit.systemEventQueue.postEvent(new InvocationEvent(owner.component, this));
                }
            }
        }
    }

    /** What the user wants to do: MOVE if possible, control = COPY, shift = MOVE, both = LINK */
    static int action(int mods, int possible) {
        int a;
        switch(mods & KEYS) {
            case KEYS: a = LINK; break;
            case InputEvent.CTRL_MASK: a = COPY; break;
            case InputEvent.SHIFT_MASK: a = MOVE; break;
            default: a = (possible & MOVE) != 0 ? MOVE : (possible & COPY) != 0 ? COPY : LINK;
        }
        return a & possible;
    }

    /** The place in the component that find() returned */
    private int hitX, hitY;

    /** The topmost component with an active DropTarget at a place on the screen */
    private Component find(int x, int y) {
        de.jamiga.intuition.Window w = owner.win == null ? null : owner.win.windowAt(x, y);
        if(w == null || !(w.userData instanceof IntuiWindowPeer)) return null;
        java.awt.Window c = (java.awt.Window)((IntuiWindowPeer)w.userData).component;
        if(IntuiDialogPeer.blocked(c) != null) return null;
        return find(c, x - w.getX(), y - w.getY());
    }

    private Component find(Component c, int x, int y) {
        if(c instanceof Container && !(c.getPeer() instanceof IntuiScrollPanePeer && !((IntuiScrollPanePeer)c.getPeer()).inView(x, y))) {
            Component[] all = ((Container)c).getComponents();
            for(int i = 0; i < all.length; i++) {
                Component in = all[i];
                int ix = x - in.getX(), iy = y - in.getY();
                if(!in.isVisible() || !in.contains(ix, iy)) continue;
                in = find(in, ix, iy);
                if(in != null) return in;
            }
        }
        DropTarget t = c.getDropTarget();
        if(t == null || !t.isActive()) return null;
        hitX = x;
        hitY = y;
        return c;
    }

    /** Where the mouse is, null: nowhere */
    private Component over;
    private DropTarget target;
    private DropTargetContext context;
    /** What the target allows, and what would happen now */
    private int targetActions, current;
    private boolean rejected;
    /** The source was told that something can be dropped here */
    private boolean told;

    private void attach(Component c) {
        over = c;
        target = c == null ? null : c.getDropTarget();
        context = target == null ? null : target.getDropTargetContext();
        targetActions = target == null ? NONE : target.getDefaultActions();
        if(context != null) context.addNotify(this);
    }

    private void detach() {
        if(context != null) context.removeNotify();
        over = null;
        target = null;
        context = null;
        targetActions = NONE;
    }

    /** (an error in a program must not leave the window without input) */
    private static void failed(Throwable t) {
        if(t instanceof ThreadDeath) throw (ThreadDeath)t;
        t.printStackTrace();
    }

    /** Tells the target that the mouse is not there any more */
    private void leave() {
        if(target == null) return;
        try {
            target.dragExit(new DropTargetEvent(context));
        }
        catch(Throwable t) {
            failed(t);
        }
        detach();
        current = NONE;
    }

    private void move(int x, int y, int mods) {
        int wanted = action(mods, sourceActions);
        boolean moved = x != lastX || y != lastY, changed = lastX != Integer.MIN_VALUE && wanted != action(lastMods, sourceActions);
        lastX = x;
        lastY = y;
        lastMods = mods;

        Component c = find(x, y);
        if(target != null && (c != over || c.getDropTarget() != target)) leave();
        boolean enter = c != null && target == null;
        current = c == null ? NONE : wanted;
        if(enter) {
            rejected = false;
            attach(c);
        }
        if(c != null) {
            try {
                DropTargetDragEvent e = new DropTargetDragEvent(context, new Point(hitX, hitY), wanted, sourceActions);
                if(enter) target.dragEnter(e);
                else if(changed) target.dropActionChanged(e);
                else target.dragOver(e);
                // (after rejectDrag() only until acceptDrag())
                if(rejected) current = NONE;
            }
            catch(Throwable t) {
                failed(t);
                current = NONE;
            }
        }

        if(source == null) return;
        try {
            boolean possible = current != NONE;
            if(possible || !told) {
                DragSourceDragEvent e = new DragSourceDragEvent(source, wanted, current & sourceActions, mods, x, y);
                if(possible) {
                    if(!told) source.dragEnter(e);
                    else if(changed) source.dropActionChanged(e);
                    else source.dragOver(e);
                }
                else if(changed) source.dropActionChanged(e);
            }
            else source.dragExit(new DragSourceEvent(source, x, y));
            told = possible;
            if(moved) source.dragMouseMoved(new DragSourceDragEvent(source, wanted, current & sourceActions, mods, x, y));
        }
        catch(Throwable t) {
            failed(t);
        }
    }

    /** What the target did with a drop: nothing yet, accepted, rejected, all done */
    private static final int WAIT = 1, ACCEPTED = 2, REJECTED = 3, COMPLETE = 0;
    private int status = COMPLETE;
    private boolean success;

    private void drop(int x, int y) {
        int result = NONE;
        success = false;
        if(target == null || current == NONE) leave();
        else {
            status = WAIT;
            try {
                target.drop(new DropTargetDropEvent(context, new Point(hitX, hitY), current, sourceActions, source != null));
            }
            catch(Throwable t) {
                failed(t);
            }
            if(status == WAIT) rejectDrop();
            if(status != COMPLETE) dropComplete(false);
            result = current;
        }
        end(result, success, x, y);
    }

    private void end(int action, boolean success, int x, int y) {
        done = true;
        detach();
        if(source == null) return;
        owner.dragPointer(null);
        try {
            source.dragDropEnd(new DragSourceDropEvent(source, action & sourceActions, success, x, y));
        }
        catch(Throwable t) {
            failed(t);
        }
    }

    /* ----- for the DropTargetContext ----- */

    public void setTargetActions(int actions) {
        targetActions = actions & (COPY | MOVE | LINK);
    }

    public int getTargetActions() {
        return targetActions;
    }

    public DropTarget getDropTarget() {
        return target;
    }

    public DataFlavor[] getTransferDataFlavors() {
        return getTransferable().getTransferDataFlavors();
    }

    public Transferable getTransferable() {
        return source != null ? source.getTransferable() : data;
    }

    public boolean isTransferableJVMLocal() {
        return source != null;
    }

    /** One action out of those that are possible */
    private static int one(int actions) {
        return (actions & MOVE) != 0 ? MOVE : (actions & COPY) != 0 ? COPY : (actions & LINK) == LINK ? LINK : NONE;
    }

    public void acceptDrag(int action) {
        if(target == null) throw new InvalidDnDOperationException("No Drag pending");
        current = one(action);
        if(current != NONE) rejected = false;
    }

    public void rejectDrag() {
        if(target == null) throw new InvalidDnDOperationException("No Drag pending");
        current = NONE;
        rejected = true;
    }

    public void acceptDrop(int action) {
        if(action == NONE) throw new IllegalArgumentException("invalid acceptDrop() action");
        if(status != WAIT && status != ACCEPTED) throw new InvalidDnDOperationException("invalid acceptDrop()");
        current = one(action & sourceActions);
        status = ACCEPTED;
    }

    public void rejectDrop() {
        if(status != WAIT) throw new InvalidDnDOperationException("invalid rejectDrop()");
        status = REJECTED;
        current = NONE;
        dropComplete(false);
    }

    public void dropComplete(boolean success) {
        if(status == COMPLETE) throw new InvalidDnDOperationException("No Drop pending");
        status = COMPLETE;
        this.success = success;
        detach();
    }

    /* ----- for the DragSourceContext ----- */

    public void startDrag(DragSourceContext context, Cursor c, Image image, Point offset) throws InvalidDnDOperationException {
        source = context;
        sourceActions = context.getSourceActions();
        if(!owner.dragBegins(this)) throw new InvalidDnDOperationException("Drag and drop in progress");
        setCursor(c);
    }

    public Cursor getCursor() {
        return cursor;
    }

    public void setCursor(Cursor c) {
        cursor = c;
        if(source != null && !done) owner.dragPointer(c == null ? Cursor.getDefaultCursor() : c);
    }

    public void transferablesFlavorsChanged() {
    }

    /* ----- icons of the Workbench ----- */

    /**
     * The user dropped icons on a window (listener)
     *
     * @param names (String[]) the files, null for an icon without one
     * @param x (int) the place in the window
     * @param y (int)
     */
    static void icons(final IntuiWindowPeer peer, String[] names, int x, int y) {
        final ArrayList files = new ArrayList(names.length);
        for(int i = 0; i < names.length; i++)
            if(names[i] != null) files.add(new File(names[i]));
        if(files.isEmpty()) return;
        Transferable t = new Transferable() {
            public DataFlavor[] getTransferDataFlavors() {
                return new DataFlavor[] { DataFlavor.javaFileListFlavor };
            }

            public boolean isDataFlavorSupported(DataFlavor f) {
                return DataFlavor.javaFileListFlavor.equals(f);
            }

            public Object getTransferData(DataFlavor f) throws UnsupportedFlavorException {
                if(!isDataFlavorSupported(f)) throw new UnsupportedFlavorException(f);
                return files.clone();
            }
        };
        IntuiDrag d = new IntuiDrag(peer);
        d.data = t;
        d.sourceActions = COPY;
        d.input(x, y, 0, true, false);
    }

    /* ----- the pointers, see DragSource ----- */

    private static final String[] ARROW = {
        ".", "..", ".o.", ".oo.", ".ooo.", ".oooo.", ".ooooo.", ".oooo...", ".oo.o.", ".o. .o.", "..  .o.", ".    ..." };
    private static final String[] PLUS = {
        ".......", ".oo#oo.", ".oo#oo.", ".#####.", ".oo#oo.", ".oo#oo.", "......." };
    private static final String[] CURVE = {
        ".......", ".oo###.", ".ooo##.", ".oo#o#.", ".o#ooo.", ".#oooo.", "......." };
    private static final String[] FORBIDDEN = {
        " ##### ", "##ooo##", "#ooo###", "#oo#oo#", "###ooo#", "##ooo##", " ##### " };

    /** For Toolkit.getDesktopProperty("DnD.Cursor..."), null: no such one */
    static Cursor cursor(String name) {
        String[] sign = name.endsWith("NoDrop") ? FORBIDDEN : name.equals("CopyDrop") ? PLUS : name.equals("LinkDrop") ? CURVE : null;
        if(sign == null && !name.equals("MoveDrop")) return null;
        return IntuiCursor.draw(name, ARROW, sign, 8, 7);
    }
}

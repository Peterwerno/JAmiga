/*
 * DragSourceContext.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.dnd;

import java.awt.*;
import java.awt.datatransfer.Transferable;
import java.awt.dnd.peer.DragSourceContextPeer;
import java.io.Serializable;
import java.util.TooManyListenersException;

/**
 * One drag, as seen from where it began: passes the events on to the listeners
 * and chooses the mouse pointer.
 */
public class DragSourceContext implements DragSourceListener, DragSourceMotionListener, Serializable {
    private static final long serialVersionUID = -115407898692194719L;

    protected static final int DEFAULT = 0;
    protected static final int ENTER = 1;
    protected static final int OVER = 2;
    protected static final int CHANGED = 3;

    private transient DragSourceContextPeer peer;
    private DragGestureEvent trigger;
    private Cursor cursor;
    private transient Transferable transferable;
    private transient DragSourceListener listener;
    /** The program chose the pointer */
    private boolean useCustomCursor;
    private int sourceActions;

    public DragSourceContext(DragSourceContextPeer peer, DragGestureEvent trigger, Cursor dragCursor, Image dragImage,
                             Point offset, Transferable t, DragSourceListener dsl) {
        if(peer == null) throw new NullPointerException("DragSourceContextPeer");
        if(trigger == null) throw new NullPointerException("Trigger");
        if(trigger.getDragSource() == null) throw new IllegalArgumentException("DragSource");
        if(trigger.getComponent() == null) throw new IllegalArgumentException("Component");
        sourceActions = trigger.getSourceAsDragGestureRecognizer().getSourceActions();
        if(sourceActions == DnDConstants.ACTION_NONE) throw new IllegalArgumentException("source actions");
        if(trigger.getDragAction() == DnDConstants.ACTION_NONE) throw new IllegalArgumentException("no drag action");
        if(t == null) throw new NullPointerException("Transferable");
        if(dragImage != null && offset == null) throw new NullPointerException("offset");

        this.peer = peer;
        this.trigger = trigger;
        cursor = dragCursor;
        transferable = t;
        listener = dsl;
        useCustomCursor = dragCursor != null;
        updateCurrentCursor(trigger.getDragAction(), sourceActions, DEFAULT);
    }

    public DragSource getDragSource() {
        return trigger.getDragSource();
    }

    public Component getComponent() {
        return trigger.getComponent();
    }

    public DragGestureEvent getTrigger() {
        return trigger;
    }

    public int getSourceActions() {
        return sourceActions;
    }

    /** null: the pointer tells again what would happen */
    public synchronized void setCursor(Cursor c) {
        useCustomCursor = c != null;
        show(c);
    }

    public Cursor getCursor() {
        return cursor;
    }

    private void show(Cursor c) {
        if(cursor != null && cursor.equals(c)) return;
        cursor = c;
        if(peer != null) peer.setCursor(c);
    }

    public synchronized void addDragSourceListener(DragSourceListener dsl) throws TooManyListenersException {
        if(dsl == null) return;
        if(equals(dsl)) throw new IllegalArgumentException("DragSourceContext may not be its own listener");
        if(listener != null) throw new TooManyListenersException();
        listener = dsl;
    }

    public synchronized void removeDragSourceListener(DragSourceListener dsl) {
        if(listener == null || !listener.equals(dsl)) throw new IllegalArgumentException();
        listener = null;
    }

    public void transferablesFlavorsChanged() {
        if(peer != null) peer.transferablesFlavorsChanged();
    }

    public void dragEnter(DragSourceDragEvent e) {
        if(listener != null) listener.dragEnter(e);
        if(getDragSource().all() != null) getDragSource().all().dragEnter(e);
        updateCurrentCursor(sourceActions, e.getTargetActions(), ENTER);
    }

    public void dragOver(DragSourceDragEvent e) {
        if(listener != null) listener.dragOver(e);
        if(getDragSource().all() != null) getDragSource().all().dragOver(e);
        updateCurrentCursor(sourceActions, e.getTargetActions(), OVER);
    }

    public void dragExit(DragSourceEvent e) {
        if(listener != null) listener.dragExit(e);
        if(getDragSource().all() != null) getDragSource().all().dragExit(e);
        updateCurrentCursor(DnDConstants.ACTION_NONE, DnDConstants.ACTION_NONE, DEFAULT);
    }

    public void dropActionChanged(DragSourceDragEvent e) {
        if(listener != null) listener.dropActionChanged(e);
        if(getDragSource().all() != null) getDragSource().all().dropActionChanged(e);
        updateCurrentCursor(sourceActions, e.getTargetActions(), CHANGED);
    }

    public void dragDropEnd(DragSourceDropEvent e) {
        if(listener != null) listener.dragDropEnd(e);
        if(getDragSource().all() != null) getDragSource().all().dragDropEnd(e);
    }

    public void dragMouseMoved(DragSourceDragEvent e) {
        if(getDragSource().allMotion() != null) getDragSource().allMotion().dragMouseMoved(e);
    }

    public Transferable getTransferable() {
        return transferable;
    }

    /**
     * Shows the pointer for what would happen now, if the program did not
     * choose one
     */
    protected synchronized void updateCurrentCursor(int sourceAct, int targetAct, int status) {
        if(useCustomCursor) return;
        int both = status == ENTER || status == OVER || status == CHANGED ? sourceAct & targetAct : DnDConstants.ACTION_NONE;
        int shown = both == DnDConstants.ACTION_NONE ? sourceAct : both;
        if((shown & DnDConstants.ACTION_LINK) != 0)
            show(both == DnDConstants.ACTION_NONE ? DragSource.DefaultLinkNoDrop : DragSource.DefaultLinkDrop);
        else if((shown & DnDConstants.ACTION_MOVE) != 0)
            show(both == DnDConstants.ACTION_NONE ? DragSource.DefaultMoveNoDrop : DragSource.DefaultMoveDrop);
        else show(both == DnDConstants.ACTION_NONE ? DragSource.DefaultCopyNoDrop : DragSource.DefaultCopyDrop);
    }
}

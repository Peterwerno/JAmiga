/*
 * DragGestureRecognizer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.dnd;

import java.awt.Component;
import java.awt.Point;
import java.awt.event.InputEvent;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.util.ArrayList;
import java.util.TooManyListenersException;

/**
 * Watches a component for what begins a drag. The one for the mouse is made
 * by de.jamiga.intuition.peer.IntuiToolkit.
 */
public abstract class DragGestureRecognizer implements Serializable {
    private static final long serialVersionUID = 8996673345831063337L;

    protected DragSource dragSource;
    protected Component component;
    protected transient DragGestureListener dragGestureListener;
    protected int sourceActions;
    /** The events so far (InputEvent) */
    protected ArrayList events = new ArrayList(1);

    protected DragGestureRecognizer(DragSource ds, Component c, int sa, DragGestureListener dgl) {
        if(ds == null) throw new IllegalArgumentException("null drag source");
        dragSource = ds;
        component = c;
        setSourceActions(sa);
        try {
            if(dgl != null) addDragGestureListener(dgl);
        }
        catch(TooManyListenersException e) {}       // the first one
    }

    protected DragGestureRecognizer(DragSource ds, Component c, int sa) {
        this(ds, c, sa, null);
    }

    protected DragGestureRecognizer(DragSource ds, Component c) {
        this(ds, c, DnDConstants.ACTION_NONE);
    }

    protected DragGestureRecognizer(DragSource ds) {
        this(ds, null);
    }

    protected abstract void registerListeners();

    protected abstract void unregisterListeners();

    public DragSource getDragSource() {
        return dragSource;
    }

    public synchronized Component getComponent() {
        return component;
    }

    public synchronized void setComponent(Component c) {
        if(component != null && dragGestureListener != null) unregisterListeners();
        component = c;
        if(component != null && dragGestureListener != null) registerListeners();
    }

    public synchronized int getSourceActions() {
        return sourceActions;
    }

    public synchronized void setSourceActions(int actions) {
        sourceActions = actions & (DnDConstants.ACTION_COPY_OR_MOVE | DnDConstants.ACTION_LINK);
    }

    public InputEvent getTriggerEvent() {
        return events.isEmpty() ? null : (InputEvent)events.get(0);
    }

    public void resetRecognizer() {
        events.clear();
    }

    public synchronized void addDragGestureListener(DragGestureListener dgl) throws TooManyListenersException {
        if(dragGestureListener != null) throw new TooManyListenersException();
        dragGestureListener = dgl;
        if(dgl != null && component != null) registerListeners();
    }

    public synchronized void removeDragGestureListener(DragGestureListener dgl) {
        if(dragGestureListener == null || !dragGestureListener.equals(dgl)) throw new IllegalArgumentException();
        dragGestureListener = null;
        if(component != null) unregisterListeners();
    }

    /** Tells the listener that the user begins to drag */
    protected synchronized void fireDragGestureRecognized(int dragAction, Point p) {
        try {
            if(dragGestureListener != null) dragGestureListener.dragGestureRecognized(new DragGestureEvent(this, dragAction, p, events));
        }
        finally {
            events.clear();
        }
    }

    protected synchronized void appendEvent(InputEvent e) {
        events.add(e);
    }

    private void readObject(ObjectInputStream s) throws ClassNotFoundException, IOException {
        s.defaultReadObject();
        dragGestureListener = (DragGestureListener)s.readObject();
    }

    private void writeObject(ObjectOutputStream s) throws IOException {
        s.defaultWriteObject();
        s.writeObject(dragGestureListener instanceof Serializable ? dragGestureListener : null);
    }
}

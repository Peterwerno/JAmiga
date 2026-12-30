/*
 * DragSource.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.dnd;

import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.dnd.peer.DragSourceContextPeer;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.util.EventListener;

/**
 * Starts drags, see de.jamiga.intuition.peer.IntuiDrag for what happens then.
 */
public class DragSource implements Serializable {
    private static final long serialVersionUID = 6236096958971414066L;

    public static final Cursor DefaultCopyDrop = cursor("CopyDrop");
    public static final Cursor DefaultMoveDrop = cursor("MoveDrop");
    public static final Cursor DefaultLinkDrop = cursor("LinkDrop");
    public static final Cursor DefaultCopyNoDrop = cursor("CopyNoDrop");
    public static final Cursor DefaultMoveNoDrop = cursor("MoveNoDrop");
    public static final Cursor DefaultLinkNoDrop = cursor("LinkNoDrop");

    private static DragSource defaultSource;

    private transient FlavorMap flavorMap = SystemFlavorMap.getDefaultFlavorMap();
    private transient DragSourceListener listener;
    private transient DragSourceMotionListener motionListener;

    private static Cursor cursor(String name) {
        if(GraphicsEnvironment.isHeadless()) return null;
        return (Cursor)Toolkit.getDefaultToolkit().getDesktopProperty("DnD.Cursor." + name);
    }

    public DragSource() throws HeadlessException {
        if(GraphicsEnvironment.isHeadless()) throw new HeadlessException();
    }

    public static synchronized DragSource getDefaultDragSource() {
        if(defaultSource == null) defaultSource = new DragSource();
        return defaultSource;
    }

    /** The pointer of the Amiga is too small for a picture beside it */
    public static boolean isDragImageSupported() {
        return false;
    }

    public void startDrag(DragGestureEvent trigger, Cursor dragCursor, Image dragImage, Point imageOffset,
                          Transferable transferable, DragSourceListener dsl, FlavorMap map) throws InvalidDnDOperationException {
        if(map != null) flavorMap = map;
        DragSourceContextPeer peer = Toolkit.getDefaultToolkit().createDragSourceContextPeer(trigger);
        DragSourceContext context = createDragSourceContext(peer, trigger, dragCursor, dragImage, imageOffset, transferable, dsl);
        if(context == null) throw new InvalidDnDOperationException();
        peer.startDrag(context, context.getCursor(), dragImage, imageOffset);
    }

    public void startDrag(DragGestureEvent trigger, Cursor dragCursor, Transferable transferable, DragSourceListener dsl,
                          FlavorMap map) throws InvalidDnDOperationException {
        startDrag(trigger, dragCursor, null, null, transferable, dsl, map);
    }

    public void startDrag(DragGestureEvent trigger, Cursor dragCursor, Image dragImage, Point dragOffset,
                          Transferable transferable, DragSourceListener dsl) throws InvalidDnDOperationException {
        startDrag(trigger, dragCursor, dragImage, dragOffset, transferable, dsl, null);
    }

    public void startDrag(DragGestureEvent trigger, Cursor dragCursor, Transferable transferable,
                          DragSourceListener dsl) throws InvalidDnDOperationException {
        startDrag(trigger, dragCursor, null, null, transferable, dsl, null);
    }

    protected DragSourceContext createDragSourceContext(DragSourceContextPeer peer, DragGestureEvent trigger, Cursor dragCursor,
                                                        Image dragImage, Point imageOffset, Transferable t, DragSourceListener dsl) {
        return new DragSourceContext(peer, trigger, dragCursor, dragImage, imageOffset, t, dsl);
    }

    public FlavorMap getFlavorMap() {
        return flavorMap;
    }

    public DragGestureRecognizer createDragGestureRecognizer(Class kind, Component c, int actions, DragGestureListener dgl) {
        return Toolkit.getDefaultToolkit().createDragGestureRecognizer(kind, this, c, actions, dgl);
    }

    public DragGestureRecognizer createDefaultDragGestureRecognizer(Component c, int actions, DragGestureListener dgl) {
        return createDragGestureRecognizer(MouseDragGestureRecognizer.class, c, actions, dgl);
    }

    /* ----- listeners for all drags of this source ----- */

    public synchronized void addDragSourceListener(DragSourceListener l) {
        if(l != null) listener = DnDEventMulticaster.add(listener, l);
    }

    public synchronized void removeDragSourceListener(DragSourceListener l) {
        if(l != null) listener = DnDEventMulticaster.remove(listener, l);
    }

    public DragSourceListener[] getDragSourceListeners() {
        return (DragSourceListener[])getListeners(DragSourceListener.class);
    }

    public synchronized void addDragSourceMotionListener(DragSourceMotionListener l) {
        if(l != null) motionListener = DnDEventMulticaster.add(motionListener, l);
    }

    public synchronized void removeDragSourceMotionListener(DragSourceMotionListener l) {
        if(l != null) motionListener = DnDEventMulticaster.remove(motionListener, l);
    }

    public DragSourceMotionListener[] getDragSourceMotionListeners() {
        return (DragSourceMotionListener[])getListeners(DragSourceMotionListener.class);
    }

    public EventListener[] getListeners(Class type) {
        return AWTEventMulticaster.getListeners(type == DragSourceListener.class ? listener :
                                                type == DragSourceMotionListener.class ? (EventListener)motionListener : null, type);
    }

    /** One object for all of them, null: none */
    DragSourceListener all() {
        return listener;
    }

    DragSourceMotionListener allMotion() {
        return motionListener;
    }

    /** How far the mouse must go with the button down (since Java 1.5) */
    public static int getDragThreshold() {
        Object o = Toolkit.getDefaultToolkit().getDesktopProperty("DnD.gestureMotionThreshold");
        return o instanceof Integer ? ((Integer)o).intValue() : 5;
    }

    private void writeObject(ObjectOutputStream s) throws IOException {
        s.defaultWriteObject();
        s.writeObject(flavorMap instanceof Serializable ? flavorMap : null);
    }

    private void readObject(ObjectInputStream s) throws ClassNotFoundException, IOException {
        s.defaultReadObject();
        flavorMap = (FlavorMap)s.readObject();
        if(flavorMap == null) flavorMap = SystemFlavorMap.getDefaultFlavorMap();
    }
}

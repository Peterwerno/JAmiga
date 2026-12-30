/*
 * DropTarget.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.dnd;

import java.awt.*;
import java.awt.datatransfer.FlavorMap;
import java.awt.datatransfer.SystemFlavorMap;
import java.awt.dnd.peer.DropTargetContextPeer;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.peer.ComponentPeer;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.util.TooManyListenersException;

/**
 * Makes a component a place where something can be dropped. The events come
 * from de.jamiga.intuition.peer.IntuiDrag.
 */
public class DropTarget implements DropTargetListener, Serializable {
    private static final long serialVersionUID = -6283860791671019047L;

    private DropTargetContext dropTargetContext;
    private Component component;
    private transient DropTargetListener listener;
    private transient DropTargetAutoScroller autoScroller;
    private transient FlavorMap flavorMap;
    int actions = DnDConstants.ACTION_COPY_OR_MOVE;
    boolean active = true;

    public DropTarget(Component c, int ops, DropTargetListener dtl, boolean act, FlavorMap fm) throws HeadlessException {
        if(GraphicsEnvironment.isHeadless()) throw new HeadlessException();
        setDefaultActions(ops);
        if(dtl != null) {
            try {
                addDropTargetListener(dtl);
            }
            catch(TooManyListenersException e) {}       // the first one
        }
        if(c != null) {
            component = c;
            c.setDropTarget(this);
            setActive(act);
        }
        flavorMap = fm != null ? fm : SystemFlavorMap.getDefaultFlavorMap();
    }

    public DropTarget(Component c, int ops, DropTargetListener dtl, boolean act) throws HeadlessException {
        this(c, ops, dtl, act, null);
    }

    public DropTarget() throws HeadlessException {
        this(null, DnDConstants.ACTION_COPY_OR_MOVE, null, true, null);
    }

    public DropTarget(Component c, DropTargetListener dtl) throws HeadlessException {
        this(c, DnDConstants.ACTION_COPY_OR_MOVE, dtl, true, null);
    }

    public DropTarget(Component c, int ops, DropTargetListener dtl) throws HeadlessException {
        this(c, ops, dtl, true);
    }

    public synchronized void setComponent(Component c) {
        if(component == c) return;
        Component old = component;
        if(old != null) {
            clearAutoscroll();
            component = null;
            if(old.getDropTarget() == this) old.setDropTarget(null);
        }
        component = c;
        if(c != null && c.getDropTarget() != this) c.setDropTarget(this);
    }

    public synchronized Component getComponent() {
        return component;
    }

    public void setDefaultActions(int ops) {
        getDropTargetContext().setTargetActions(ops & (DnDConstants.ACTION_COPY_OR_MOVE | DnDConstants.ACTION_REFERENCE));
    }

    public int getDefaultActions() {
        return actions;
    }

    public synchronized void setActive(boolean isActive) {
        active = isActive;
        if(!active) clearAutoscroll();
    }

    public boolean isActive() {
        return active;
    }

    public synchronized void addDropTargetListener(DropTargetListener dtl) throws TooManyListenersException {
        if(dtl == null) return;
        if(equals(dtl)) throw new IllegalArgumentException("DropTarget may not be its own Listener");
        if(listener != null) throw new TooManyListenersException();
        listener = dtl;
    }

    public synchronized void removeDropTargetListener(DropTargetListener dtl) {
        if(dtl == null || listener == null) return;
        if(!listener.equals(dtl)) throw new IllegalArgumentException("listener mismatch");
        listener = null;
    }

    public synchronized void dragEnter(DropTargetDragEvent e) {
        if(!active) return;
        if(listener != null) listener.dragEnter(e);
        else e.getDropTargetContext().setTargetActions(DnDConstants.ACTION_NONE);
        initializeAutoscrolling(e.getLocation());
    }

    public synchronized void dragOver(DropTargetDragEvent e) {
        if(!active) return;
        if(listener != null) listener.dragOver(e);
        updateAutoscroll(e.getLocation());
    }

    public synchronized void dropActionChanged(DropTargetDragEvent e) {
        if(!active) return;
        if(listener != null) listener.dropActionChanged(e);
        updateAutoscroll(e.getLocation());
    }

    public synchronized void dragExit(DropTargetEvent e) {
        if(!active) return;
        if(listener != null) listener.dragExit(e);
        clearAutoscroll();
    }

    public synchronized void drop(DropTargetDropEvent e) {
        clearAutoscroll();
        if(listener != null && active) listener.drop(e);
        else e.rejectDrop();
    }

    public FlavorMap getFlavorMap() {
        return flavorMap;
    }

    public void setFlavorMap(FlavorMap fm) {
        flavorMap = fm == null ? SystemFlavorMap.getDefaultFlavorMap() : fm;
    }

    /** (IntuiDrag finds the targets itself, the peers need not know them) */
    public void addNotify(ComponentPeer peer) {
    }

    public void removeNotify(ComponentPeer peer) {
    }

    public DropTargetContext getDropTargetContext() {
        if(dropTargetContext == null) dropTargetContext = createDropTargetContext();
        return dropTargetContext;
    }

    protected DropTargetContext createDropTargetContext() {
        return new DropTargetContext(this);
    }

    /* ----- scrolling while something is held over the edge ----- */

    protected DropTargetAutoScroller createDropTargetAutoScroller(Component c, Point p) {
        return new DropTargetAutoScroller(c, p);
    }

    protected void initializeAutoscrolling(Point p) {
        if(component instanceof Autoscroll) autoScroller = createDropTargetAutoScroller(component, p);
    }

    protected void updateAutoscroll(Point p) {
        if(autoScroller != null) autoScroller.updateLocation(p);
    }

    protected void clearAutoscroll() {
        if(autoScroller == null) return;
        autoScroller.stop();
        autoScroller = null;
    }

    /**
     * Asks a component ten times per second to scroll while the mouse is near
     * its edge. The thread for the time is there only then.
     */
    protected static class DropTargetAutoScroller implements ActionListener, Runnable {
        private static final int INTERVAL = 100;

        private final Component component;
        private Point point;
        private Thread timer;

        protected DropTargetAutoScroller(Component c, Point p) {
            component = c;
            updateLocation(p);
        }

        protected synchronized void updateLocation(Point p) {
            point = p;
            if(!nearEdge(component, p)) stop();
            else if(timer == null) {
                timer = new Thread(this, "Autoscroll");
                timer.setDaemon(true);
                timer.start();
            }
        }

        /** Tells if it should scroll now (Swing has another way, see de.jamiga.swing.Drops) */
        protected boolean nearEdge(Component c, Point p) {
            Insets in = ((Autoscroll)c).getAutoscrollInsets();
            int w = c.getWidth(), h = c.getHeight(), x = p.x, y = p.y;
            return x >= 0 && y >= 0 && x < w && y < h &&
                   (x < in.left || y < in.top || x >= w - in.right || y >= h - in.bottom);
        }

        protected void scroll(Component c, Point p) {
            ((Autoscroll)c).autoscroll(p);
        }

        protected synchronized void stop() {
            if(timer != null) timer.interrupt();
            timer = null;
        }

        private synchronized boolean running(Thread t) {
            return timer == t;
        }

        /** Only for the timer, and in the dispatch thread for what it posts */
        public void run() {
            final Thread me = Thread.currentThread();
            final ActionEvent event = new ActionEvent(component, ActionEvent.ACTION_PERFORMED, null);
            try {
                while(running(me)) {
                    Thread.sleep(INTERVAL);
                    // (waits for it, so slow machines do not pile them up)
                    EventQueue.invokeAndWait(new Runnable() {
                        public void run() {
                            if(running(me)) actionPerformed(event);
                        }
                    });
                }
            }
            catch(InterruptedException e) {}
            catch(java.lang.reflect.InvocationTargetException e) {
                e.getTargetException().printStackTrace();
            }
        }

        public void actionPerformed(ActionEvent e) {
            if(!nearEdge(component, point)) return;
            scroll(component, point);
            again(component);
        }
    }

    /** The mouse stands still, but what is under it has moved */
    static void again(Component c) {
        DropTarget t = c.getDropTarget();
        DropTargetContextPeer peer = t == null ? null : t.getDropTargetContext().peer();
        if(peer instanceof Runnable) ((Runnable)peer).run();
    }

    private void writeObject(ObjectOutputStream s) throws IOException {
        s.defaultWriteObject();
        s.writeObject(listener instanceof Serializable ? listener : null);
    }

    private void readObject(ObjectInputStream s) throws ClassNotFoundException, IOException {
        s.defaultReadObject();
        listener = (DropTargetListener)s.readObject();
        flavorMap = SystemFlavorMap.getDefaultFlavorMap();
    }
}

/*
 * Drops.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import java.awt.dnd.*;
import javax.swing.*;
import javax.swing.event.EventListenerList;
import javax.swing.plaf.UIResource;
import javax.swing.text.Caret;
import javax.swing.text.JTextComponent;
import javax.swing.tree.TreePath;

/**
 * The DropTarget of the components of Swing: hands to their TransferHandler
 * what is dropped. While something is over the component, the selection or the
 * caret shows where it would go to, as in Java 1.4.
 *
 * JComponent.getDropTarget() makes it when it is needed. Unlike other
 * DropTargets it takes several listeners.
 */
public final class Drops extends DropTarget implements UIResource {
    private EventListenerList others;

    private JComponent component() {
        return (JComponent)getComponent();
    }

    public void addDropTargetListener(DropTargetListener l) {
        if(others == null) others = new EventListenerList();
        others.add(DropTargetListener.class, l);
    }

    public void removeDropTargetListener(DropTargetListener l) {
        if(others != null) others.remove(DropTargetListener.class, l);
    }

    private DropTargetListener[] others() {
        return others == null ? new DropTargetListener[0] :
               (DropTargetListener[])others.getListeners(DropTargetListener.class);
    }

    /* ----- the TransferHandler ----- */

    private boolean possible;

    private void answer(DropTargetDragEvent e) {
        int action = e.getDropAction();
        if(possible && action != DnDConstants.ACTION_NONE) e.acceptDrag(action);
        else e.rejectDrag();
    }

    public synchronized void dragEnter(DropTargetDragEvent e) {
        JComponent c = component();
        TransferHandler h = c.getTransferHandler();
        possible = h != null && h.canImport(c, e.getCurrentDataFlavors());
        answer(e);
        if(possible) {
            save(c);
            show(c, e.getLocation());
        }
        DropTargetListener[] all = others();
        for(int i = 0; i < all.length; i++) all[i].dragEnter(e);
        initializeAutoscrolling(e.getLocation());
    }

    public synchronized void dragOver(DropTargetDragEvent e) {
        answer(e);
        if(possible) show(component(), e.getLocation());
        DropTargetListener[] all = others();
        for(int i = 0; i < all.length; i++) all[i].dragOver(e);
        updateAutoscroll(e.getLocation());
    }

    public synchronized void dropActionChanged(DropTargetDragEvent e) {
        answer(e);
        DropTargetListener[] all = others();
        for(int i = 0; i < all.length; i++) all[i].dropActionChanged(e);
        updateAutoscroll(e.getLocation());
    }

    public synchronized void dragExit(DropTargetEvent e) {
        clearAutoscroll();
        if(possible) restore(component());
        saved = null;
        DropTargetListener[] all = others();
        for(int i = 0; i < all.length; i++) all[i].dragExit(e);
    }

    public synchronized void drop(DropTargetDropEvent e) {
        clearAutoscroll();
        JComponent c = component();
        TransferHandler h = c.getTransferHandler();
        if(possible) hideCaret(c);
        saved = null;
        int action = e.getDropAction();
        if(possible && h != null && action != DnDConstants.ACTION_NONE) {
            e.acceptDrop(action);
            boolean ok = false;
            try {
                ok = h.importData(c, e.getTransferable());
            }
            finally {
                e.dropComplete(ok);
            }
        }
        else if(others().length == 0) e.rejectDrop();
        DropTargetListener[] all = others();
        for(int i = 0; i < all.length; i++) all[i].drop(e);
    }

    /* ----- where it would go to ----- */

    /** The selection before: int[], TreePath[] or two int[]; null: none */
    private Object saved;
    private boolean caretWasVisible;

    private void save(JComponent c) {
        if(c instanceof JTextComponent) {
            Caret k = ((JTextComponent)c).getCaret();
            saved = new int[] { k.getMark(), k.getDot() };
            caretWasVisible = k.isVisible();
        }
        else if(c instanceof JList) saved = ((JList)c).getSelectedIndices();
        else if(c instanceof JTable) saved = new int[][] { ((JTable)c).getSelectedRows(), ((JTable)c).getSelectedColumns() };
        else if(c instanceof JTree) saved = ((JTree)c).getSelectionPaths();
    }

    private void show(JComponent c, Point p) {
        if(c instanceof JTextComponent) {
            Caret k = ((JTextComponent)c).getCaret();
            int pos = ((JTextComponent)c).viewToModel(p);
            if(pos >= 0 && (pos != k.getDot() || pos != k.getMark())) k.setDot(pos);
            if(!k.isVisible()) k.setVisible(true);
        }
        else if(c instanceof JList) {
            int i = ((JList)c).locationToIndex(p);
            if(i >= 0) ((JList)c).setSelectionInterval(i, i);
        }
        else if(c instanceof JTable) {
            JTable t = (JTable)c;
            int row = t.rowAtPoint(p), column = t.columnAtPoint(p);
            if(row >= 0) t.setRowSelectionInterval(row, row);
            if(column >= 0) t.setColumnSelectionInterval(column, column);
        }
        else if(c instanceof JTree) {
            TreePath path = ((JTree)c).getClosestPathForLocation(p.x, p.y);
            if(path != null && !path.equals(((JTree)c).getSelectionPath())) ((JTree)c).setSelectionPath(path);
        }
    }

    private void hideCaret(JComponent c) {
        if(!(c instanceof JTextComponent)) return;
        Caret k = ((JTextComponent)c).getCaret();
        if(k.isVisible() != caretWasVisible) k.setVisible(caretWasVisible);
    }

    private void restore(JComponent c) {
        hideCaret(c);
        if(c instanceof JTextComponent) {
            Caret k = ((JTextComponent)c).getCaret();
            int[] old = (int[])saved;
            int n = ((JTextComponent)c).getDocument().getLength();
            k.setDot(Math.min(old[0], n));
            if(old[1] != old[0]) k.moveDot(Math.min(old[1], n));
        }
        else if(c instanceof JList) ((JList)c).setSelectedIndices((int[])saved);
        else if(c instanceof JTable) {
            JTable t = (JTable)c;
            int[][] old = (int[][])saved;
            t.clearSelection();
            for(int i = 0; i < old[0].length; i++)
                if(old[0][i] < t.getRowCount()) t.addRowSelectionInterval(old[0][i], old[0][i]);
            for(int i = 0; i < old[1].length; i++)
                if(old[1][i] < t.getColumnCount()) t.addColumnSelectionInterval(old[1][i], old[1][i]);
        }
        else if(c instanceof JTree) ((JTree)c).setSelectionPaths((TreePath[])saved);
    }

    /* ----- scrolling ----- */

    protected void initializeAutoscrolling(Point p) {
        super.initializeAutoscrolling(p);
        if(possible && !(getComponent() instanceof Autoscroll) && getComponent() instanceof Scrollable &&
           getComponent().getParent() instanceof JViewport) scroller = new Scroller(getComponent(), p);
    }

    protected void updateAutoscroll(Point p) {
        super.updateAutoscroll(p);
        if(scroller != null) scroller.updateLocation(p);
    }

    protected void clearAutoscroll() {
        super.clearAutoscroll();
        if(scroller != null) scroller.stop();
        scroller = null;
    }

    private Scroller scroller;

    /** For components in a JScrollPane */
    private static final class Scroller extends DropTargetAutoScroller {
        private static final int EDGE = 12;

        Scroller(Component c, Point p) {
            super(c, p);
        }

        protected void updateLocation(Point p) {
            super.updateLocation(p);
        }

        protected void stop() {
            super.stop();
        }

        /** The part to show next, null: not near the edge */
        private static Rectangle next(Component c, Point p) {
            Rectangle r = ((JComponent)c).getVisibleRect();
            if(!r.contains(p)) return null;
            int ex = Math.min(EDGE, r.width / 4), ey = Math.min(EDGE, r.height / 4);
            int dx = p.x < r.x + ex ? -1 : p.x >= r.x + r.width - ex ? 1 : 0;
            int dy = p.y < r.y + ey ? -1 : p.y >= r.y + r.height - ey ? 1 : 0;
            Scrollable s = (Scrollable)c;
            int x = Math.max(0, Math.min(r.x + (dx == 0 ? 0 : dx * s.getScrollableUnitIncrement(r, SwingConstants.HORIZONTAL, dx)),
                                         c.getWidth() - r.width));
            int y = Math.max(0, Math.min(r.y + (dy == 0 ? 0 : dy * s.getScrollableUnitIncrement(r, SwingConstants.VERTICAL, dy)),
                                         c.getHeight() - r.height));
            return x == r.x && y == r.y ? null : new Rectangle(x, y, r.width, r.height);
        }

        protected boolean nearEdge(Component c, Point p) {
            return next(c, p) != null;
        }

        protected void scroll(Component c, Point p) {
            Rectangle r = next(c, p);
            if(r != null) ((JComponent)c).scrollRectToVisible(r);
        }
    }
}

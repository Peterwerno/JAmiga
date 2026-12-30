/*
 * DragGesture.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.dnd.DragSource;
import java.awt.event.MouseEvent;
import javax.swing.JComponent;
import javax.swing.SwingUtilities;
import javax.swing.TransferHandler;

/**
 * For the lists, tables, trees and texts after setDragEnabled(true): finds
 * out if the user begins to drag. Their UI classes call it, see ci/dnd.py.
 */
public final class DragGesture {
    /** Where the button is down now, null: nowhere, or that is no drag */
    private static MouseEvent press;

    private DragGesture() {
    }

    /**
     * The button went down on something that could be dragged
     *
     * @return false: that cannot become a drag
     */
    public static boolean pressed(JComponent c, MouseEvent e) {
        press = null;
        begun = null;
        TransferHandler h = c.getTransferHandler();
        if(h == null || !SwingUtilities.isLeftMouseButton(e) || h.getSourceActions(c) == TransferHandler.NONE) return false;
        press = e;
        return true;
    }

    /**
     * The mouse moved with the button down
     *
     * @return true: the component should not select with it
     */
    public static boolean dragged(JComponent c, MouseEvent e) {
        MouseEvent p = press;
        // (when nothing was dragged after all, more movements follow)
        if(p == null && begun == c) return true;
        if(p == null || p.getSource() != c) return false;
        int far = DragSource.getDragThreshold();
        if(Math.abs(e.getX() - p.getX()) > far || Math.abs(e.getY() - p.getY()) > far) {
            press = null;
            begun = c;
            TransferHandler h = c.getTransferHandler();
            int possible = h.getSourceActions(c), copy = TransferHandler.COPY, move = TransferHandler.MOVE;
            int action = e.isControlDown() ? copy : e.isShiftDown() || (possible & move) != 0 ? move : copy;
            h.exportAsDrag(c, p, action & possible);
        }
        return true;
    }

    /** Where dragging began with the button that is still down */
    private static JComponent begun;

    /** The button is up again without a drag */
    public static boolean released(JComponent c) {
        boolean was = press != null && press.getSource() == c;
        press = null;
        begun = null;
        return was;
    }
}

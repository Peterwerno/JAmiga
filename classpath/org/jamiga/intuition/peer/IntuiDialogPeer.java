/*
 * IntuiDialogPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.Dialog;
import java.awt.EventQueue;
import java.awt.peer.DialogPeer;
import java.util.Vector;

/**
 * A java.awt.Dialog. While a modal dialog is open, the listeners of the
 * other windows drop mouse, key, menu and close events (see blocked()).
 */
public class IntuiDialogPeer extends IntuiFramePeer implements DialogPeer {
    /** The open modal dialogs (Dialog), the newest last */
    private static final Vector modal = new Vector();

    public IntuiDialogPeer(Dialog target) {
        super(target, target.getTitle(), target.isResizable());
    }

    /** A dialog without a position opens over the middle of its owner */
    protected org.jamiga.intuition.Window createWindow() {
        java.awt.Window owner = ((Dialog)component).getOwner();
        if(x == 0 && y == 0 && owner != null && owner.isVisible()) {
            x = Math.max(0, owner.getX() + (owner.getWidth() - width) / 2);
            y = Math.max(0, owner.getY() + (owner.getHeight() - height) / 2);
        }
        return super.createWindow();
    }

    /** Notes that this dialog keeps the other windows from getting input */
    void setModal(boolean on) {
        synchronized(modal) {
            modal.removeElement(component);
            if(on) modal.addElement(component);
        }
    }

    public void setVisible(boolean visible) {
        if(!visible || !modal.contains(component)) setModal(visible && ((Dialog)component).isModal());
        super.setVisible(visible);
        // opening the window failed: do not lock the program
        if(visible && listener == null) {
            modal.removeElement(component);
            EventQueue.invokeLater(new Runnable() {
                public void run() {
                    component.setVisible(false);
                }
            });
        }
    }

    /**
     * Returns the modal dialog that keeps a window from getting input
     *
     * @param w (Window) the window
     * @return the dialog, null when the window may be used
     */
    static Dialog blocked(java.awt.Window w) {
        Dialog d;
        synchronized(modal) {
            if(modal.isEmpty()) return null;
            d = (Dialog)modal.lastElement();
        }
        // The dialog itself and the windows it owns can be used
        for(java.awt.Window o = w; o != null; o = o.getOwner())
            if(o == d) return null;
        return d;
    }
}

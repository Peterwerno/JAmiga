/*
 * DropTargetDropEvent.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.dnd;

import java.awt.Point;
import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.util.List;

/**
 * Something was dropped on a DropTarget. It must call acceptDrop() before it
 * reads the data and dropComplete() afterwards, or rejectDrop().
 */
public class DropTargetDropEvent extends DropTargetEvent {
    private static final long serialVersionUID = -1721911170440459322L;

    private final Point location;
    private final int actions;
    private final int dropAction;
    private final boolean isLocalTx;

    public DropTargetDropEvent(DropTargetContext dtc, Point cursorLocn, int dropAction, int srcActions) {
        this(dtc, cursorLocn, dropAction, srcActions, false);
    }

    public DropTargetDropEvent(DropTargetContext dtc, Point cursorLocn, int dropAction, int srcActions, boolean isLocal) {
        super(dtc);
        DropTargetDragEvent.check(cursorLocn, dropAction, srcActions);
        location = cursorLocn;
        actions = srcActions;
        this.dropAction = dropAction;
        isLocalTx = isLocal;
    }

    public Point getLocation() {
        return location;
    }

    public DataFlavor[] getCurrentDataFlavors() {
        return getDropTargetContext().getCurrentDataFlavors();
    }

    public List getCurrentDataFlavorsAsList() {
        return getDropTargetContext().getCurrentDataFlavorsAsList();
    }

    public boolean isDataFlavorSupported(DataFlavor df) {
        return getDropTargetContext().isDataFlavorSupported(df);
    }

    public int getSourceActions() {
        return actions;
    }

    public int getDropAction() {
        return dropAction;
    }

    public Transferable getTransferable() {
        return getDropTargetContext().getTransferable();
    }

    public void acceptDrop(int dropAction) {
        getDropTargetContext().acceptDrop(dropAction);
    }

    public void rejectDrop() {
        getDropTargetContext().rejectDrop();
    }

    public void dropComplete(boolean success) {
        getDropTargetContext().dropComplete(success);
    }

    /** Tells if the data comes from this Java program */
    public boolean isLocalTransfer() {
        return isLocalTx;
    }
}

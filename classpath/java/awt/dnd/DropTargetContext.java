/*
 * DropTargetContext.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.dnd;

import java.awt.Component;
import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.awt.datatransfer.UnsupportedFlavorException;
import java.awt.dnd.peer.DropTargetContextPeer;
import java.io.IOException;
import java.io.Serializable;
import java.util.Arrays;
import java.util.List;

/**
 * Connects a DropTarget with the drag that is over it (the peer).
 */
public class DropTargetContext implements Serializable {
    private static final long serialVersionUID = -634158968993743371L;

    private final DropTarget dropTarget;
    private transient DropTargetContextPeer peer;

    DropTargetContext(DropTarget dt) {
        dropTarget = dt;
    }

    public DropTarget getDropTarget() {
        return dropTarget;
    }

    public Component getComponent() {
        return dropTarget.getComponent();
    }

    public synchronized void addNotify(DropTargetContextPeer dtcp) {
        peer = dtcp;
    }

    public synchronized void removeNotify() {
        peer = null;
    }

    synchronized DropTargetContextPeer peer() {
        return peer;
    }

    /** The peer, which is only there during a drag */
    private DropTargetContextPeer current() {
        DropTargetContextPeer p = peer();
        if(p == null) throw new InvalidDnDOperationException();
        return p;
    }

    protected void setTargetActions(int actions) {
        DropTargetContextPeer p = peer();
        if(p != null) p.setTargetActions(actions);
        dropTarget.actions = actions;
    }

    protected int getTargetActions() {
        DropTargetContextPeer p = peer();
        return p != null ? p.getTargetActions() : dropTarget.getDefaultActions();
    }

    public void dropComplete(boolean success) throws InvalidDnDOperationException {
        DropTargetContextPeer p = peer();
        if(p != null) p.dropComplete(success);
    }

    protected void acceptDrag(int dragOperation) {
        DropTargetContextPeer p = peer();
        if(p != null) p.acceptDrag(dragOperation);
    }

    protected void rejectDrag() {
        DropTargetContextPeer p = peer();
        if(p != null) p.rejectDrag();
    }

    protected void acceptDrop(int dropOperation) {
        DropTargetContextPeer p = peer();
        if(p != null) p.acceptDrop(dropOperation);
    }

    protected void rejectDrop() {
        DropTargetContextPeer p = peer();
        if(p != null) p.rejectDrop();
    }

    protected DataFlavor[] getCurrentDataFlavors() {
        DropTargetContextPeer p = peer();
        return p != null ? p.getTransferDataFlavors() : new DataFlavor[0];
    }

    protected List getCurrentDataFlavorsAsList() {
        return Arrays.asList(getCurrentDataFlavors());
    }

    protected boolean isDataFlavorSupported(DataFlavor df) {
        return getCurrentDataFlavorsAsList().contains(df);
    }

    protected Transferable getTransferable() throws InvalidDnDOperationException {
        DropTargetContextPeer p = current();
        return createTransferableProxy(p.getTransferable(), p.isTransferableJVMLocal());
    }

    protected Transferable createTransferableProxy(Transferable t, boolean local) {
        return new TransferableProxy(t, local);
    }

    protected class TransferableProxy implements Transferable {
        protected Transferable transferable;
        protected boolean isLocal;

        TransferableProxy(Transferable t, boolean local) {
            transferable = t;
            isLocal = local;
        }

        public DataFlavor[] getTransferDataFlavors() {
            return transferable.getTransferDataFlavors();
        }

        public boolean isDataFlavorSupported(DataFlavor flavor) {
            return transferable.isDataFlavorSupported(flavor);
        }

        public Object getTransferData(DataFlavor df) throws UnsupportedFlavorException, IOException {
            return transferable.getTransferData(df);
        }
    }
}

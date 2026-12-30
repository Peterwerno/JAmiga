/*
 * IntuiFileDialogPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import de.jamiga.intuition.FileRequester;
import de.jamiga.intuition.IntuitionException;
import java.awt.Dialog;
import java.awt.FileDialog;
import java.awt.peer.FileDialogPeer;
import java.io.File;
import java.io.FilenameFilter;

/**
 * A java.awt.FileDialog: the file requester of the system (asl.library).
 * The requester blocks the process that opens it, so each one gets its own;
 * meanwhile show() waits like that of any modal dialog, and the windows of
 * the program are still drawn.
 */
public class IntuiFileDialogPeer extends IntuiDialogPeer implements FileDialogPeer {
    /** The requester on the screen, null: none */
    private Requester open;

    public IntuiFileDialogPeer(FileDialog target) {
        super(target);
    }

    public void setVisible(boolean visible) {
        this.visible = visible;
        Requester old;
        synchronized(this) {
            if(visible) {
                if(open != null) return;
                setModal(true);
                open = new Requester((FileDialog)component);
                open.start();
                return;
            }
            setModal(false);
            old = open;
            open = null;
        }
        if(old == null) return;
        old.abort();
        java.awt.Window owner = ((Dialog)component).getOwner();
        if(owner != null && owner.getPeer() instanceof IntuiWindowPeer) ((IntuiWindowPeer)owner.getPeer()).activate();
    }

    // These are asked for when the requester opens
    public void setFile(String file) {}
    public void setDirectory(String dir) {}
    public void setFilenameFilter(FilenameFilter ff) {}

    /** Shows the requester and passes on the result */
    private class Requester extends Thread {
        private final FileDialog dialog;
        private final FileRequester req;

        Requester(FileDialog dialog) {
            super("File requester");
            this.dialog = dialog;
            String dir = dialog.getDirectory(), file = dialog.getFile();
            if(dir == null || dir.length() == 0) dir = System.getProperty("user.dir");
            final FilenameFilter filter = dialog.getFilenameFilter();
            java.awt.Window owner = dialog.getOwner();
            boolean save = dialog.getMode() == FileDialog.SAVE;
            String title = dialog.getTitle();
            if(title == null || title.length() == 0) title = de.jamiga.io.Words.get(save ? "Save" : "Load");
            req = new FileRequester(title, dir, file == null ? "" : file, save, filter != null,
                                    owner == null ? 20 : owner.getX() + 20, owner == null ? 12 : owner.getY() + 12) {
                protected boolean accept(String drawer, String name) {
                    return filter.accept(new File(drawer), name);
                }
            };
        }

        void abort() {
            req.abort();
        }

        public void run() {
            String dir = null, file = null;
            try {
                if(req.request()) {
                    dir = req.getDrawer();
                    file = req.getFile();
                }
            }
            catch(IntuitionException e) {
                System.out.println("JAmiga: " + e.getMessage());
            }
            synchronized(IntuiFileDialogPeer.this) {
                // closed by the program in the meantime
                if(open != this) return;
            }
            if(file == null || file.length() == 0) dialog.setFile(null);
            else {
                if(dir == null || dir.length() == 0) dir = System.getProperty("user.dir");
                // Programs join both parts without a separator
                if(!dir.endsWith(":") && !dir.endsWith("/")) dir += "/";
                dialog.setDirectory(dir);
                dialog.setFile(file);
            }
            dialog.setVisible(false);       // show() returns
        }
    }
}

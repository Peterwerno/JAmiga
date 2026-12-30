/*
 * FileRequest.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import java.io.File;
import java.io.FilenameFilter;
import javax.swing.JFileChooser;
import javax.swing.UIManager;
import javax.swing.filechooser.FileFilter;

/**
 * Shows the file requester of the system for a JFileChooser. It is there at
 * once, while the Swing one is made of dozens of components.
 */
public class FileRequest extends FileFilter {
    /** Answer of show(): the requester cannot do that, take the Swing one */
    public static final int NOT_POSSIBLE = -2;

    /**
     * Lets the user choose a file
     *
     * @param c (JFileChooser) says what to choose, and gets the answer
     * @param parent (Component) belongs to the window of the program, or null
     * @param title (String) the title, null: the usual one
     * @param save (boolean) true for a file to be written
     * @return JFileChooser.APPROVE_OPTION, CANCEL_OPTION or NOT_POSSIBLE
     */
    public static int show(final JFileChooser c, Component parent, String title, boolean save) {
        // Programs that add something to the Swing one want to see that
        if(c.getClass() != JFileChooser.class || c.getAccessory() != null || c.getFileView() != null ||
           c.isMultiSelectionEnabled() || c.getFileSelectionMode() != JFileChooser.FILES_ONLY ||
           c.getChoosableFileFilters().length > 2 || !(UIManager.getLookAndFeel() instanceof AmigaLookAndFeel))
            return NOT_POSSIBLE;
        while(parent != null && !(parent instanceof Frame)) parent = parent.getParent();
        Frame owner = parent == null ? new Frame() : (Frame)parent;
        FileDialog d = new FileDialog(owner, title, save ? FileDialog.SAVE : FileDialog.LOAD);
        File dir = c.getCurrentDirectory(), file = c.getSelectedFile();
        if(file != null && file.getParentFile() != null) dir = file.getParentFile();
        if(dir != null) d.setDirectory(dir.getAbsolutePath());
        if(file != null) d.setFile(file.getName());
        final FileFilter filter = c.getFileFilter();
        if(filter != null && filter != c.getAcceptAllFileFilter())
            d.setFilenameFilter(new FilenameFilter() {
                public boolean accept(File drawer, String name) {
                    return filter.accept(new File(drawer, name));
                }
            });
        d.show();
        String name = d.getFile(), drawer = d.getDirectory();
        d.dispose();
        if(name == null) return JFileChooser.CANCEL_OPTION;
        File chosen = new File(drawer, name);
        c.setCurrentDirectory(chosen.getParentFile());
        c.setSelectedFile(chosen);
        return JFileChooser.APPROVE_OPTION;
    }

    // As a filter: all files, without making the parts of the Swing chooser

    public boolean accept(File f) {
        return true;
    }

    public String getDescription() {
        String s = UIManager.getString("FileChooser.acceptAllFileFilterText");
        return s == null ? de.jamiga.io.Words.get("All Files") : s;
    }
}

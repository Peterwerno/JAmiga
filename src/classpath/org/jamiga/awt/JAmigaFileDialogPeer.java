/*
 * JAmigaFileDialogPeer.java
 *
 * Created on 12. Januar 2004, 22:19
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;
import java.io.FilenameFilter;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaFileDialogPeer extends JAmigaDialogPeer implements FileDialogPeer {
    
    /** Creates a new instance of JAmigaFileDialogPeer */
    public JAmigaFileDialogPeer(FileDialog target) {
        super(target);
    }
    
    public void setDirectory(String dir) {
        System.out.println("In JAmigaFileDialogPeer::setDirectory(\"" + dir + "\")");
    }
    
    public void setFile(String file) {
        System.out.println("In JAmigaFileDialogPeer::setFile(\"" + file + "\")");
    }
    
    public void setFilenameFilter(FilenameFilter filter) {
        System.out.println("In JAmigaFileDialogPeer::setFilenameFilter(filter)");
    }
}

/*
 * JAmigaDialogPeer.java
 *
 * Created on 12. Januar 2004, 22:17
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaDialogPeer extends JAmigaWindowPeer implements DialogPeer {
    
    /** Creates a new instance of JAmigaDialogPeer */
    public JAmigaDialogPeer(Dialog target) {
        super(target);
    }
    
    public void setResizable(boolean resizeable) {
        System.out.println("In JAmigaDialogPeer::setResizable(" + resizeable + ")");
    }
    
    public void setTitle(String title) {
        System.out.println("In JAmigaDialogPeer::setTitle(\"" + title + "\")");
    }
}

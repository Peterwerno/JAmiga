/*
 * JAmigaPopupMenuPeer.java
 *
 * Created on 15. Januar 2004, 17:04
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaPopupMenuPeer extends JAmigaMenuPeer implements PopupMenuPeer {
    
    /** Creates a new instance of JAmigaPopupMenuPeer */
    public JAmigaPopupMenuPeer(PopupMenu target) {
        super(target);
    }
    
    public void show(Event e) {
        System.out.println("In PopupMenuPeer::show(e)");
    }
    
}

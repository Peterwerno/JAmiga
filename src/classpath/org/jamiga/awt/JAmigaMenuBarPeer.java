/*
 * JAmigaMenuBarPeer.java
 *
 * Created on 12. Januar 2004, 22:38
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaMenuBarPeer extends JAmigaMenuComponentPeer implements MenuBarPeer {
    
    /** Creates a new instance of JAmigaMenuBarPeer */
    public JAmigaMenuBarPeer(MenuBar target) {
        super(target);
    }
    
    public void addHelpMenu(Menu m) {
        System.out.println("In MenuBarPeer::addHelpMenu(m)");
    }
    
    public void addMenu(Menu m) {
        System.out.println("In MenuBarPeer::addMenu(m)");
    }
    
    public void delMenu(int index) {
        System.out.println("In MenuBarPeer::delMenu(" + index + ")");
    }
}

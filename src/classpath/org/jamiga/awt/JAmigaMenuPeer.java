/*
 * JAmigaMenuPeer.java
 *
 * Created on 12. Januar 2004, 22:37
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaMenuPeer extends JAmigaMenuItemPeer implements MenuPeer {
    
    /** Creates a new instance of JAmigaMenuPeer */
    public JAmigaMenuPeer(Menu target) {
        super(target);
    }
    
    public void addItem(MenuItem item) {
        System.out.println("In MenuPeer::addItem(item)");
    }
    
    public void addSeparator() {
        System.out.println("In MenuPeer::addSeparator()");
    }
    
    public void delItem(int index) {
        System.out.println("In MenuPeer::delItem(" + index + ")");
    }
}

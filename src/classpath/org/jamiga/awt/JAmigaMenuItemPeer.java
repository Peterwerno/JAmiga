/*
 * JAmigaMenuItemPeer.java
 *
 * Created on 12. Januar 2004, 22:09
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaMenuItemPeer extends JAmigaMenuComponentPeer implements MenuItemPeer {
    
    /** Creates a new instance of JAmigaMenuItemPeer */
    public JAmigaMenuItemPeer(MenuItem target) {
        super(target);
    }
    
    /** DEPRECATED:  Replaced by setEnabled(boolean).
     *
     */
    public void disable() {
        System.out.println("In JAmigaMenuComponentPeer::disable()");
        setEnabled(false);
    }
    
    /** DEPRECATED:  Replaced by setEnabled(boolean).
     *
     */
    public void enable() {
        System.out.println("In JAmigaMenuComponentPeer::enable()");
        setEnabled(true);
    }
    
    public void setEnabled(boolean b) {
        System.out.println("In JAmigaMenuComponentPeer::setEnabled(" + b + ")");
    }
    
    public void setLabel(String label) {
        System.out.println("In JAmigaMenuComponentPeer::setLabel(\"" + label + "\")");
    }
}

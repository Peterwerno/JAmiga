/*
 * JAmigaCheckboxMenuItemPeer.java
 *
 * Created on 12. Januar 2004, 22:12
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaCheckboxMenuItemPeer extends JAmigaMenuItemPeer implements CheckboxMenuItemPeer {
    
    /** Creates a new instance of JAmigaCheckboxMenuItemPeer */
    public JAmigaCheckboxMenuItemPeer(CheckboxMenuItem target) {
        super(target);
    }
    
    public void setState(boolean t) {
        System.out.println("In JAmigaCheckboxMenuComponentPeer::setState(" + t + ")");
    }
}

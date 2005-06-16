/*
 * IntuiMenuItemPeer.java
 *
 * Created on 26. MŠrz 2005, 22:10
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  peter
 */
public class IntuiMenuItemPeer extends IntuiMenuComponentPeer implements MenuItemPeer {
    
    /** Creates a new instance of IntuiMenuItemPeer */
    public IntuiMenuItemPeer(MenuItem target) {
        super(target);
    }
    
    public void disable() {
    }
    
    public void enable() {
    }
    
    public void setEnabled(boolean enabled) {
    }
    
    public void setLabel(String text) {
    }
    
}

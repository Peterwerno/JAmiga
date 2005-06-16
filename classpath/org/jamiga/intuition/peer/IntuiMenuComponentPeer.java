/*
 * IntuiMenuComponentPeer.java
 *
 * Created on 25. MŠrz 2005, 12:12
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * This is the base class for all menu peers
 *
 * @author  Peter Werno
 */
public class IntuiMenuComponentPeer implements MenuComponentPeer {
    MenuComponent menuComponent;
    
    /** Creates a new instance of IntuiMenuComponentPeer */
    public IntuiMenuComponentPeer(MenuComponent menuComponent) {
        this.menuComponent = menuComponent;
    }
    
    /**
     * This method disposes a menu component
     */
    public void dispose() {
    }
}

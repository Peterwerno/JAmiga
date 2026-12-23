/*
 * IntuiMenuPeer.java
 *
 * Created on 26. MŠrz 2005, 22:07
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  peter
 */
public class IntuiMenuPeer extends IntuiMenuItemPeer implements MenuPeer {
    
    /** Creates a new instance of IntuiMenuPeer */
    public IntuiMenuPeer(java.awt.Menu target) {
        super(target);
    }
    
    public void addItem(MenuItem item) {
        if(item.getPeer() == null) item.addNotify();
        rebuild();
    }
    
    public void addSeparator() {
        rebuild();
    }
    
    public void delItem(int index) {
        rebuild();
    }
}

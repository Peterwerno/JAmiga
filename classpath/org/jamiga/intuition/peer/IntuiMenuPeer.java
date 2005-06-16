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
public class IntuiMenuPeer extends IntuiMenuComponentPeer implements MenuPeer {
    
    /** Creates a new instance of IntuiMenuPeer */
    public IntuiMenuPeer(java.awt.Menu target) {
        super(target);
    }
    
    public void addItem(MenuItem item) {
    }
    
    public void addSeparator() {
    }
    
    public void delItem(int index) {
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

/*
 * JAmigaMenuComponentPeer.java
 *
 * Created on 12. Januar 2004, 22:07
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaMenuComponentPeer implements MenuComponentPeer {
    MenuComponent target;
    
    /** Creates a new instance of JAmigaMenuComponentPeer */
    public JAmigaMenuComponentPeer(MenuComponent target) {
        this.target = target;
    }
    
    public void dispose() {
        System.out.println("In MenuComponentPeer::dispose()");
    }
    
}

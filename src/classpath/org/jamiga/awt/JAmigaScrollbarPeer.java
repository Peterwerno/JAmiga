/*
 * JAmigaScrollbarPeer.java
 *
 * Created on 15. Januar 2004, 17:09
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaScrollbarPeer extends JAmigaComponentPeer implements ScrollbarPeer {
    
    /** Creates a new instance of JAmigaScrollbarPeer */
    public JAmigaScrollbarPeer(Scrollbar target) {
        super(target);
    }
    
    public void setLineIncrement(int l) {
        System.out.println("In ScrollbarPeer::setLineIncrement(" + l + ")");
    }
    
    public void setPageIncrement(int l) {
        System.out.println("In ScrollbarPeer::setPageIncrement(" + l + ")");
    }
    
    public void setValues(int value, int visible, int minimum, int maximum) {
        System.out.println("In ScrollbarPeer::setValues(" + value + "," + visible + "," + minimum + "," + maximum + ")");
    }
}

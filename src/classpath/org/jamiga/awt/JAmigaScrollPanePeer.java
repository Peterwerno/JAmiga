/*
 * JAmigaScrollPanePeer.java
 *
 * Created on 15. Januar 2004, 17:06
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaScrollPanePeer extends JAmigaContainerPeer implements ScrollPanePeer {
    
    /** Creates a new instance of JAmigaScrollPanePeer */
    public JAmigaScrollPanePeer(ScrollPane target) {
        super(target);
    }
    
    public void childResized(int w, int h) {
        System.out.println("In ScrollPanePeer::childResized(" + w + "," + h + ")");
    }
    
    public int getHScrollbarHeight() {
        System.out.println("In ScrollPanePeer::getHScrollbarHeight()");
        return 0;
    }
    
    public int getVScrollbarWidth() {
        System.out.println("In ScrollPanePeer::getVScrollbarWidth()");
        return 0;
    }
    
    public void setScrollPosition(int x, int y) {
        System.out.println("In ScrollPanePeer::setScrollPosition(" + x + "," + y + ")");
    }
    
    public void setUnitIncrement(Adjustable adj, int u) {
        System.out.println("In ScrollPanePeer::setUnitIncrement(adj, " + u + ")");
    }
    
    public void setValue(Adjustable adj, int v) {
        System.out.println("In ScrollPanePeer::setValue(adj," + v + ")");
    }
    
}

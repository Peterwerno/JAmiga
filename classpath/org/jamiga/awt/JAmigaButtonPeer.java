/*
 * JAmigaButtonPeer.java
 *
 * Created on 12. Januar 2004, 21:57
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaButtonPeer extends JAmigaComponentPeer implements ButtonPeer {
    /** Creates a new instance of JAmigaButtonPeer */
    public JAmigaButtonPeer(Button target) {
        super(target);
    }
    
    public void setLabel(String label) {
        System.out.println("In ButtonPeer::setLabel(\"" + label + "\")");
    }
    
    public Dimension getPreferredSize() {
        System.out.println("In JAmigaButtonPeer::getPreferredSize()");
        return new java.awt.Dimension(80, 30);
    }
}

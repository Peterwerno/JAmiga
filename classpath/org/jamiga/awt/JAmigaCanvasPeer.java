/*
 * JAmigaCanvasPeer.java
 *
 * Created on 12. Januar 2004, 22:01
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaCanvasPeer extends JAmigaComponentPeer implements CanvasPeer {
    
    /** Creates a new instance of JAmigaCanvasPeer */
    public JAmigaCanvasPeer(Canvas target) {
        super(target);
    }
    
}

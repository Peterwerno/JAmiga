/*
 * JAmigaPanelPeer.java
 *
 * Created on 15. Januar 2004, 17:02
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaPanelPeer extends JAmigaContainerPeer implements PanelPeer {
    
    /** Creates a new instance of JAmigaPanelPeer */
    public JAmigaPanelPeer(Panel target) {
        super(target);
    }
    
}

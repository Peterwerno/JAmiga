/*
 * JAmigaLabelPeer.java
 *
 * Created on 12. Januar 2004, 22:29
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaLabelPeer extends JAmigaComponentPeer implements LabelPeer {
    
    /** Creates a new instance of JAmigaLabelPeer */
    public JAmigaLabelPeer(Label target) {
        super(target);
    }
    
    public void setAlignment(int alignment) {
        System.out.println("In LabelPeer::setAlignment(" + alignment + ")");
    }
    
    public void setText(String label) {
        System.out.println("In LabelPeer::setText(\"" + label + "\")");
    }
}

/*
 * JAmigaCheckboxPeer.java
 *
 * Created on 12. Januar 2004, 22:03
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaCheckboxPeer extends JAmigaComponentPeer implements CheckboxPeer {
    
    /** Creates a new instance of JAmigaCheckboxPeer */
    public JAmigaCheckboxPeer(Checkbox target) {
        super(target);
    }
    
    public void setCheckboxGroup(CheckboxGroup g) {
        System.out.println("In CheckboxPeer::setCheckboxGroup(g)");
    }
    
    public void setLabel(String label) {
        System.out.println("In CheckboxPeer::setLabel(\"" + label + "\")");
    }
    
    public void setState(boolean state) {
        System.out.println("In CheckboxPeer::setState(" + state + ")");
    }
}

/*
 * JAmigaContainerPeer.java
 *
 * Created on 12. Januar 2004, 21:18
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaContainerPeer extends JAmigaComponentPeer implements ContainerPeer {
    /** Creates a new instance of JAmigaContainerPeer */
    public JAmigaContainerPeer(Container target) {
        super(target);
    }
    
    public void beginLayout() {
        System.out.println("In ContainerPeer::beginLayout()");
    }
    
    public void beginValidate() {
        System.out.println("In ContainerPeer::veginValidate()");
    }
    
    public void endLayout() {
        System.out.println("In ContainerPeer::endLayout()");
    }
    
    public void endValidate() {
        System.out.println("In ContainerPeer::endValidate()");
    }
    
    public Insets getInsets() {
        System.out.println("In ContainerPeer::getInsets()");
        return null;
    }
    
    /** DEPRECATED:  Replaced by getInsets().
     *
     */
    public Insets insets() {
        return getInsets();
    }
    
    public boolean isPaintPending() {
        System.out.println("In ContainerPeer::isPaintPending()");
        return false;
    }
}

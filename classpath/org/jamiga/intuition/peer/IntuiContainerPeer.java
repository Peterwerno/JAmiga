/*
 * IntuiContainerPeer.java
 *
 * Created on 5. MŠrz 2005, 10:45
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.peer.*;

/**
 * This class implements a general container
 *
 * @author  peter
 */
public class IntuiContainerPeer extends IntuiComponentPeer implements ContainerPeer {
    
    /** Creates a new instance of IntuiContainerPeer */
    public IntuiContainerPeer(Container component) {
        super(component);
        System.out.println("ContainerPeer.<init>");
    }
    
    public void beginLayout() {
        System.out.println("ContainerPeer.beginLayout");
        // COME BACK !!!!
    }
    
    public void beginValidate() {
        System.out.println("ContainerPeer.beginValidate");
        // COME BACK !!!!
    }
    
    public void endLayout() {
        System.out.println("ContainerPeer.endLayout");
        // COME BACK !!!!
    }
    
    public void endValidate() {
        System.out.println("ContainerPeer.endValidate");
        // COME BACK !!!!
    }
    
    /**
     * Returns the insets for this object.
     * By default, there are no insets
     *
     * @return the insets
     */
    public Insets getInsets() {
        System.out.println("ContainerPeer.getInsets");
        return new Insets(0, 0, 0, 0);
    }
    
    /**
     * Returns the insets of the container (e.g. frames, title bar, etc.)
     *
     * @return the insets (Insets)
     */
    public Insets insets() {
        System.out.println("ContainerPeer.insets");
        return getInsets();
    }
    
    public boolean isPaintPending() {
        System.out.println("ContainerPeer.isPaintPending");
        return false;   // COME BACK !!!!
    }
    
}

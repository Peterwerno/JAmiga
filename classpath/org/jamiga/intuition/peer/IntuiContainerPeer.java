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
    }
    
    public void beginLayout() {
        // COME BACK !!!!
    }
    
    public void beginValidate() {
        // COME BACK !!!!
    }
    
    public void endLayout() {
        // COME BACK !!!!
    }
    
    public void endValidate() {
        // COME BACK !!!!
    }
    
    /**
     * Returns the insets for this object.
     * By default, there are no insets
     *
     * @return the insets
     */
    public Insets getInsets() {
        return new Insets(0, 0, 0, 0);
    }
    
    /**
     * Returns the insets of the container (e.g. frames, title bar, etc.)
     *
     * @return the insets (Insets)
     */
    public Insets insets() {
        return getInsets();
    }
    
    public boolean isPaintPending() {
        return false;   // COME BACK !!!!
    }
    
}

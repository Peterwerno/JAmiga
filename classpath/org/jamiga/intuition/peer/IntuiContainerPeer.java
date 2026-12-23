/*
 * IntuiContainerPeer.java
 *
 * Created on 5. MŠrz 2005, 10:45
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.event.ContainerEvent;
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
        if(!childAdded) return;
        childAdded = false;
        repaintAll();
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
    
    /** The background, when the program chose a colour for it */
    protected void drawPeer(IntuiWindowGfx g) {
        if(component.isBackgroundSet()) g.clearRect(0, 0, component.getWidth(), component.getHeight());
    }
    
    /**
     * A component that is removed leaves its picture behind
     */
    public void handleEvent(AWTEvent e) {
        super.handleEvent(e);
        if(e.getID() == ContainerEvent.COMPONENT_REMOVED) repaintAll();
    }
    
    /** Set when a new component got its peer: draw it after the layout */
    boolean childAdded = false;
}

/*
 * IntuiMenuComponentPeer.java
 *
 * Created on 25. MŠrz 2005, 12:12
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * This is the base class for all menu peers
 *
 * @author  Peter Werno
 */
public class IntuiMenuComponentPeer implements MenuComponentPeer {
    MenuComponent menuComponent;
    
    /** Creates a new instance of IntuiMenuComponentPeer */
    public IntuiMenuComponentPeer(MenuComponent menuComponent) {
        this.menuComponent = menuComponent;
    }
    
    /**
     * This method disposes a menu component
     */
    public void dispose() {
    }
    
    /**
     * Finds the peer of the frame that shows this part of a menu
     *
     * @return the peer, null when the menu is not in a frame
     */
    protected IntuiFramePeer frame() {
        Object c = menuComponent;
        while(c instanceof MenuComponent && !(c instanceof MenuBar)) c = ((MenuComponent)c).getParent();
        if(!(c instanceof MenuBar)) return null;
        MenuComponentPeer p = ((MenuBar)c).getPeer();
        return p instanceof IntuiMenuBarPeer ? ((IntuiMenuBarPeer)p).framePeer : null;
    }
    
    /** The menu has other parts or labels now */
    protected void rebuild() {
        IntuiFramePeer frame = frame();
        if(frame != null) frame.menuChanged();
    }
}

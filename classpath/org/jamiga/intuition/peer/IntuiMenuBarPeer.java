/*
 * IntuiMenuBarPeer.java
 *
 * Created on 25. MŠrz 2005, 12:04
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * This is the peer class for a window's menu bar.
 *
 * @author  Peter Werno
 */
public class IntuiMenuBarPeer extends IntuiMenuComponentPeer implements MenuBarPeer {
    /** The frame that shows this menu bar, set by IntuiFramePeer */
    IntuiFramePeer framePeer;
    
    /** Creates a new instance of IntuiMenuBarPeer */
    public IntuiMenuBarPeer(java.awt.MenuBar menuBar) {
        super(menuBar);
    }
    
    /**
     * This method adds a "Help" Menu to the menu
     *
     * @param menu (Menu) the help menu
     */
    public void addHelpMenu(java.awt.Menu menu) {
        rebuild();
    }
    
    public void addMenu(java.awt.Menu menu) {
        rebuild();
    }
    
    /**
     * This method deletes a menu again
     *
     * @param index (int) the menu index
     */
    public void delMenu(int index) {
        rebuild();
    }
}

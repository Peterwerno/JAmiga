/*
 * IntuiMenuItemPeer.java
 *
 * Created on 26. MŠrz 2005, 22:10
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.peer.*;

/**
 * The menu strip of a window is built by IntuiFramePeer from the AWT
 * menus. The peers of its parts only pass on changes.
 *
 * @author  peter
 */
public class IntuiMenuItemPeer extends IntuiMenuComponentPeer implements MenuItemPeer {
    
    /** Creates a new instance of IntuiMenuItemPeer */
    public IntuiMenuItemPeer(MenuItem target) {
        super(target);
    }
    
    public void disable() {
        update();
    }
    
    public void enable() {
        update();
    }
    
    public void setEnabled(boolean enabled) {
        update();
    }
    
    public void setLabel(String text) {
        rebuild();
    }
    
    /** Shows a changed state (enabled, checked) in the menu on the screen */
    protected void update() {
        IntuiFramePeer frame = frame();
        if(frame != null) frame.updateMenuItem((MenuItem)menuComponent);
    }
    
    /**
     * The user chose the item (called by the window's listener)
     *
     * @param modifiers (int) shift, control, ...
     */
    protected void picked(int modifiers) {
        MenuItem item = (MenuItem)menuComponent;
        IntuiToolkit.systemEventQueue.postEvent(new ActionEvent(item, ActionEvent.ACTION_PERFORMED, item.getActionCommand(), modifiers));
    }
}

/*
 * JAmigaFramePeer.java
 *
 * Created on 12. Januar 2004, 21:22
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaFramePeer extends JAmigaWindowPeer implements FramePeer {
    /** Creates a new instance of JAmigaFramePeer */
    public JAmigaFramePeer(Frame target) {
        super(target);
    }
    
    public int getState() {
        System.out.println("FramePeer::getState() called");
        return 0;
    }
    
    public void setIconImage(Image im) {
        System.out.println("FramePeer::setIconImage(im) called");
    }
    
    public void setMaximizedBounds(Rectangle bounds) {
        System.out.println("FramePeer::setMaximizedBounds(bounds) called");
    }
    
    public void setMenuBar(MenuBar mb) {
        System.out.println("FramePeer::setMenuBar(mb) called");
    }
    
    public void setResizable(boolean resizeable) {
        System.out.println("FramePeer::setResizable(resizable) called");
    }
    
    public void setState(int state) {
        System.out.println("FramePeer::setState(state) called");
    }
    
    public void setTitle(String title) {
        System.out.println("FramePeer::setTitle(\"" + title + "\") called");
    }
}

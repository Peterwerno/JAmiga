/*
 * JAmigaWindowPeer.java
 *
 * Created on 12. Januar 2004, 21:20
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaWindowPeer extends JAmigaContainerPeer implements WindowPeer {
    Graphics g;    

    /** Creates a new instance of JAmigaWindowPeer */
    public JAmigaWindowPeer(Window target) {
        super(target);
	g = new JAmigaWindowGraphics(this);
    }

    public Graphics getGraphics() {
        return g;
    }

    public void repaint(long tm, int x, int y, int width, int height) {
        Window myWin = (Window)target;
        myWin.paint(g);
    }
    
    public Insets getInsets() {
        return new Insets(15,3,15,3);
    }
    
    public void toBack() {
        System.out.println("Window::toBack() called");
    }
    
    public void toFront() {
        System.out.println("Window::toFront() called");
    }
    
    public void dispose() {
        System.out.println("Window::dispose() called");
        JAmigaToolkit.myThread.delWindow(this);
	System.out.println("Leaving window::dispose()");
    }

    public void finalize() {
        dispose();
    }
}

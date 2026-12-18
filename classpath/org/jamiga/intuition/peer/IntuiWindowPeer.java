/*
 * IntuiWindowPeer.java
 *
 * Created on 5. MŠrz 2005, 10:48
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 *
 * @author  peter
 */
public class IntuiWindowPeer extends IntuiContainerPeer implements WindowPeer {
    /** The default window flags for "invisible" windows */
    public static final int WIN_FLAGS = org.jamiga.intuition.Window.WINDOW_FLAG_BORDERLESS |
                                        org.jamiga.intuition.Window.WINDOW_FLAG_REPORTMOUSE;
    /** The default event flags for "invisible" windows */
    public static final int WIN_EVENTS= org.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_CHANGEWINDOW |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_GADGETUP |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_VANILLAKEY;
    
    /** Stores the related intuition Window */
    protected org.jamiga.intuition.Window win;
    /** Stores an associated listener */
    WindowPortListener listener;
    /** Stores the window's menu bar */
    protected MenuBar menu;
    
    /**
     * One listener process per window.
     *
     * On the Amiga a Java thread is an exec process, and the IDCMP port of a
     * window signals the task that opened the window. So the listener opens
     * the window itself, is the only one that waits on and reads its port,
     * and closes the window again when it is stopped. Other threads (the
     * event dispatch thread, application threads) only draw into the window
     * or change its size and title; org.jamiga.intuition.Window and RastPort
     * serialize those calls with the window's monitor, so nothing is drawn
     * into a window that is being closed.
     */
    class WindowPortListener extends Thread {
        /** The window's IDCMP port (owned by this process) */
        MessagePort port;
        /** Stores the system's event queue */
        EventQueue queue;
        /** Set once the window was opened (or opening failed) */
        boolean started;
        /** Set when the window could be opened */
        boolean opened;
        /** Set by stopListener() */
        boolean stopping;
        
        /**
         * Creates the listener, starts its process and waits until the
         * window is open.
         *
         * @param queue (EventQueue) the system event queue
         */
        public WindowPortListener(EventQueue queue) {
            super("Intuition window listener");
            this.queue = queue;
            synchronized(this) {
                this.start();
                while(!started) {
                    try {
                        this.wait();
                    }
                    catch (InterruptedException ie) {}
                }
            }
        }
        
        /**
         * the main running routine
         */
        public void run() {
            try {
                win.open();
                this.port = win.getMessagePort();
                opened = true;
            }
            catch (Exception e) {
                System.out.println("JAmiga: cannot open window: " + e);
            }
            synchronized(this) {
                started = true;
                this.notifyAll();
            }
            if(!opened) return;
            
            while(!stopping) {
                try {
                    port.waitPort();
                }
                catch (Exception e) {
                    // Only stopListener() and the VM's exit interrupt this
                    // process: both mean "close the window and end".
                    // (Looping on at exit kept System.exit() waiting forever.)
                    break;
                }
                
                // One signal can stand for several messages: read them all
                IntuiMessage msg;
                while(!stopping) {
                    try {
                        msg = (IntuiMessage)port.getMsg();
                    }
                    catch (Exception e) {
                        break;
                    }
                    if(msg == null) break;
                    
                    int type = msg.getMessageType();
                    int code = msg.getCode();
                    
                    // Reply first, the event is handled by the dispatch thread
                    try {
                        msg.reply();
                    }
                    catch (Exception e) {}
                    
                    try {
                        handleMessage(type, code);
                    }
                    catch (Exception e) {
                        System.out.println("JAmiga: window event failed: " + e);
                    }
                }
            }
            
            // Drop pending messages and close the window in this process,
            // which owns the port and its signal
            try {
                IntuiMessage msg;
                while((msg = (IntuiMessage)port.getMsg()) != null) msg.reply();
            }
            catch (Exception e) {}
            try {
                win.close();
            }
            catch (Exception e) {}
        }
        
        /**
         * Turns an IDCMP message into AWT events
         *
         * @param type (int) the IDCMP class
         * @param code (int) the IDCMP code
         */
        void handleMessage(int type, int code) {
            if((type & org.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW) != 0) {
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_ACTIVATED));
            }
            
            if((type & org.jamiga.intuition.Window.WINDOW_EVENT_CLOSE) != 0) {
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_CLOSING));
            }
            
            if((type & org.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW) != 0) {
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_DEACTIVATED));
            }
            
            if((type & org.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK) != 0) {
                // A menu number holds title (5 bits) and item (6 bits)
                int menuID = (code & 0x07E0) >> 5;
                int titleID= code & 0x001F;
                
                if((code & 0xFFFF) != 0xFFFF && titleID != 0x1F && menuID != 0x3F && menu != null) {
                    java.awt.Menu clkMenu = menu.getMenu(titleID);
                    java.awt.MenuItem clkItem = clkMenu.getItem(menuID);
                    queue.postEvent(new ActionEvent(clkItem, ActionEvent.ACTION_PERFORMED, clkItem.getActionCommand()));
                }
            }
            
            if((type & org.jamiga.intuition.Window.WINDOW_EVENT_NEWSIZE) != 0) {
                win.updateCoordinates();
                queue.postEvent(new ComponentEvent(component, ComponentEvent.COMPONENT_RESIZED));
            }
            
            if((type & org.jamiga.intuition.Window.WINDOW_EVENT_VANILLAKEY) != 0) {
                queue.postEvent(new KeyEvent(component, KeyEvent.KEY_TYPED, System.currentTimeMillis(), 0, KeyEvent.VK_UNDEFINED, (char)code));
            }
        }
        
        /**
         * Stops the listener: it closes the window in its own process and
         * ends. Waits for that unless called from the listener itself.
         */
        public void stopListener() {
            stopping = true;
            this.interrupt();
            if(Thread.currentThread() != this) {
                try {
                    this.join();
                }
                catch (InterruptedException ie) {}
            }
        }
    }
    
    /** Creates a new instance of IntuiWindowPeer */
    public IntuiWindowPeer(java.awt.Window component) {
        super(component);
        System.out.println("WindowPeer.<init>");
    }
    
    /**
     * Hands through the "setVisible" call when coming from a frame
     *
     * @param visible (boolean)
     */
    protected void setVisibleContainer(boolean visible) {
        super.setVisible(visible);
    }
    
    /**
     * This method actually creates the underlying window object.
     * It should be overwritten by subclassers that wish to prepare
     * a different-looking window
     *
     * @return the window object
     */
    protected org.jamiga.intuition.Window createWindow() {
        return new org.jamiga.intuition.Window("", x, y, width, height, Screen.workbenchScreen, WIN_FLAGS, WIN_EVENTS);
    }
    
    /**
     * Shows or hides a window
     *
     * @param visible (boolean)
     */
    public void setVisible(boolean visible) {
        super.setVisible(visible);
        if(visible) {
            if(win == null) win = createWindow();
            if(listener == null) {
                WindowPortListener l = new WindowPortListener(IntuiToolkit.getDefaultToolkit().getSystemEventQueue());
                if(l.opened) listener = l;
            }
        }
        else {
            if(listener != null) {
                listener.stopListener();
                listener = null;
            }
        }
    }
    
    /**
     * Changes the size of the window
     *
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     */
    public void setBounds(int x, int y, int width, int height) {
        System.out.println("WindowPeer.setBounds");
        super.setBounds(x, y, width, height);
        if(win != null) {
            win.setX(x);
            win.setY(y);
            win.setWidth(width);
            win.setHeight(height);
        }
    }
    
    /**
     * Overwrites the dispose method, in case the window gets removed by GC
     */
    public void dispose() {
        setVisible(false);
    }
    
    /**
     * Sends a window to the back (behind other windows)
     */
    public void toBack() {
        System.out.println("WindowPeer.toBack");
        try {
            if(win != null) win.toBack();
        }
        catch (IntuitionException ie) {}
    }
    
    /**
     * Sends a window to the front
     */
    public void toFront() {
        System.out.println("WindowPeer.toFront");
        try {
            if(win != null) win.toFront();
        }
        catch (Exception ie) {}
        System.out.println("WindowPeer.toFront -> done");
    }
    
    /**
     * Returns a window's Graphics object
     *
     * @return the graphics object for the window
     */
    public Graphics getGraphics() {
        // A new object each time: after the window was closed and opened
        // again, it has a new RastPort
        if(this.win == null) return null;
        return new IntuiWindowGfx(this.win);
    }
}

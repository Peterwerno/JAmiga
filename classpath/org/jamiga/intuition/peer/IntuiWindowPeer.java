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
    /** Caches a Graphics object for this window */
    Graphics graphics;
    /** Stores an associated listener */
    WindowPortListener listener;
    /** Stores the window's menu bar */
    protected MenuBar menu;
    
    /**
     * This inner class implements a thread that listens for events from the
     * related window. It will transform them to awt events and
     * forwards them to the event queue
     */
    class WindowPortListener extends Thread {
        /** Stores the port */
        MessagePort port;
        /** Stores the new port */
        MessagePort myPort;
        /** Stores the system's event queue */
        EventQueue queue;
        /** Stores a "running" flag */
        boolean running;
        
        /**
         * Create a new instance of WindowPortListener
         *
         * @param port (MessagePort) the port
         * @param queue (EventQueue) the system event queue
         */
        public WindowPortListener(EventQueue queue) {
            this.queue = queue;
            this.start();
            while(!running);
        }
        
        /**
         * the main running routine
         */
        public void run() {
            try {
                win.open();
                this.port = win.getMessagePort();
            }
            catch (Exception e) {
                running = true;
                return;
            }
/*            try {
                System.out.println("SUB: Create new port");
                myPort = new WindowMessagePort();
                System.out.println("SUB: Success");
                System.out.println("SUB: Assigning port to window");
                win.setMessagePort(myPort);
                System.out.println("SUB: Success");
            }
            catch (Exception e) {}*/
            running = true;
            while(running) {
                try {
//                    System.out.println("Waiting on window port");
                    port.waitPort();
                    IntuiMessage msg = (IntuiMessage)port.getMsg();
                    if(msg != null) {
//                        System.out.println("Message arrived for window!!");
                        
                        int type = msg.getMessageType();
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW) != 0) {
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_CHANGEWINDOW) != 0) {
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_CLOSE) != 0) {
                            queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_CLOSING));
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_GADGETDOWN) != 0) {
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_GADGETUP) != 0) {
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW) != 0) {
                            queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_DEACTIVATED));
                        }
                        
                        if(((type & org.jamiga.intuition.Window.WINDOW_EVENT_MENUHELP) != 0) ||
                           ((type & org.jamiga.intuition.Window.WINDOW_EVENT_MENUVERIFY) != 0) || 
                           ((type & org.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK) != 0)) {
                            int code = msg.getCode();
                            int menuID = (code & 0x07E0) >> 5;
                            int titleID= code & 0x001F;
                            
//                            if (code != 0xFFFF) {
                                System.out.println("Menu Pick: " + code + ", hex: " + Integer.toHexString(code));
                                System.out.println("menu: " + menuID + ", title: " + titleID);
                                
                                if(titleID != 0x1F) {
                                    java.awt.Menu clkMenu = menu.getMenu(titleID);
                                    
                                    if(menuID != 0x3F) {
                                        java.awt.MenuItem clkItem = clkMenu.getItem(menuID);
                                        java.awt.event.ActionEvent evt = new java.awt.event.ActionEvent(clkItem, ActionEvent.ACTION_PERFORMED, clkItem.getActionCommand(), 0);
                                        
                                        queue.postEvent(evt);
//                                        clkItem.dispatchEvent(evt);
                                    }
                                }
//                            }
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS) != 0) {
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE) != 0) {
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_NEWSIZE) != 0) {
                            queue.postEvent(new ComponentEvent(component, ComponentEvent.COMPONENT_RESIZED));
                        }
                        
                        if((type & org.jamiga.intuition.Window.WINDOW_EVENT_VANILLAKEY) != 0) {
                            queue.postEvent(new KeyEvent(component, KeyEvent.KEY_TYPED, System.currentTimeMillis(), 0, (int)msg.getCode()));
                        }
                        
                        msg.reply();
                    }
                }
                catch (Exception e) {
                    if(e instanceof InterruptedException) running = false;
                }
            }
            try {
//                win.setMessagePort(port);
                win.close();
                
                myPort.close();
            }
            catch (Exception e) {}
        }
        
        /**
         * This method can be called to stop the listener
         */
        public void stopListener() {
            if(running) {
                running = false;
                
                try {
                    byte[] stopContent = new byte[0];
//                    MessagePort replyPort = new MessagePort();
                    Message stopMessage = new Message(stopContent, null);
                    
                    port.putMsg(stopMessage);
//                    replyPort.waitPort();
                }
                catch (Exception e) {}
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
        System.out.println("WindowPeer.visible");
        super.setVisible(visible);
        if(visible) {
            if(win == null) {
                win = createWindow();
                listener = new WindowPortListener(IntuiToolkit.getDefaultToolkit().getSystemEventQueue());
            }
        }
        else {
            if(win != null) {
                if(listener != null) {
                    listener.stopListener();
                    listener = null;
                }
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
        System.out.println("Getting this window's graphics object");
        if(this.graphics == null) this.graphics = new IntuiWindowGfx(this.win);
        return this.graphics;
    }
}

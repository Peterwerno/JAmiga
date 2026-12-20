/*
 * IntuiFramePeer.java
 *
 * Created on 5. MŠrz 2005, 10:28
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  peter
 */
public class IntuiFramePeer extends IntuiWindowPeer implements FramePeer {
    public static final int WIN_FLAGS = org.jamiga.intuition.Window.WINDOW_FLAG_CLOSEGADGET |
                                        org.jamiga.intuition.Window.WINDOW_FLAG_DEPTHGADGET |
                                        org.jamiga.intuition.Window.WINDOW_FLAG_DRAGBAR |
                                        org.jamiga.intuition.Window.WINDOW_FLAG_REPORTMOUSE |
                                        // own layer inside the borders: the program cannot draw over them
                                        org.jamiga.intuition.Window.WINDOW_FLAG_GIMMEZEROZERO;
    public static final int WIN_RESIZE= org.jamiga.intuition.Window.WINDOW_FLAG_SIZEBBOTTOM |
                                        org.jamiga.intuition.Window.WINDOW_FLAG_SIZEGADGET;
    public static final int WIN_EVENTS= org.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_CHANGEWINDOW |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_CLOSE |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_GADGETUP |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_NEWSIZE |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_REFRESH |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY |
                                        org.jamiga.intuition.Window.WINDOW_EVENT_VANILLAKEY;
    /** Stores the window title */
    String title;
    /** Stores the max bounds */
    Rectangle maxBounds;
    /** Stores, if this window is resizable */
    boolean resizable = true;
    /** Stores the menu that currently is assigned to this frame */
    org.jamiga.intuition.Menu intuiMenu = null;
    
    /** Creates a new instance of IntuiFramePeer */
    public IntuiFramePeer(java.awt.Frame component) {
        super(component);
        System.out.println("FramePeer.<init>");
        this.title = component.getTitle();
        if(this.title == null) this.title = "";
        this.menu = component.getMenuBar();
        System.out.println("Created new IntuiFramePeer, title: " + this.title);
    }
    
    /**
     * Overwrites the window creation of the "WindowPeer" class
     *
     * @return the new window object
     */
    protected org.jamiga.intuition.Window createWindow() {
        return new org.jamiga.intuition.Window(title, x, y, width, height, Screen.workbenchScreen, WIN_FLAGS + (resizable?WIN_RESIZE:0), WIN_EVENTS);
    }
    
    /**
     * Shows or hides a window, takes care of maximum bounds
     *
     * @param visible (boolean)
     */
    public void setVisible(boolean visible) {
        // The window object is created on the first setVisible(true);
        // give it limits and menu before the listener opens it
        if(visible && win == null) {
            win = createWindow();
            if(maxBounds != null) setMaximizedBounds(maxBounds);
            if(this.menu != null) drawMenuBar(this.menu);
        }
        super.setVisible(visible);
    }
    
    /**
     * Returns the window state (???)
     *
     * @return the state (int)
     */
    public int getState() {
        System.out.println("FramePeer.getState");
        return 0;   // COME BACK !!!!
    }
    
    public void setIconImage(Image image) {
        System.out.println("FramePeer.setIconImage");
        // COME BACK !!!!
    }
    
    /**
     * Sets the max size of the window
     *
     * @param r (Rectangle)
     */
    public void setMaximizedBounds(Rectangle r) {
        System.out.println("FramePeer.setMaximizedBounds");
        this.maxBounds = r;
        if(win != null) {
            win.setMaxWidth((int)r.getWidth());
            win.setMaxHeight((int)r.getHeight());
        }
    }
    
    /**
     * Adds a menu to a window after making sure the window is open and the
     * menu exists :)
     *
     * @param MenuBar
     */
    protected synchronized void drawMenuBar(MenuBar mb) {
        if(this.intuiMenu != null) removeMenuBar();
        
        int menuCount = mb.getMenuCount();
        org.jamiga.intuition.Menu intuiMenu = new org.jamiga.intuition.Menu();
        System.out.println("Menu Count: " + menuCount);
        for(int i=0; i<menuCount; i++) {
            java.awt.Menu currMenu = mb.getMenu(i);
            System.out.println("menu #" + i + "is: " + currMenu.getLabel());
            org.jamiga.intuition.MenuItem intuiItem = new org.jamiga.intuition.MenuItem(currMenu.getLabel(), "", 0, 0);
            System.out.println("menu #" + i + " is: " + currMenu.getLabel());
            for(int j=0; j<currMenu.getItemCount(); j++) {
                java.awt.MenuItem currItem = currMenu.getItem(j);
                intuiItem.addMenuItem(new org.jamiga.intuition.MenuItem(currItem.getLabel(), "", 0, 0));
            }
            
            intuiMenu.addMenuItem(intuiItem);
        }
        
        this.intuiMenu = intuiMenu;
        if(this.win != null) this.win.setMenu(intuiMenu);
    }
    
    /**
     * This method removes a menubar from a menu again
     */
    protected synchronized void removeMenuBar() {
        this.intuiMenu = null;
        if(this.win != null) this.win.setMenu(null);
    }
    
    /**
     * Adds a menubar to the window
     *
     * @param mb (MenuBar)
     */
    public void setMenuBar(MenuBar mb) {
        System.out.println("FramePeer.setMenuBar");
        this.menu = mb;
        if(win != null) {
            if(mb != null)
                drawMenuBar(mb);
            else
                removeMenuBar();
        }
    }
    
    /**
     * Sets a flag, if the window is resizable or not
     *
     * @param resizable (boolean)
     */
    public void setResizable(boolean resizable) {
        System.out.println("FramePeer.setResizable");
        this.resizable = resizable;
        if(win != null) {
            // COME BACK !!!!
        }
    }
    
    public void setState(int state) {
        System.out.println("FramePeer.setState");
        // COME BACK !!!!
    }
    
    /**
     * Changes the window's title
     *
     * @param title (String) the new title
     */
    public void setTitle(String title) {
        System.out.println("FramePeer.setTitle");
        this.title = title;
        if(this.title == null) this.title = "";
        
        if(win != null) {
            win.setTitle(title);
        }
    }

    /**
     * The window borders and title bar: the Graphics origin is the top
     * left corner of the window, as in AWT. Before the window is open
     * the usual sizes of the Workbench screen's font are assumed.
     *
     * @return the insets (Insets)
     */
    public Insets getInsets() {
        if(win != null && win.getTopBorderWidth() > 0)
            return new Insets(win.getTopBorderWidth(), win.getLeftBorderWidth(), win.getBottomBorderWidth(), win.getRightBorderWidth());
        return assumedInsets();
    }

    /**
     * The insets assumed before the window is open (the real ones depend
     * on the screen font and the size gadget); the window is corrected to
     * them when it opens
     */
    protected Insets assumedInsets() {
        return new Insets(11, 4, resizable ? 10 : 2, 4);
    }
}

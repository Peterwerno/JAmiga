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
                                        // a new window gets the keys, as in other AWTs
                                        org.jamiga.intuition.Window.WINDOW_FLAG_ACTIVATE |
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
        this(component, component.getTitle(), component.isResizable());
        this.menu = component.getMenuBar();
    }
    
    /** For windows with a frame in general (IntuiDialogPeer) */
    protected IntuiFramePeer(java.awt.Window component, String title, boolean resizable) {
        super(component);
        this.title = title == null ? "" : title;
        this.resizable = resizable;
    }
    
    /**
     * Overwrites the window creation of the "WindowPeer" class
     *
     * @return the new window object
     */
    protected org.jamiga.intuition.Window createWindow() {
        int flags = WIN_FLAGS | (resizable ? WIN_RESIZE : 0);
        // Without a menu the right mouse button belongs to the program
        // (MouseEvent with BUTTON3_MASK) instead of showing an empty menu
        // bar; a menu added later clears the flag again (nativeShowMenu)
        if(this.menu == null) flags |= org.jamiga.intuition.Window.WINDOW_FLAG_RMBTRAP;
        return new org.jamiga.intuition.Window(title, x, y, width, height, Screen.workbenchScreen, flags, WIN_EVENTS);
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
        }
        if(visible && listener == null && this.menu != null) drawMenuBar(this.menu);
        super.setVisible(visible);
    }
    
    /**
     * Intuition has no icons for windows: it is always the normal one
     *
     * @return the state (int)
     */
    public int getState() {
        return java.awt.Frame.NORMAL;
    }
    
    public void setIconImage(Image image) {
        // windows have none
    }
    
    /**
     * Sets the max size of the window
     *
     * @param r (Rectangle)
     */
    public void setMaximizedBounds(Rectangle r) {
        this.maxBounds = r;
        if(win != null) limits();
    }
    
    /**
     * Tells Intuition how large the user can make the window. The size
     * gadget of an open window stays: without resizable it does nothing.
     */
    private void limits() {
        if(!resizable) {
            win.setMinWidth(width);
            win.setMinHeight(height);
            win.setMaxWidth(width);
            win.setMaxHeight(height);
            return;
        }
        win.setMinWidth(org.jamiga.intuition.Window.WIN_MINWIDTH);
        win.setMinHeight(org.jamiga.intuition.Window.WIN_MINHEIGHT);
        win.setMaxWidth(maxBounds != null ? maxBounds.width : Screen.workbenchScreen.getWidth());
        win.setMaxHeight(maxBounds != null ? maxBounds.height : Screen.workbenchScreen.getHeight());
    }
    
    /**
     * Adds a menu to a window after making sure the window is open and the
     * menu exists :)
     *
     * @param MenuBar
     */
    protected synchronized void drawMenuBar(MenuBar mb) {
        if(this.intuiMenu != null) removeMenuBar();
        
        if(mb.getPeer() instanceof IntuiMenuBarPeer) ((IntuiMenuBarPeer)mb.getPeer()).framePeer = this;
        
        org.jamiga.intuition.Menu intuiMenu = new org.jamiga.intuition.Menu();
        for(int i = 0; i < mb.getMenuCount(); i++) intuiMenu.addMenuItem(convert(mb.getMenu(i), 0));
        
        this.intuiMenu = intuiMenu;
        if(this.win != null) this.win.setMenu(intuiMenu);
        checkRightButton();
    }
    
    /**
     * Makes an Intuition menu item from an AWT one, with everything in it
     *
     * @param item (MenuItem)
     * @param level (int) 0: title, 1: item, 2: sub-item
     */
    private static org.jamiga.intuition.MenuItem convert(java.awt.MenuItem item, int level) {
        int flags = 0;
        if(!item.isEnabled()) flags = level == 0 ? org.jamiga.intuition.MenuItem.FLAG_TITLE_DISABLED : org.jamiga.intuition.MenuItem.FLAG_DISABLED;
        if(item instanceof CheckboxMenuItem && level > 0) {
            flags |= org.jamiga.intuition.MenuItem.FLAG_CHECKIT | org.jamiga.intuition.MenuItem.FLAG_MENUTOGGLE;
            if(((CheckboxMenuItem)item).getState()) flags |= org.jamiga.intuition.MenuItem.FLAG_CHECKED;
        }
        // Shortcuts are the right Amiga key and the letter
        String key = "";
        MenuShortcut sc = item.getShortcut();
        if(sc != null && sc.getKey() > 32 && sc.getKey() < 127) key = String.valueOf((char)sc.getKey());
        
        org.jamiga.intuition.MenuItem result = new org.jamiga.intuition.MenuItem(item.getLabel(), key, flags, 0);
        if(item instanceof java.awt.Menu && level < 2) {
            java.awt.Menu m = (java.awt.Menu)item;
            for(int i = 0; i < m.getItemCount(); i++) result.addMenuItem(convert(m.getItem(i), level + 1));
        }
        return result;
    }
    
    /** The menu is going to be built again (see menuChanged) */
    private boolean menuPending = false;
    
    /**
     * A part of the menu bar was added, removed or got another label. The
     * menu is built again by the event thread, once for all the changes a
     * program makes in a row.
     */
    void menuChanged() {
        synchronized(this) {
            if(menuPending || listener == null) return;
            menuPending = true;
        }
        IntuiToolkit.systemEventQueue.postEvent(new java.awt.event.InvocationEvent(component, new Runnable() {
            public void run() {
                synchronized(IntuiFramePeer.this) {
                    menuPending = false;
                    if(menu != null && listener != null) drawMenuBar(menu);
                }
            }
        }));
    }
    
    /**
     * An item was enabled, disabled or got another check mark
     *
     * @param item (MenuItem)
     */
    synchronized void updateMenuItem(java.awt.MenuItem item) {
        if(menuPending || listener == null || intuiMenu == null || menu == null) return;
        for(int t = 0; t < menu.getMenuCount(); t++) {
            java.awt.Menu m = menu.getMenu(t);
            if(m == item) {
                setItem(item, t, org.jamiga.intuition.MenuItem.NO_ITEM, org.jamiga.intuition.MenuItem.NO_SUB);
                return;
            }
            for(int i = 0; i < m.getItemCount(); i++) {
                java.awt.MenuItem mi = m.getItem(i);
                if(mi == item) {
                    setItem(item, t, i, org.jamiga.intuition.MenuItem.NO_SUB);
                    return;
                }
                if(!(mi instanceof java.awt.Menu)) continue;
                java.awt.Menu sub = (java.awt.Menu)mi;
                for(int k = 0; k < sub.getItemCount(); k++)
                    if(sub.getItem(k) == item) {
                        setItem(item, t, i, k);
                        return;
                    }
            }
        }
    }
    
    private void setItem(java.awt.MenuItem item, int title, int number, int sub) {
        intuiMenu.setItem(org.jamiga.intuition.MenuItem.number(title, number, sub), item.isEnabled(),
                          item instanceof CheckboxMenuItem && ((CheckboxMenuItem)item).getState());
    }
    
    /** The user chose something from the menu (listener process) */
    protected void menuPicked(int code, int modifiers) {
        org.jamiga.intuition.Menu im = this.intuiMenu;
        MenuBar mb = this.menu;
        if(im == null || mb == null) return;
        // With the left mouse button several items can be chosen in one go
        int[] codes = new int[32];
        int n = 0;
        while((code & 0xFFFF) != org.jamiga.intuition.MenuItem.NUMBER_NULL && n < codes.length) {
            codes[n++] = code & 0xFFFF;
            code = im.nextSelect(code & 0xFFFF);
        }
        for(int i = 0; i < n; i++) {
            int title = codes[i] & 0x1F, number = (codes[i] >> 5) & 0x3F, sub = (codes[i] >> 11) & 0x1F;
            if(title >= mb.getMenuCount() || number >= mb.getMenu(title).getItemCount()) continue;
            java.awt.MenuItem item = mb.getMenu(title).getItem(number);
            if(item instanceof java.awt.Menu) {
                java.awt.Menu m = (java.awt.Menu)item;
                if(sub >= m.getItemCount()) continue;
                item = m.getItem(sub);
            }
            if(item.getPeer() == null) item.addNotify();
            MenuComponentPeer p = item.getPeer();
            if(p instanceof IntuiMenuItemPeer) ((IntuiMenuItemPeer)p).picked(modifiers);
        }
    }
    
    protected boolean shortcut(char key, int modifiers) {
        MenuBar mb = this.menu;
        if(mb == null) return false;
        for(int i = 0; i < mb.getMenuCount(); i++)
            if(mb.getMenu(i).isEnabled() && shortcut(mb.getMenu(i), Character.toUpperCase(key), modifiers)) return true;
        return false;
    }
    
    private boolean shortcut(java.awt.Menu m, char key, int modifiers) {
        for(int i = 0; i < m.getItemCount(); i++) {
            java.awt.MenuItem item = m.getItem(i);
            if(!item.isEnabled()) continue;
            if(item instanceof java.awt.Menu) {
                if(shortcut((java.awt.Menu)item, key, modifiers)) return true;
                continue;
            }
            if(item.getShortcut() == null || Character.toUpperCase((char)item.getShortcut().getKey()) != key) continue;
            if(item.getPeer() == null) item.addNotify();
            ((IntuiMenuItemPeer)item.getPeer()).picked(modifiers);
            updateMenuItem(item);
            return true;
        }
        return false;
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
        this.resizable = resizable;
        if(win != null) limits();
    }
    
    public void setState(int state) {
        // see getState()
    }
    
    /**
     * Changes the window's title
     *
     * @param title (String) the new title
     */
    public void setTitle(String title) {
        this.title = title;
        if(this.title == null) this.title = "";
        
        if(win != null) {
            win.setTitle(title);
        }
    }

    /**
     * The window borders and title bar: the Graphics origin is the top
     * left corner of the window, as in AWT. Before the window is open
     * those that a window gets on the Workbench screen are assumed.
     *
     * @return the insets (Insets)
     */
    public Insets getInsets() {
        if(win != null && win.getTopBorderWidth() > 0)
            return new Insets(win.getTopBorderWidth(), win.getLeftBorderWidth(), win.getBottomBorderWidth(), win.getRightBorderWidth());
        return assumedInsets();
    }

    /** Border sizes, see Screen.getWindowBorders() */
    private static int[] borders;
    
    /**
     * The insets assumed before the window is open. Should the real ones
     * be different, the window is corrected when it opens.
     */
    protected Insets assumedInsets() {
        if(assumed == null) {
            if(borders == null) borders = Screen.workbenchScreen.getWindowBorders();
            assumed = new Insets(borders[0], borders[1], borders[resizable ? 4 : 2], borders[3]);
        }
        return (Insets)assumed.clone();
    }
}

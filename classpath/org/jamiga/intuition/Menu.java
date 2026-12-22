/*
 * Menu.java
 *
 * Created on 3. MŠrz 2005, 21:20
 */

package org.jamiga.intuition;

import java.util.Vector;

/**
 * this class represents an intuition menu
 *
 * @author  peter
 */
public class Menu {
    public static final int MENU_TYPE_TITLE = 1;
    public static final int MENU_TYPE_ITEM = 2;
    public static final int MENU_TYPE_SUB = 3;
    
    /** Stores all menu items */
    Vector menuItems = new Vector();
    /** Stores the menu pointer */
    int menuPtr;
    /** Stores the associated window */
    Window win;
    /** stores the "NewWindow" array */
    int newWinArr;
    /** stores the size of NewWindow array */
    int newWinArrCount;
    
    /**
     * Static initializer
     */
    static {
        System.loadLibrary("jamint");
    }
    
    /** Creates a new instance of Menu */
    public Menu() {
    }
    
    /**
     * Adds a new menuitem to this menu
     *
     * @param menuItem (MenuItem)
     */
    public void addMenuItem(MenuItem menuItem) {
        this.menuItems.add(menuItem);
        if(this.menuPtr != 0) refresh();
    }
    
    /**
     * Adds a new menuitem at a certain position
     *
     * @param menuItem (MenuItem)
     * @param position (int)
     */
    public void addMenuItem(MenuItem menuItem, int position) {
        this.menuItems.add(position, menuItem);
        if(this.menuPtr != 0) refresh();
    }
    
    /**
     * Removes a menuitem from the menu again
     *
     * @param menuItem (MenuItem)
     */
    public void removeMenuItem(MenuItem menuItem) {
        this.menuItems.remove(menuItem);
        if(this.menuPtr != 0) refresh();
    }
    
    /**
     * Requests to refresh the menu, e.g. when a sub-menuitem is added
     */
    public void refresh() {
        if(this.menuPtr != 0) {
            nativeRemoveMenu(menuPtr, this.win.getWindowPtr());
            this.menuPtr = 0;
            this.menuPtr = nativeShowMenu(this.win.getWindowPtr(), this.win.getScreen().getVisualInfo());
        }
    }
    
    /**
     * Sets the window for this menu
     *
     * @param win (Window)
     */
    public void setWindow(Window win) {
        if((this.win != null) && (this.menuPtr != 0)) nativeRemoveMenu(menuPtr, this.win.getWindowPtr());
        this.menuPtr = 0;
        this.win = win;
        if(this.win != null) this.menuPtr = nativeShowMenu(this.win.getWindowPtr(), this.win.getScreen().getVisualInfo());
    }
    
    /**
     * Enables or disables a menu, item or sub-item of the menu on the screen
     * and sets or clears its check mark
     *
     * @param number (int) the menu number (see MenuItem.number())
     * @param enabled (boolean)
     * @param checked (boolean) only for items with FLAG_CHECKIT
     */
    public void setItem(int number, boolean enabled, boolean checked) {
        Window w = this.win;
        if(w == null) return;
        synchronized(w) {
            if(this.menuPtr != 0 && this.win != null) nativeSetItem(menuPtr, w.getWindowPtr(), number, enabled, checked);
        }
    }

    /**
     * Returns the next item that was chosen in the same menu operation
     *
     * @param number (int) the menu number of an item chosen
     * @return the number of the next one, MenuItem.NUMBER_NULL if none
     */
    public int nextSelect(int number) {
        Window w = this.win;
        if(w == null) return MenuItem.NUMBER_NULL;
        synchronized(w) {
            return this.menuPtr == 0 ? MenuItem.NUMBER_NULL : nativeNextSelect(menuPtr, number) & 0xFFFF;
        }
    }

    /**
     * Returns the menuitems as an array
     *
     * @return the menuitems (MenuItem[])
     */
    protected MenuItem[] getMenuItems() {
        MenuItem[] retVal = new MenuItem[menuItems.size()];
        
        for(int i=0; i<retVal.length; i++)
            retVal[i] = (MenuItem)menuItems.get(i);
        
        return retVal;
    }
    
    /**
     * Counts the menuitems as a flat stream (i.e. recursively)
     *
     * @return the number of menuitems (int)
     */
    protected int countMenuItems() {
        int retVal = 0;
        
        for(int i=0; i<menuItems.size(); i++) {
            MenuItem menuItem = (MenuItem)menuItems.get(i);
            retVal += menuItem.countMenuItems();
        }
        
        return retVal;
    }
    
    /* -------------------------------------------------------------------
     * Native methods
     * ------------------------------------------------------------------- */
    
    /**
     * This method removes a menu from a window again
     *
     * @param menuPtr (int)
     * @param windowPtr (int)
     */
    protected native void nativeRemoveMenu(int menuPtr, int windowPtr);
    
    /**
     * This method displays a menu in a window
     *
     * @param menuPtr (int)
     * @param windowPtr (int)
     */
    protected native int nativeShowMenu(int windowPtr, int vi);

    /**
     * Changes the state of an item in the displayed menu
     */
    protected static native void nativeSetItem(int menuPtr, int windowPtr, int number, boolean enabled, boolean checked);

    /**
     * Returns the item number chosen after the given one
     */
    protected static native int nativeNextSelect(int menuPtr, int number);
}

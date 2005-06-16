/*
 * MenuItem.java
 *
 * Created on 3. MŠrz 2005, 21:35
 */

package org.jamiga.intuition;

import java.util.Vector;

/**
 *
 * @author  peter
 */
public class MenuItem {
    /** Stores the label of the menu item */
    String label;
    /** Stores the command key of the menu item */
    String key;
    /** Stores the flags of the menu */
    int flags;
    /** Stores the mutual exclude value of the menu */
    int mutualExclude;
    /** Stores the sub-menuitems */
    Vector menuItems = new Vector();
    /** Stores the menu that this menuitem belongs to */
    Menu baseMenu;
    
    /**
     * Creates a new instance of MenuItem
     *
     * @param label (String) the menu text
     * @param key (String) the code key
     * @param flags (int)
     * @param mutualExclude (int)
     */
    public MenuItem(String label, String key, int flags, int mutualExclude) {
        this.label = label;
        this.key = key;
        this.flags = flags;
        this.mutualExclude = mutualExclude;
    }
    
    /**
     * Sets the base menu
     *
     * @param baseMenu (Menu)
     */
    public void setMenu(Menu baseMenu) {
        this.baseMenu = baseMenu;
    }
    
    /**
     * Adds a menuitem to the menuitem
     *
     * @param menuItem (MenuItem) the new item
     */
    public void addMenuItem(MenuItem menuItem) {
        this.menuItems.add(menuItem);
        menuItem.setMenu(baseMenu);
        if(baseMenu != null) baseMenu.refresh();
    }
    
    /**
     * Adds a menuitem to the menuitem at a certain position
     *
     * @param menuItem (MenuItem) the new item
     * @param position (int)
     */
    public void addMenuItem(MenuItem menuItem, int position) {
        this.menuItems.add(position, menuItem);
        menuItem.setMenu(baseMenu);
        if(baseMenu != null) baseMenu.refresh();
    }
    
    /**
     * Removes a menuitem from the menuitem
     *
     * @param menuItem (MenuItem) the old menu item
     */
    public void removeMenuItem(MenuItem menuItem) {
        this.menuItems.remove(menuItem);
        menuItem.setMenu(null);
        if(baseMenu != null) baseMenu.refresh();
    }
    
    /**
     * Returns the menu label
     *
     * @return the label (String)
     */
    public String getLabel() {
        return this.label;
    }
    
    /**
     * Returns the command key
     *
     * @return the key (String)
     */
    public String getKey() {
        return this.key;
    }
    
    /**
     * Returns the flags
     *
     * @return the flags (int)
     */
    public int getFlags() {
        return this.flags;
    }
    
    /**
     * Returns the mutual Exclusion value
     *
     * @return mutualExclude (int)
     */
    public int getMutualExclude() {
        return this.mutualExclude;
    }
    
    /**
     * Returns the menu items as an array
     *
     * @return the menuitems (MenuItem[])
     */
    public MenuItem[] getMenuItems() {
        MenuItem[] retVal = new MenuItem[menuItems.size()];
        
        for(int i=0; i<retVal.length; i++)
            retVal[i] = (MenuItem)menuItems.get(i);
        
        return retVal;
    }
    
    /**
     * This method counts the menuitems as this will be needed for
     * the intuition-creation of the menu.
     *
     * @return the number of menu items (int)
     */
    int countMenuItems() {
        int retVal = 1;
        for(int i=0; i<menuItems.size(); i++) {
            MenuItem menuItem = (MenuItem)menuItems.get(i);
            retVal += menuItem.countMenuItems();
        }
        return retVal;
    }
}

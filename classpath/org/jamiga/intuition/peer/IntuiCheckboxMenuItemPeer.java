/*
 * IntuiCheckboxMenuItemPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * A menu item with a check mark. Intuition changes the mark itself when
 * the user picks the item (MENUTOGGLE), so the peer remembers what is on
 * the screen and only changes the menu when the program wants another
 * state.
 */
public class IntuiCheckboxMenuItemPeer extends IntuiMenuItemPeer implements CheckboxMenuItemPeer {
    private boolean marked;

    public IntuiCheckboxMenuItemPeer(CheckboxMenuItem target) {
        super(target);
        marked = target.getState();
    }

    public void setState(boolean state) {
        if(state == marked) return;
        marked = state;
        update();
    }

    protected void picked(int modifiers) {
        CheckboxMenuItem item = (CheckboxMenuItem)menuComponent;
        marked = !marked;
        item.setState(marked);
        IntuiToolkit.systemEventQueue.postEvent(new ItemEvent(item, ItemEvent.ITEM_STATE_CHANGED, item.getLabel(),
                                                 marked ? ItemEvent.SELECTED : ItemEvent.DESELECTED));
    }
}

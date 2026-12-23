/*
 * IntuiPopupMenuPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.peer.PopupMenuPeer;

/** A java.awt.PopupMenu, see IntuiPopup for the menu on the screen */
public class IntuiPopupMenuPeer extends IntuiMenuPeer implements PopupMenuPeer {
    /** The component the menu was added to: the right button is for it */
    private IntuiComponentPeer place;

    public IntuiPopupMenuPeer(PopupMenu target) {
        super(target);
        Object p = target.getParent();
        while(p instanceof Component && !(((Component)p).getPeer() instanceof IntuiComponentPeer)) p = ((Component)p).getParent();
        if(p instanceof Component) {
            place = (IntuiComponentPeer)((Component)p).getPeer();
            place.popupAdded(1);
        }
    }

    public void dispose() {
        if(place != null) place.popupAdded(-1);
        place = null;
        super.dispose();
    }

    public void show(Component origin, int x, int y) {
        for(Component c = origin; c != null; c = c.getParent()) {
            if(!(c instanceof java.awt.Window)) {
                x += c.getX();
                y += c.getY();
                continue;
            }
            if(c.getPeer() instanceof IntuiWindowPeer) ((IntuiWindowPeer)c.getPeer()).showPopup((PopupMenu)menuComponent, x, y);
            return;
        }
    }

    public void show(Event e) {
        if(e.target instanceof Component) show((Component)e.target, e.x, e.y);
    }
}

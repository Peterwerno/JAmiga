/*
 * IntuiPanelPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.Panel;
import java.awt.peer.PanelPeer;

/** A java.awt.Panel: only a background, its children draw themselves */
public class IntuiPanelPeer extends IntuiContainerPeer implements PanelPeer {
    public IntuiPanelPeer(Panel target) {
        super(target);
    }

    /**
     * Whether the panel and its controls can be drawn in one go: there is
     * no paint() of the program for the panel or for lightweight
     * components, and a layout that keeps the children side by side
     */
    boolean drawsAll() {
        Panel panel = (Panel)component;
        if(!plain || panel.getLayout() == null) return false;
        for(int i = panel.getComponentCount(); --i >= 0; )
            if(!(panel.getComponent(i).getPeer() instanceof IntuiComponentPeer)) return false;
        return true;
    }
}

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
}

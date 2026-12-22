/*
 * IntuiCanvasPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.Canvas;
import java.awt.peer.CanvasPeer;

/** A java.awt.Canvas: the program draws it in paint() */
public class IntuiCanvasPeer extends IntuiComponentPeer implements CanvasPeer {
    public IntuiCanvasPeer(Canvas target) {
        super(target);
    }

    public boolean isFocusable() {
        return true;
    }
}

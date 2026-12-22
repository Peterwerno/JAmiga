/*
 * IntuiLabelPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/** Draws a java.awt.Label */
public class IntuiLabelPeer extends IntuiControlPeer implements LabelPeer {
    public IntuiLabelPeer(Label target) {
        super(target);
    }

    public boolean isFocusTraversable() {
        return false;
    }

    public boolean isFocusable() {
        return false;
    }

    public Dimension getPreferredSize() {
        String s = ((Label)component).getText();
        return new Dimension((s == null ? 0 : IntuiFontMetrics.width(s)) + 8, IntuiFontMetrics.height() + 4);
    }

    public void setAlignment(int alignment) {
        redraw();
    }

    public void setText(String text) {
        redraw();
    }

    protected void drawPeer(IntuiWindowGfx g) {
        Label label = (Label)component;
        String s = label.getText();
        int w = getWidth(), h = getHeight(), x = 4;
        g.clearRect(0, 0, w, h);
        if(s == null) return;
        if(label.getAlignment() == Label.CENTER) x = (w - IntuiFontMetrics.width(s)) / 2;
        else if(label.getAlignment() == Label.RIGHT) x = w - 4 - IntuiFontMetrics.width(s);
        text(g, textPen(g), s, x, (h - IntuiFontMetrics.height()) / 2);
        ghostIfDisabled(g);
    }
}

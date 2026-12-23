/*
 * IntuiLabelPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.DrawList;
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
        int a = label.getAlignment();
        if(s != null) g.label(textPen(g), s, DrawList.MIDDLE | (a == Label.CENTER ? DrawList.CENTER : a == Label.RIGHT ? DrawList.RIGHT : 0), 0,
                              4, 0, getWidth() - 8, getHeight());
    }
}

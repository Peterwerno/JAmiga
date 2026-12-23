/*
 * IntuiButtonPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.DrawList;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/** Draws a java.awt.Button and turns clicks into ActionEvents */
public class IntuiButtonPeer extends IntuiControlPeer implements ButtonPeer {
    /** The mouse button went down on this button */
    private boolean pressed;
    /** Drawn as pushed in: pressed, and the pointer is still over it */
    private boolean down;

    public IntuiButtonPeer(Button target) {
        super(target);
    }

    public Dimension getPreferredSize() {
        String s = ((Button)component).getLabel();
        return new Dimension((s == null ? 0 : IntuiFontMetrics.width(s)) + 20, IntuiFontMetrics.height() + 6);
    }

    public void setLabel(String label) {
        redraw();
    }

    protected void drawPeer(IntuiWindowGfx g) {
        String s = ((Button)component).getLabel();
        int w = getWidth(), h = getHeight();
        if(down) fill(g, FILL, 2, 1, w - 4, h - 2);
        bevel(g, 0, 0, w, h, !down);
        // The focus: a line under the text
        if(s != null) g.label(down ? FILLTEXT : textPen(g), s, DrawList.CENTER | DrawList.MIDDLE | (focused ? DrawList.UNDERLINE : 0), 2, 0, 0, w, h);
    }

    protected void mousePressed(MouseEvent e) {
        if((e.getModifiers() & InputEvent.BUTTON1_MASK) == 0) return;
        component.requestFocus();
        pressed = down = true;
        redraw();
    }

    protected void mouseDragged(MouseEvent e) {
        boolean inside = pressed && component.contains(e.getX(), e.getY());
        if(inside != down) {
            down = inside;
            redraw();
        }
    }

    protected void mouseReleased(MouseEvent e) {
        if(!pressed) return;
        pressed = false;
        down = false;
        redraw();
        if(component.contains(e.getX(), e.getY())) click(e.getModifiers());
    }

    protected void keyPressed(KeyEvent e) {
        if(e.getKeyCode() == KeyEvent.VK_SPACE || e.getKeyCode() == KeyEvent.VK_ENTER) {
            down = true;
            redraw();
            down = false;
            redraw();
            click(e.getModifiers());
            e.consume();
        }
    }

    private void click(int modifiers) {
        postAction(((Button)component).getActionCommand(), modifiers & 0x0F);
    }
}

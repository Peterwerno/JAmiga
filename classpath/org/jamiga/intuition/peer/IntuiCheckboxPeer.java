/*
 * IntuiCheckboxPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.DrawList;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * Draws a java.awt.Checkbox: a box with a check mark, or a round radio
 * button when it belongs to a CheckboxGroup
 */
public class IntuiCheckboxPeer extends IntuiControlPeer implements CheckboxPeer {
    private static final int BOX = 26, RADIO = 17;
    private boolean pressed;

    public IntuiCheckboxPeer(Checkbox target) {
        super(target);
    }

    private boolean isRadio() {
        return ((Checkbox)component).getCheckboxGroup() != null;
    }

    public Dimension getPreferredSize() {
        String s = ((Checkbox)component).getLabel();
        return new Dimension((isRadio() ? RADIO : BOX) + 10 + (s == null ? 0 : IntuiFontMetrics.width(s)),
                             Math.max(IntuiFontMetrics.height(), 11) + 2);
    }

    public void setCheckboxGroup(CheckboxGroup group) {
        redraw();
    }

    public void setLabel(String label) {
        redraw();
    }

    public void setState(boolean state) {
        redraw();
    }

    protected void drawPeer(IntuiWindowGfx g) {
        Checkbox box = (Checkbox)component;
        String s = box.getLabel();
        int w = getWidth(), h = getHeight();
        int bw, y;
        if(isRadio()) {
            boolean on = box.getState();
            bw = RADIO;
            y = (h - 9) / 2;
            // left half and top in one pen, right half and bottom in the other
            g.setPen(on ? SHADOW : SHINE);
            g.fillRect(4, y, 9, 1);
            g.fillRect(2, y + 1, 2, 1);
            g.fillRect(0, y + 2, 2, 5);
            g.fillRect(2, y + 7, 2, 1);
            g.setPen(on ? SHINE : SHADOW);
            g.fillRect(13, y + 1, 2, 1);
            g.fillRect(15, y + 2, 2, 5);
            g.fillRect(13, y + 7, 2, 1);
            g.fillRect(4, y + 8, 9, 1);
            if(on) {
                g.setPen(FILL);
                g.fillRect(5, y + 2, 7, 5);
                g.fillRect(4, y + 3, 9, 3);
            }
        }
        else {
            bw = BOX;
            y = (h - 11) / 2;
            bevel(g, 0, y, BOX, 11, true);
            if(box.getState()) {
                for(int i = 0; i < 2; i++) {
                    g.line(textPen(g), 7 + i, y + 5, 10 + i, y + 8);
                    g.line(textPen(g), 10 + i, y + 8, 17 + i, y + 2);
                }
            }
        }
        if(s != null) g.label(textPen(g), s, DrawList.MIDDLE | (focused ? DrawList.UNDERLINE : 0), 1, bw + 6, 0, w - bw - 6, h);
    }

    protected void mousePressed(MouseEvent e) {
        pressed = (e.getModifiers() & InputEvent.BUTTON1_MASK) != 0;
        if(pressed) component.requestFocus();
    }

    protected void mouseReleased(MouseEvent e) {
        if(pressed && component.contains(e.getX(), e.getY())) toggle();
        pressed = false;
    }

    protected void keyPressed(KeyEvent e) {
        if(e.getKeyCode() == KeyEvent.VK_SPACE || e.getKeyCode() == KeyEvent.VK_ENTER) {
            toggle();
            e.consume();
        }
    }

    private void toggle() {
        Checkbox box = (Checkbox)component;
        boolean state = !box.getState();
        // The chosen button of a group stays chosen
        if(isRadio() && !state) return;
        box.setState(state);
        post(new ItemEvent(box, ItemEvent.ITEM_STATE_CHANGED, box.getLabel(),
                           state ? ItemEvent.SELECTED : ItemEvent.DESELECTED));
    }
}

/*
 * IntuiChoicePeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * Draws a java.awt.Choice as a cycle gadget: a click shows the next item,
 * with Shift the one before; the cursor keys do the same.
 */
public class IntuiChoicePeer extends IntuiControlPeer implements ChoicePeer {
    /** Width of the part with the arrow */
    private static final int ICON = 20;
    private boolean pressed, down;

    public IntuiChoicePeer(Choice target) {
        super(target);
    }

    public Dimension getPreferredSize() {
        Choice c = (Choice)component;
        int w = 40;
        for(int i = c.getItemCount(); --i >= 0; ) w = Math.max(w, IntuiFontMetrics.width(c.getItem(i)));
        return new Dimension(w + ICON + 16, IntuiFontMetrics.height() + 6);
    }

    public void add(String item, int index) {
        Choice c = (Choice)component;
        // The first item is chosen, and inserting at or before the chosen
        // one goes back to the first (as documented for Choice.insert)
        if(c.getItemCount() == 1 || index <= c.getSelectedIndex()) c.select(0);
        else redraw();
    }

    public void addItem(String item, int index) {
        add(item, index);
    }

    public void remove(int index) {
        Choice c = (Choice)component;
        if(index == c.getSelectedIndex() && c.getItemCount() > 0) c.select(0);
        else redraw();
    }

    public void removeAll() {
        redraw();
    }

    public void select(int index) {
        redraw();
    }

    protected void drawPeer(IntuiWindowGfx g) {
        Choice c = (Choice)component;
        int w = getWidth(), h = getHeight(), th = IntuiFontMetrics.height();
        int sel = c.getSelectedIndex();
        int pen = down ? FILLTEXT : textPen(g);
        if(down) fill(g, FILL, 2, 1, w - 4, h - 2);
        else g.clearRect(2, 1, w - 4, h - 2);
        bevel(g, 0, 0, w, h, !down);
        // The cycle arrow: an open ring with a tip
        int y = (h - 9) / 2;
        g.setPen(pen);
        g.fillRect(8, y, 5, 1);
        g.fillRect(6, y + 1, 2, 6);
        g.fillRect(8, y + 7, 5, 1);
        g.fillRect(13, y + 6, 2, 1);
        g.fillRect(13, y + 1, 2, 2);
        g.fillRect(11, y + 3, 6, 1);
        g.fillRect(13, y + 4, 2, 1);
        // The groove between arrow and text
        fill(g, SHADOW, ICON, 2, 1, h - 4);
        fill(g, SHINE, ICON + 1, 2, 1, h - 4);
        if(sel >= 0 && sel < c.getItemCount()) {
            String s = c.getItem(sel);
            int tw = IntuiFontMetrics.width(s);
            int x = ICON + 2 + Math.max(2, (w - ICON - 4 - tw) / 2), ty = (h - th) / 2;
            text(g, pen, s, x, ty);
            if(focused) {
                g.setPen(pen);
                g.fillRect(x, Math.min(ty + th, h - 2), tw, 1);
            }
        }
        ghostIfDisabled(g);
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
        pressed = down = false;
        if(component.contains(e.getX(), e.getY())) step(e.isShiftDown() ? -1 : 1);
        else redraw();
    }

    protected void keyPressed(KeyEvent e) {
        int k = e.getKeyCode();
        if(k == KeyEvent.VK_DOWN || k == KeyEvent.VK_RIGHT || k == KeyEvent.VK_SPACE) step(1);
        else if(k == KeyEvent.VK_UP || k == KeyEvent.VK_LEFT) step(-1);
        else return;
        e.consume();
    }

    private void step(int d) {
        Choice c = (Choice)component;
        int n = c.getItemCount();
        if(n < 2) {
            redraw();
            return;
        }
        int sel = (c.getSelectedIndex() + d + n) % n;
        c.select(sel);
        post(new ItemEvent(c, ItemEvent.ITEM_STATE_CHANGED, c.getItem(sel), ItemEvent.SELECTED));
    }
}

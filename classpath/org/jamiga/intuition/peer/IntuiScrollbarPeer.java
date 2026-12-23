/*
 * IntuiScrollbarPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/** Draws a java.awt.Scrollbar and sends its AdjustmentEvents */
public class IntuiScrollbarPeer extends IntuiControlPeer implements ScrollbarPeer {
    private final IntuiScroller bar;
    /** Drawn before: changes need only draw what is different */
    private boolean shown;

    public IntuiScrollbarPeer(Scrollbar target) {
        super(target);
        bar = new IntuiScroller(target.getOrientation() == Scrollbar.VERTICAL);
        bar.unit = target.getUnitIncrement();
        bar.block = target.getBlockIncrement();
        bar.setValues(target.getValue(), target.getVisibleAmount(), target.getMinimum(), target.getMaximum());
    }

    public boolean isFocusTraversable() {
        return false;
    }

    public Dimension getPreferredSize() {
        return bar.vertical ? new Dimension(IntuiScroller.THICK_V, 60) : new Dimension(120, IntuiScroller.THICK_H);
    }

    public void setLineIncrement(int inc) {
        bar.unit = inc;
    }

    public void setPageIncrement(int inc) {
        bar.block = inc;
    }

    public void setValues(int value, int visible, int min, int max) {
        bar.setValues(value, visible, min, max);
        redraw();
    }

    protected void redraw() {
        if(!shown || !component.isEnabled() || !EventQueue.isDispatchThread()) super.redraw();
        else {
            IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
            if(g != null) bar.redraw(g);
        }
    }

    protected void drawPeer(IntuiWindowGfx g) {
        int w = getWidth(), h = getHeight();
        // As thick as usual, in the middle of the space the layout gives
        if(bar.vertical) {
            int t = Math.min(w, IntuiScroller.THICK_V);
            bar.setBounds((w - t) / 2, 0, t, h);
        }
        else {
            int t = Math.min(h, IntuiScroller.THICK_H);
            bar.setBounds(0, (h - t) / 2, w, t);
        }
        bar.draw(g);
        shown = true;
    }

    protected void mousePressed(MouseEvent e) {
        if((e.getModifiers() & InputEvent.BUTTON1_MASK) == 0 || !bar.contains(e.getX(), e.getY())) return;
        int v = bar.press(e.getX(), e.getY());
        if(v == bar.value) redraw();
        else change(v);
    }

    protected void mouseDragged(MouseEvent e) {
        int v = bar.drag(e.getX(), e.getY());
        if(v != bar.value) change(v);
    }

    protected void mouseReleased(MouseEvent e) {
        if(bar.part == IntuiScroller.NONE) return;
        bar.part = IntuiScroller.NONE;
        redraw();
    }

    private void change(int v) {
        int type = AdjustmentEvent.TRACK;
        switch(bar.part) {
            case IntuiScroller.LESS: type = AdjustmentEvent.UNIT_DECREMENT; break;
            case IntuiScroller.MORE: type = AdjustmentEvent.UNIT_INCREMENT; break;
            case IntuiScroller.PAGE_LESS: type = AdjustmentEvent.BLOCK_DECREMENT; break;
            case IntuiScroller.PAGE_MORE: type = AdjustmentEvent.BLOCK_INCREMENT; break;
        }
        ((Scrollbar)component).setValue(v);     // comes back as setValues()
        post(new AdjustmentEvent((Scrollbar)component, AdjustmentEvent.ADJUSTMENT_VALUE_CHANGED, type, v));
    }
}

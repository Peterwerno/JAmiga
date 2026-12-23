/*
 * IntuiScrollPanePeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.ScrollPanePeer;

/**
 * Draws a java.awt.ScrollPane: a frame around the part in sight and the
 * scroll bars beside it. The ScrollPane moves its child; this peer moves
 * what is on the screen and draws only the part that comes into sight.
 */
public class IntuiScrollPanePeer extends IntuiContainerPeer implements ScrollPanePeer {
    /** Width of the frame */
    static final int FX = 2, FY = 1;

    private final IntuiScroller hbar = new IntuiScroller(false), vbar = new IntuiScroller(true);
    private boolean showH, showV;
    /** Size of the part in sight */
    private int viewWidth, viewHeight;
    /** The scroll position that is on the screen */
    private int shownX, shownY;
    /** The scroll bar the mouse button went down on */
    private IntuiScroller active;

    public IntuiScrollPanePeer(ScrollPane target) {
        super(target);
    }

    public Insets getInsets() {
        return new Insets(FY, FX, FY, FX);
    }

    public int getHScrollbarHeight() {
        return IntuiScroller.THICK_H;
    }

    public int getVScrollbarWidth() {
        return IntuiScroller.THICK_V;
    }

    public void setUnitIncrement(Adjustable item, int inc) {}
    public void setValue(Adjustable item, int value) {}

    /** Limits a Graphics of the ScrollPane to the part in sight */
    void clip(IntuiWindowGfx g) {
        g.limitArea(FX, FY, viewWidth, viewHeight);
    }

    /** Tells if a place is in the part that shows the child */
    boolean inView(int x, int y) {
        return x >= FX && y >= FY && x < FX + viewWidth && y < FY + viewHeight;
    }

    int viewRight() {
        return FX + viewWidth;
    }

    int viewBottom() {
        return FY + viewHeight;
    }

    private Component child() {
        ScrollPane sp = (ScrollPane)component;
        return sp.getComponentCount() > 0 ? sp.getComponent(0) : null;
    }

    /** The ScrollPane was laid out: its child has this size now */
    public void childResized(int width, int height) {
        ScrollPane sp = (ScrollPane)component;
        Dimension v = sp.getViewportSize();
        int w = Math.max(0, v.width), h = Math.max(0, v.height);
        boolean sh = h < sp.getHeight() - 2 * FY, sv = w < sp.getWidth() - 2 * FX;
        boolean changed = w != viewWidth || h != viewHeight || sh != showH || sv != showV ||
                          width != hbar.max || height != vbar.max;
        viewWidth = w;
        viewHeight = h;
        showH = sh;
        showV = sv;
        hbar.setBounds(0, h + 2 * FY, w + 2 * FX, IntuiScroller.THICK_H);
        vbar.setBounds(w + 2 * FX, 0, IntuiScroller.THICK_V, h + 2 * FY);
        Point p = sp.getScrollPosition();
        shownX = p.x;
        shownY = p.y;
        hbar.setValues(p.x, w, 0, width);
        vbar.setValues(p.y, h, 0, height);
        if(changed) repaintAll();
    }

    /** The child was moved: show it at its new place */
    public void setScrollPosition(int x, int y) {
        int dx = x - shownX, dy = y - shownY;
        shownX = x;
        shownY = y;
        hbar.setValues(x, viewWidth, 0, hbar.max);
        vbar.setValues(y, viewHeight, 0, vbar.max);
        Component c = child();
        if((dx == 0 && dy == 0) || c == null) return;
        if(c.getPeer() instanceof IntuiComponentPeer) {
            // so that setBounds() sees whether there is a change
            IntuiComponentPeer p = (IntuiComponentPeer)c.getPeer();
            p.x = c.getX();
            p.y = c.getY();
        }
        IntuiWindowPeer w = windowPeer();
        if(w == null || !w.canPaint()) return;
        if(!EventQueue.isDispatchThread()) {
            repaintAll();
            return;
        }
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g == null) return;
        if(showH) hbar.redraw(g);
        if(showV) vbar.redraw(g);
        clip(g);
        if(!g.scroll(dx, dy)) {
            paintChild(c, g, 0, 0, viewWidth, viewHeight);
            return;
        }
        // The parts that came into sight
        int ax = Math.abs(dx), ay = Math.abs(dy);
        if(ay > 0) paintChild(c, g, 0, dy > 0 ? viewHeight - ay : 0, viewWidth, ay);
        if(ax > 0) paintChild(c, g, dx > 0 ? viewWidth - ax : 0, dy < 0 ? ay : 0, ax, viewHeight - ay);
    }

    /** Draws a part of the child (relative to the part in sight) */
    private void paintChild(Component c, IntuiWindowGfx g, int x, int y, int w, int h) {
        g = (IntuiWindowGfx)g.create();
        g.limitArea(FX + x, FY + y, w, h);
        paintChild(c, g);
    }

    private void paintChild(Component c, IntuiWindowGfx g) {
        java.awt.Color fg = component.getForeground();
        g.setColor(fg == null ? java.awt.Color.black : fg);     // the bars were drawn with g
        // A panel with controls fills its background itself
        boolean fills = c.getPeer() instanceof IntuiPanelPeer && ((IntuiPanelPeer)c.getPeer()).drawsAll();
        IntuiWindowGfx cg = c.isVisible() ? g.child(c, null) : null;
        if(cg == null) return;
        if(!fills) cg.clearRect(0, 0, c.getWidth(), c.getHeight());
        paint(c, cg, false);
    }

    /** Draws the ScrollPane with all that is in sight */
    void paintAll(IntuiWindowGfx g) {
        int w = viewWidth + 2 * FX, h = viewHeight + 2 * FY;
        Component c = child();
        // The frame, one side at a time: the child is not wiped out before
        // it is drawn again
        for(int i = 0; i < 4; i++) {
            if(i < 2) g.begin(0, i == 0 ? 0 : h - FY, w, FY);
            else g.begin(i == 2 ? 0 : w - FX, 0, FX, h);
            IntuiControlPeer.bevel(g, 0, 0, w, h, false);
            g.end();
        }
        if(showV) {
            g.begin(vbar.x, vbar.y, vbar.w, vbar.h);
            vbar.draw(g);
            g.end();
        }
        if(showH) {
            g.begin(hbar.x, hbar.y, hbar.w, hbar.h);
            hbar.draw(g);
            g.end();
        }
        if(showH && showV) g.clearRect(w, h, IntuiScroller.THICK_V, IntuiScroller.THICK_H);
        g = (IntuiWindowGfx)g.create();
        clip(g);
        if(c == null || !c.isVisible()) g.clearRect(FX, FY, viewWidth, viewHeight);
        else paintChild(c, g);
    }

    /* ----- the scroll bars ----- */

    private void scrollTo(int v) {
        ScrollPane sp = (ScrollPane)component;
        (active == vbar ? sp.getVAdjustable() : sp.getHAdjustable()).setValue(v);    // comes back as setScrollPosition()
    }

    protected boolean wheel(int rows) {
        if(!((ScrollPane)component).isWheelScrollingEnabled()) return false;
        IntuiScroller bar = showV ? vbar : hbar;
        if(active != null || !(showV || showH)) return false;
        active = bar;
        // (pixels, unless the program has set something better)
        Adjustable a = showV ? ((ScrollPane)component).getVAdjustable() : ((ScrollPane)component).getHAdjustable();
        scrollTo(bar.limit(bar.value + rows * Math.max(IntuiFontMetrics.system().height(), a.getUnitIncrement())));
        active = null;
        return true;
    }

    protected void mousePressed(MouseEvent e) {
        int x = e.getX(), y = e.getY();
        if((e.getModifiers() & InputEvent.BUTTON1_MASK) == 0) return;
        active = showV && vbar.contains(x, y) ? vbar : showH && hbar.contains(x, y) ? hbar : null;
        if(active == null) return;
        ScrollPane sp = (ScrollPane)component;
        Adjustable a = active == vbar ? sp.getVAdjustable() : sp.getHAdjustable();
        active.unit = a.getUnitIncrement();
        active.block = a.getBlockIncrement();
        int v = active.press(x, y);
        adjusting(active.part == IntuiScroller.KNOB);
        if(v == active.value) redrawBar();
        else scrollTo(v);
    }

    protected void mouseDragged(MouseEvent e) {
        if(active == null) return;
        int v = active.drag(e.getX(), e.getY());
        if(v != active.value) scrollTo(v);
    }

    protected void mouseReleased(MouseEvent e) {
        if(active == null) return;
        active.part = IntuiScroller.NONE;
        adjusting(false);
        redrawBar();
        active = null;
    }

    private void adjusting(boolean on) {
        ScrollPane sp = (ScrollPane)component;
        Adjustable a = active == vbar ? sp.getVAdjustable() : sp.getHAdjustable();
        if(a instanceof ScrollPaneAdjustable) ((ScrollPaneAdjustable)a).setValueIsAdjusting(on);
    }

    private void redrawBar() {
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g != null) active.redraw(g);
    }
}

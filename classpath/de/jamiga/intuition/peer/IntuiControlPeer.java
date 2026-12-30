/*
 * IntuiControlPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import de.jamiga.intuition.DrawList;
import de.jamiga.intuition.Screen;
import java.awt.*;
import java.awt.event.*;

/**
 * Base of the controls (buttons, text fields, lists, ...). JAmiga draws
 * them itself into the window, in the look and the pens of the Workbench:
 * GadTools gadgets can neither be moved nor resized once they exist, and
 * they do not follow the colours of a Java program.
 */
public abstract class IntuiControlPeer extends IntuiComponentPeer {
    /** True while the control has the keyboard focus */
    protected boolean focused = false;

    /** The font of the control */
    IntuiFontMetrics fm;

    /** The screen's pens, see Screen.getDrawPens() */
    static final int[] pens = Screen.workbenchScreen.getDrawPens();
    static final int TEXT = pens[Screen.PEN_TEXT];
    static final int SHINE = pens[Screen.PEN_SHINE];
    static final int SHADOW = pens[Screen.PEN_SHADOW];
    static final int FILL = pens[Screen.PEN_FILL];
    static final int FILLTEXT = pens[Screen.PEN_FILLTEXT];

    public IntuiControlPeer(Component component) {
        super(component);
        findFont();
    }

    /** The font may be that of a container, which does not tell when it changes */
    private void findFont() {
        java.awt.Font f = component.getFont();
        if(fm == null || fm.getFont() != f) fm = new IntuiFontMetrics(f);
    }

    public void setFont(java.awt.Font font) {
        findFont();
        redraw();
    }

    public boolean isFocusTraversable() {
        return true;
    }

    public boolean isFocusable() {
        return true;
    }

    public Dimension getMinimumSize() {
        return getPreferredSize();
    }

    /** Draws the control now (event thread) or as soon as possible */
    protected void redraw() {
        if(!EventQueue.isDispatchThread()) {
            repaintAll();
            return;
        }
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g != null) draw(g);
    }

    protected void focusChanged(boolean gained) {
        focused = gained;
        redraw();
    }

    protected int getWidth() {
        return component.getWidth();
    }

    protected int getHeight() {
        return component.getHeight();
    }

    /** Fills a rectangle with a pen */
    static void fill(IntuiWindowGfx g, int pen, int x, int y, int w, int h) {
        g.setPen(pen);
        g.fillRect(x, y, w, h);
    }

    /**
     * Draws the frame of a gadget: a raised or a recessed box. The upright
     * edges are two pixels wide, as hires pixels are only half as wide as
     * they are high.
     */
    static void bevel(IntuiWindowGfx g, int x, int y, int w, int h, boolean raised) {
        g.bevel(raised ? SHINE : SHADOW, raised ? SHADOW : SHINE, x, y, w, h);
    }

    /** Draws the double frame of a text gadget */
    static void ridge(IntuiWindowGfx g, int x, int y, int w, int h) {
        bevel(g, x, y, w, h, true);
        bevel(g, x + 2, y + 1, w - 4, h - 2, false);
    }

    /** Draws a text with a pen, y is the top of the letters */
    static void text(IntuiWindowGfx g, int pen, String s, int x, int y) {
        g.label(pen, s, 0, 0, x, y, 0, 0);
    }

    /**
     * Draws the control: all of it appears at once, on its background
     */
    void draw(IntuiWindowGfx g) {
        g.begin(0, 0, getWidth(), getHeight());
        drawCommands(g);
        g.end();
    }

    /** On paper a control is the picture that it is on the screen */
    public void print(java.awt.Graphics graphics) {
        int w = getWidth(), h = getHeight();
        if(w <= 0 || h <= 0) return;
        java.awt.Image image = createImage(w, h);
        IntuiWindowGfx g = (IntuiWindowGfx)image.getGraphics();
        g.setClip(0, 0, w, h);
        setColors(g);
        synchronized(this) {
            draw(g);
        }
        g.dispose();
        graphics.drawImage(image, 0, 0, null);
        image.flush();
    }

    void drawCommands(IntuiWindowGfx g) {
        findFont();
        g.setFont(fm.getFont());
        drawPeer(g);
        // The dots over a disabled control
        if(!component.isEnabled()) g.ghost(TEXT, 0, 0, getWidth(), getHeight());
    }

    protected void postAction(String command, int modifiers) {
        post(new ActionEvent(component, ActionEvent.ACTION_PERFORMED, command, modifiers));
    }

    static void post(AWTEvent e) {
        IntuiToolkit.systemEventQueue.postEvent(e);
    }
}

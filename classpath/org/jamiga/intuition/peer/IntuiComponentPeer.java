/*
 * IntuiComponentPeer.java
 *
 * Created on 5. MŠrz 2005, 10:30
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  peter
 */
public class IntuiComponentPeer implements ComponentPeer {
    /** Stores the real life related component */
    protected Component component;
    /** Stores the coordinates and size */
    protected int x, y, width, height;
    /** Stores a flag, if this component is enabled */
    protected boolean enabled = true;
    /** Stores the foreground color */
    protected Color foreGround = null;
    /** Stores the background color */
    protected Color backGround = null;
    /** Stores the object's visibility */
    protected boolean visible = false;
    
    /**
     * Creates a new instance of IntuiComponentPeer
     *
     * @param component (Component) the "real life" component
     */
    public IntuiComponentPeer(Component component) {
        this.component = component;
        
        Rectangle rect = component.getBounds();
        
        if(rect != null) {
            this.x = (int)rect.getX();
            this.y = (int)rect.getY();
        }
        this.width = component.getWidth();
        this.height = component.getHeight();
    }
    
    public boolean canDetermineObscurity() {
        return false;   // COME BACK !!!!
    }
    
    public int checkImage(Image img, int width, int height, java.awt.image.ImageObserver ob) {
        return 0;   // COME BACK !!!!
    }
    
    public void coalescePaintEvent(java.awt.event.PaintEvent e) {
        // COME BACK !!!!
    }
    
    public void createBuffers(int x, BufferCapabilities capabilities) throws AWTException {
        // COME BACK !!!!
    }
    
    public Image createImage(java.awt.image.ImageProducer prod) {
        return null;    // COME BACK !!!!
    }
    
    public Image createImage(int width, int height) {
        return null;    // COME BACK !!!!
    }
    
    public java.awt.image.VolatileImage createVolatileImage(int width, int height) {
        return null;    // COME BACK !!!!
    }
    
    public void destroyBuffers() {
        // COME BACK !!!!
    }
    
    public void disable() {
        // COME BACK !!!!
    }
    
    public void dispose() {
        // COME BACK !!!!
    }
    
    public void enable() {
        // COME BACK !!!!
    }
    
    public void flip(java.awt.BufferCapabilities.FlipContents contents) {
        // COME BACK !!!!
    }
    
    public Image getBackBuffer() {
        return null;    // COME BACK !!!!
    }
    
    public java.awt.image.ColorModel getColorModel() {
        return null;    // COME BACK !!!!
    }
    
    public FontMetrics getFontMetrics(java.awt.Font f) {
        return null;    // COME BACK !!!!
    }
    
    public Graphics getGraphics() {
        return null;    // COME BACK !!!!
    }
    
    public GraphicsConfiguration getGraphicsConfiguration() {
        return null;    // COME BACK !!!!
    }
    
    public Point getLocationOnScreen() {
        return null;    // COME BACK !!!!
    }
    
    /**
     * Returns the minimum size that this object takes. This defaults
     * to 1x1 pixels
     *
     * @return the minimum size (Dimension)
     */
    public Dimension getMinimumSize() {
        return new Dimension(1, 1);
    }
    
    /**
     * returns the preferred dimension for this object
     *
     * @return the preferred dimension (Dimension)
     */
    public Dimension getPreferredSize() {
        return new Dimension(1, 1);
    }
    
    /**
     * Returns the toolkit that generates IntuiPeers
     *
     * @return the toolkit (Toolkit)
     */
    public Toolkit getToolkit() {
        return IntuiToolkit.baseKit;
    }
    
    /**
     * Paint events end here (after the listeners): the component draws
     * itself into the window
     *
     * @param e (AWTEvent)
     */
    public void handleEvent(AWTEvent e) {
        if(e.getID() == java.awt.event.PaintEvent.PAINT || e.getID() == java.awt.event.PaintEvent.UPDATE) {
            Graphics g = component.getGraphics();
            if(g == null) return;
            try {
                if(e.getID() == java.awt.event.PaintEvent.PAINT)
                    component.paint(g);
                else
                    component.update(g);
            }
            finally {
                g.dispose();
            }
        }
    }
    
    public boolean handlesWheelScrolling() {
        return false;   // COME BACK !!!!
    }
    
    public void hide() {
        // COME BACK !!!!
    }
    
    public boolean isFocusTraversable() {
        return false;   // COME BACK !!!!
    }
    
    public boolean isFocusable() {
        return false;   // COME BACK !!!!
    }
    
    public boolean isObscured() {
        return false;   // COME BACK !!!!
    }
    
    public Dimension minimumSize() {
        return null;    // COME BACK !!!!
    }
    
    /**
     * Component.paint() calls this for heavyweight components: the window
     * itself has nothing to draw (calling component.paint() here recursed
     * endlessly)
     */
    public void paint(Graphics graphics) {
    }
    
    /**
     * Returns the preferred size for this component
     *
     * @return the preferred size (Dimension)
     */
    public Dimension preferredSize() {
        return getPreferredSize();
    }
    
    public boolean prepareImage(Image img, int width, int height, java.awt.image.ImageObserver ob) {
        return false;   // COME BACK !!!!
    }
    
    public void print(Graphics graphics) {
        // COME BACK !!!!
    }
    
    /**
     * repaint(): an UPDATE event through the event queue (several are
     * merged into one there)
     */
    public void repaint(long tm, int x, int y, int width, int height) {
        IntuiToolkit.getDefaultToolkit().getSystemEventQueue().postEvent(
            new java.awt.event.PaintEvent(component, java.awt.event.PaintEvent.UPDATE, new Rectangle(x, y, width, height)));
    }
    
    public void requestFocus() {
        // COME BACK !!!!
    }
    
    public boolean requestFocus(Component source, boolean bool1, boolean bool2, long x) {
        return false;   // COME BACK !!!!
    }
    
    /**
     * Changes the shape/size of the object
     *
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     * @param width (int) the width
     * @param height (int) the height
     */
    public void reshape(int x, int y, int width, int height) {
        setBounds(x, y, width, height);
    }
    
    /**
     * Changes the object's background color
     *
     * @param color (Color) the new background color
     */
    public void setBackground(Color color) {
        this.backGround = color;
    }
    
    /**
     * Changes the shape/size of the object
     *
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     * @param width (int) the width
     * @param height (int) the height
     */
    public void setBounds(int x, int y, int width, int height) {
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
    }
    
    public void setCursor(Cursor cursor) {
        // COME BACK !!!!
    }
    
    /**
     * Changes the enabled-status of the object
     *
     * @param enabled (boolean) the new status
     */
    public void setEnabled(boolean enabled) {
        this.enabled = enabled;
    }
    
    public void setEventMask(long mask) {
        // COME BACK !!!!
    }
    
    public void setFont(java.awt.Font font) {
        // COME BACK !!!!
    }
    
    /**
     * Changes the object's foreground color
     *
     * @param color (Color) the new foreground color
     */
    public void setForeground(Color color) {
        this.foreGround = color;
    }
    
    /**
     * Changes the visibility setting
     *
     * @param visible (boolean)
     */
    public void setVisible(boolean visible) {
        this.visible = visible;
    }
    
    /**
     * Turns an object into the visible mode
     */
    public void show() {
        this.setVisible(true);
    }
    
    public void updateCursorImmediately() {
        // COME BACK !!!!
    }
    
}

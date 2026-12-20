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
        System.out.println("ComponentPeer.<init>");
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
        System.out.println("ComponenetPeer.canDetermineObscurity");
        return false;   // COME BACK !!!!
    }
    
    public int checkImage(Image img, int width, int height, java.awt.image.ImageObserver ob) {
        System.out.println("ComponentPeer.checkImage");
        return 0;   // COME BACK !!!!
    }
    
    public void coalescePaintEvent(java.awt.event.PaintEvent e) {
        System.out.println("ComponentPeer.coalescePaintEvent");
        // COME BACK !!!!
    }
    
    public void createBuffers(int x, BufferCapabilities capabilities) throws AWTException {
        System.out.println("ComponentPeer.createBuffers");
        // COME BACK !!!!
    }
    
    public Image createImage(java.awt.image.ImageProducer prod) {
        System.out.println("ComponentPeer.createImage");
        return null;    // COME BACK !!!!
    }
    
    public Image createImage(int width, int height) {
        System.out.println("ComponentPeer.createImage(II)");
        return null;    // COME BACK !!!!
    }
    
    public java.awt.image.VolatileImage createVolatileImage(int width, int height) {
        System.out.println("ComponentPeer.createVolatieImage");
        return null;    // COME BACK !!!!
    }
    
    public void destroyBuffers() {
        System.out.println("ComponentPeer.destroyBuffers");
        // COME BACK !!!!
    }
    
    public void disable() {
        System.out.println("ComponentPeer.disable");
        // COME BACK !!!!
    }
    
    public void dispose() {
        System.out.println("ComponentPeer.dispose");
        // COME BACK !!!!
    }
    
    public void enable() {
        System.out.println("ComponentPeer.enable");
        // COME BACK !!!!
    }
    
    public void flip(java.awt.BufferCapabilities.FlipContents contents) {
        System.out.println("ComponentPeer.flip");
        // COME BACK !!!!
    }
    
    public Image getBackBuffer() {
        System.out.println("ComponentPeer.getBackBuffer");
        return null;    // COME BACK !!!!
    }
    
    public java.awt.image.ColorModel getColorModel() {
        System.out.println("ComponentPeer.getColorModel");
        return null;    // COME BACK !!!!
    }
    
    public FontMetrics getFontMetrics(java.awt.Font f) {
        System.out.println("ComponentPeer.getFontMetrics");
        return null;    // COME BACK !!!!
    }
    
    public Graphics getGraphics() {
        System.out.println("ComponentPeer.getGraphics");
        return null;    // COME BACK !!!!
    }
    
    public GraphicsConfiguration getGraphicsConfiguration() {
        System.out.println("ComponentPeer.getGraphicsConfiguration");
        return null;    // COME BACK !!!!
    }
    
    public Point getLocationOnScreen() {
        System.out.println("ComponentPeer.getLocationOnScreen");
        return null;    // COME BACK !!!!
    }
    
    /**
     * Returns the minimum size that this object takes. This defaults
     * to 1x1 pixels
     *
     * @return the minimum size (Dimension)
     */
    public Dimension getMinimumSize() {
        System.out.println("ComponentPeer.getMinimumSize");
        return new Dimension(1, 1);
    }
    
    /**
     * returns the preferred dimension for this object
     *
     * @return the preferred dimension (Dimension)
     */
    public Dimension getPreferredSize() {
        System.out.println("ComponentPeer.getPreferredSize");
        return new Dimension(1, 1);
    }
    
    /**
     * Returns the toolkit that generates IntuiPeers
     *
     * @return the toolkit (Toolkit)
     */
    public Toolkit getToolkit() {
        System.out.println("ComponentPeer.getToolkit");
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
        System.out.println("ComponentPeer.handlesWheelScrolling");
        return false;   // COME BACK !!!!
    }
    
    public void hide() {
        System.out.println("ComponentPeer.hide");
        // COME BACK !!!!
    }
    
    public boolean isFocusTraversable() {
        System.out.println("ComponentPeer.isFocusTraversable");
        return false;   // COME BACK !!!!
    }
    
    public boolean isFocusable() {
        System.out.println("ComponentPeer.isFocusable");
        return false;   // COME BACK !!!!
    }
    
    public boolean isObscured() {
        System.out.println("ComponentPeer.isObscured");
        return false;   // COME BACK !!!!
    }
    
    public Dimension minimumSize() {
        System.out.println("ComponentPeer.minimumSize");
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
        System.out.println("ComponentPeer.preferredSize");
        return getPreferredSize();
    }
    
    public boolean prepareImage(Image img, int width, int height, java.awt.image.ImageObserver ob) {
        System.out.println("ComponentPeer.prepareImage");
        return false;   // COME BACK !!!!
    }
    
    public void print(Graphics graphics) {
        System.out.println("ComponentPeer.print");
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
        System.out.println("ComponentPeer.requestFocus");
        // COME BACK !!!!
    }
    
    public boolean requestFocus(Component source, boolean bool1, boolean bool2, long x) {
        System.out.println("ComponentPeer.requestFocus(LZZJ)");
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
        System.out.println("ComponentPeer.reshape");
        setBounds(x, y, width, height);
    }
    
    /**
     * Changes the object's background color
     *
     * @param color (Color) the new background color
     */
    public void setBackground(Color color) {
        System.out.println("ComponentPeer.setBackground");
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
        System.out.println("ComponentPeer.setBounds");
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
    }
    
    public void setCursor(Cursor cursor) {
        System.out.println("ComponentPeer.setCursor");
        // COME BACK !!!!
    }
    
    /**
     * Changes the enabled-status of the object
     *
     * @param enabled (boolean) the new status
     */
    public void setEnabled(boolean enabled) {
        System.out.println("ComponentPeer.setEnabled");
        this.enabled = enabled;
    }
    
    public void setEventMask(long mask) {
        System.out.println("ComponentPeer.setEventMask");
        // COME BACK !!!!
    }
    
    public void setFont(java.awt.Font font) {
        System.out.println("ComponentPeer.setFont");
        // COME BACK !!!!
    }
    
    /**
     * Changes the object's foreground color
     *
     * @param color (Color) the new foreground color
     */
    public void setForeground(Color color) {
        System.out.println("ComponentPeer.setForeground");
        this.foreGround = color;
    }
    
    /**
     * Changes the visibility setting
     *
     * @param visible (boolean)
     */
    public void setVisible(boolean visible) {
        System.out.println("ComponentPeer.setVisible");
        this.visible = visible;
    }
    
    /**
     * Turns an object into the visible mode
     */
    public void show() {
        System.out.println("ComponentPeer.show");
        this.setVisible(true);
    }
    
    public void updateCursorImmediately() {
        System.out.println("ComponentPeer.updateCursorImmediately");
        // COME BACK !!!!
    }
    
}

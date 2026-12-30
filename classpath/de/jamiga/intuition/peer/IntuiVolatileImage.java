/*
 * IntuiVolatileImage.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.image.*;

/**
 * An image in the bitplanes of the screen, which the blitter copies to a
 * window. It never loses its contents, except by flush().
 *
 * It is also the buffer of a java.awt.image.BufferStrategy. That of a window
 * leaves out the borders: they are not drawn, and chip memory is short. Its
 * Graphics counts from the corner of the window all the same.
 */
public final class IntuiVolatileImage extends VolatileImage {
    private final int width, height;
    private final Color background;
    /** The component that this is the buffer of, or null */
    private final Component component;
    /** Where the image starts in the component */
    private int left, top;
    /** Null after flush() */
    private IntuiImage image;

    IntuiVolatileImage(int width, int height, Color background, Component component) {
        this.width = width;
        this.height = height;
        this.background = background;
        this.component = component;
        image = IntuiImage.offscreen(width, height, background);
    }

    /** The picture, a new one after flush() */
    synchronized IntuiImage image() {
        if(image == null) image = IntuiImage.offscreen(width, height, background);
        return image;
    }

    /* ----- for a BufferStrategy, see ci/buffers.py ----- */

    /** Where the borders of a component end: left, top, right, bottom */
    private static Insets borders(Component c) {
        return c instanceof java.awt.Window ? ((java.awt.Window)c).getInsets() : new Insets(0, 0, 0, 0);
    }

    /** Makes the buffer for a component */
    public static VolatileImage buffer(Component c) {
        Insets in = borders(c);
        Object p = c.getPeer();
        Color back = p instanceof IntuiComponentPeer ? ((IntuiComponentPeer)p).background() : null;
        IntuiVolatileImage i = new IntuiVolatileImage(Math.max(1, c.getWidth() - in.left - in.right),
                                                      Math.max(1, c.getHeight() - in.top - in.bottom), back, c);
        i.left = in.left;
        i.top = in.top;
        return i;
    }

    /** Has the component still the size that the buffer was made for? */
    public static boolean fits(VolatileImage image) {
        IntuiVolatileImage i = (IntuiVolatileImage)image;
        Insets in = borders(i.component);
        return in.left == i.left && in.top == i.top && i.width == Math.max(1, i.component.getWidth() - in.left - in.right) &&
               i.height == Math.max(1, i.component.getHeight() - in.top - in.bottom);
    }

    /** Draws the buffer into its component */
    public static void show(VolatileImage image, Graphics g) {
        IntuiVolatileImage i = (IntuiVolatileImage)image;
        g.drawImage(i, i.left, i.top, null);
    }

    /* ----- java.awt.image.VolatileImage ----- */

    public Graphics2D createGraphics() {
        IntuiWindowGfx g = (IntuiWindowGfx)image().getGraphics();
        if(component != null) {
            g.setOrigin(-left, -top);
            Object p = component.getPeer();
            if(p instanceof IntuiComponentPeer) ((IntuiComponentPeer)p).setColors(g);
        }
        return g;
    }

    public BufferedImage getSnapshot() {
        BufferedImage b = new BufferedImage(width, height, BufferedImage.TYPE_INT_RGB);
        Graphics g = b.getGraphics();
        g.drawImage(this, 0, 0, null);
        g.dispose();
        return b;
    }

    public int getWidth() {
        return width;
    }

    public int getHeight() {
        return height;
    }

    public int getWidth(ImageObserver observer) {
        return width;
    }

    public int getHeight(ImageObserver observer) {
        return height;
    }

    public Object getProperty(String name, ImageObserver observer) {
        return UndefinedProperty;
    }

    /** Frees the memory. After that the image can be used again, but is empty. */
    public synchronized void flush() {
        IntuiImage i = image;
        image = null;
        if(i != null) i.free();
    }

    public synchronized int validate(GraphicsConfiguration gc) {
        if(image != null) return IMAGE_OK;
        image();
        return IMAGE_RESTORED;
    }

    public synchronized boolean contentsLost() {
        return image == null;
    }

    public ImageCapabilities getCapabilities() {
        return new ImageCapabilities(true);
    }
}

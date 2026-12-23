/*
 * ViewPort.java
 *
 * Created on 25. Februar 2005, 22:41
 */

package org.jamiga.intuition;

/**
 *
 * @author  peter
 */
public class ViewPort {
    /** Stores the pointer to the viewport */
    int viewPortPtr;
    /** Stores the drawable that this viewport belongs to */
    Drawable drawable;
    
    /**
     * Registers native library
     */
    static {
        System.loadLibrary("jamint");
    }
    
    /**
     * Creates a new instance of ViewPort
     *
     * @param viewPortPtr (int) the pointer to the view port
     * @param drawable (Drawable) the underlying object
     */
    protected ViewPort(int viewPortPtr, Drawable drawable) {
        this.viewPortPtr = viewPortPtr;
        this.drawable = drawable;
    }
    
    /**
     * Returns a new Pen object for this viewport
     *
     * @param r (int) the red component (0-255)
     * @param g (int) the green component (0-255)
     * @param b (int) the blue component (0-255)
     * @return the pen (Pen)
     */
    public Pen getPen(int r, int g, int b) {
        // FindColor() searches the whole colour map and the native call
        // creates a new Pen object, so remember the last 64 colours
        int rgb = ((r & 0xFF) << 16) | ((g & 0xFF) << 8) | (b & 0xFF);
        int slot = (rgb * 0x9E3779B1) >>> 26;
        synchronized (penCache) {
            if (penRGB[slot] == rgb && penCache[slot] != null) return penCache[slot];
        }
        Pen pen = nativeGetPen(viewPortPtr, r, g, b);
        synchronized (penCache) {
            penRGB[slot] = rgb;
            penCache[slot] = pen;
        }
        return pen;
    }

    /**
     * Returns the number of the pen that is closest to a colour
     *
     * @param rgb (int) the colour; the upper 8 bits are ignored
     * @return the pen number (int)
     */
    public int findPen(int rgb) {
        rgb |= 0xFF000000;      // never the 0 of an unused slot
        int slot = (rgb * 0x9E3779B1) >>> 26;
        synchronized (numberRGB) {
            if (numberRGB[slot] == rgb) return number[slot];
        }
        int n = getPen(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255).getPenNumber();
        synchronized (numberRGB) {
            numberRGB[slot] = rgb;
            number[slot] = n;
        }
        return n;
    }

    /** Pen numbers of recently used colours (see findPen) */
    private final int[] numberRGB = new int[64];
    private final int[] number = new int[64];

    /** Pens for recently used colours (see getPen) */
    private final Pen[] penCache = new Pen[64];
    private final int[] penRGB = new int[64];
    
    /**
     * Closes the viewport to make sure that nothing accesses this object
     * anymore
     */
    public void close() {
        this.viewPortPtr = 0;
    }
    
    /* -----------------------------------------------------------
     * Native Methods
     * ----------------------------------------------------------- */
    
    /**
     * Creates the actual pen object based on the rgb values
     *
     * @param viewPortPtr (int) pointer to the viewport
     * @param r (int) red
     * @param g (int) green
     * @param b (int) blue
     * @return the new pen (Pen)
     */
    protected static native Pen nativeGetPen(int viewPortPtr, int r, int g, int b);
}

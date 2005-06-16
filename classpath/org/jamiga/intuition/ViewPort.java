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
        return nativeGetPen(viewPortPtr, r, g, b);
    }
    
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

/*
 * Drawable.java
 *
 * Created on 25. Februar 2005, 21:36
 */

package org.jamiga.intuition;

/**
 * The Drawable interface is an interface that must be implemented by all
 * elements that support drawing into them, such as Screens or Windows#
 *
 * @author  peter
 */
public interface Drawable {
    /**
     * Returns the object's RastPort
     *
     * @return the object's RastPort (RastPort)
     */
    public RastPort getRastPort() throws IntuitionException;
    
    /**
     * Returns the object's ViewPort
     *
     * @return the object's Viewport (ViewPort)
     */
    public ViewPort getViewPort() throws IntuitionException;
    
    /**
     * Returns the width of the drawable object
     *
     * @return the width in pixels (int)
     */
    public int getWidth();
    
    /**
     * Returns the height of the drawable object
     *
     * @return the height in pixels (int)
     */
    public int getHeight();
}

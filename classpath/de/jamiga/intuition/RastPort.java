/*
 * RastPort.java
 *
 * Created on 22. Februar 2005, 20:47
 */

package de.jamiga.intuition;

/**
 *
 * @author  peter
 */
public class RastPort {
    /** This variable stores the rastport pointer */
    int rastPortPtr;
    /** Stores the underlying object */
    Drawable drawable;
    /** Stores the viewport of the underlying object */
    ViewPort viewPort;
    /** Stores the size of the area vector buffer */
    int areaSize;
    /** Stores a pointer to the area vector buffer */
    int areaBuffer = 0;
    /** The pen set in the RastPort, -1 if not known */
    private int currentPen = -1;

    /**
     * For a picture with transparent parts: draws the same into the plane
     * that says which pixels are visible, else null
     */
    private RastPort mask;
    /** Added to a pen: the pixels become transparent (pictures with a mask) */
    public static final int TRANSPARENT = 0x100;
    /** Something was drawn, see isChanged() */
    private boolean changed;
    
    /**
     * Registers native library
     */
    static {
        System.loadLibrary("jamint");
    }
    
    /**
     * Creates a new instance of RastPort
     * 
     * @param rastPortPtr (int) a pointer to the rastport
     * @param win (Window) the underlying window
     */
    protected RastPort(int rastPortPtr, Drawable drawable) throws IntuitionException {
        this.rastPortPtr = rastPortPtr;
        this.drawable = drawable;
        this.viewPort = drawable.getViewPort();
    }

    void setMask(RastPort mask) {
        this.mask = mask;
    }

    public boolean hasMask() {
        return mask != null;
    }

    /** Has something been drawn since setChanged(false)? */
    public boolean isChanged() {
        return changed;
    }

    public void setChanged(boolean changed) {
        this.changed = changed;
    }
    
    /**
     * Sets a new color in the RastPort
     *
     * @param r (int) the red component (0-255)
     * @param g (int) the green component (0-255)
     * @param b (int) the blue component (0-255)
     */
    public synchronized void setColor(int r, int g, int b) {
        if(rastPortPtr == 0) return;
        Pen pen = viewPort.getPen(r, g, b);
        setPen(pen.getPenNumber());
    }
    
    /**
     * Sets a new color in the RastPort
     *
     * @param r (float) the read component (0.0F - 1.0F)
     * @param g (float) the green component (0.0F - 1.0F)
     * @param b (float) the blue component (0.0F - 1.0F)
     */
    public synchronized void setColor(float r, float g, float b) {
        if(rastPortPtr == 0) return;
        Pen pen = viewPort.getPen((int)(r * 255.0F), (int)(g * 255.0F), (int)(b * 255.0F));
        setPen(pen.getPenNumber());
    }
    
    /**
     * Sets a new color in the RastPort
     *
     * @param r (double) the red component (0.0 - 1.0)
     * @param g (double) the green component (0.0 - 1.0)
     * @param b (double) the blue component (0.0 - 1.0)
     */
    public synchronized void setColor(double r, double g, double b) {
        if(rastPortPtr == 0) return;
        Pen pen = viewPort.getPen((int)(r * 255.0), (int)(g * 255.0), (int)(b * 255.0));
        setPen(pen.getPenNumber());
    }
    
    /**
     * Sets a new color in the RastPort
     *
     * @param pen (Pen) the new pen
     */
    public synchronized void setColor(Pen pen) {
        if(rastPortPtr == 0) return;
        setPen(pen.getPenNumber());
    }
    
    /**
     * Moves the rastport to a certain coordinate
     *
     * @param x (int) the new x coordinate
     * @param y (int) the new y coordinate
     */
    public synchronized void move(int x, int y) {
        if(rastPortPtr == 0) return;
        nativeMove(rastPortPtr, x, y);
        if(mask != null) mask.move(x, y);
    }
    
    /**
     * Draws a line to the given coordinates
     *
     * @param x (int)
     * @param y (int)
     */
    public synchronized void draw(int x, int y) {
        if(rastPortPtr == 0) return;
        nativeDraw(rastPortPtr, x, y);
        changed = true;
        if(mask != null) mask.draw(x, y);
    }
    
    /**
     * Draws a line from  a given coordinate to another coordinate
     *
     * @param x1 (int)
     * @param y1 (int)
     * @param x2 (int)
     * @param y2 (int)
     */
    public synchronized void line(int x1, int y1, int x2, int y2) {
        if(rastPortPtr == 0) return;
        nativeMove(rastPortPtr, x1, y1);
        nativeDraw(rastPortPtr, x2, y2);
        changed = true;
        if(mask != null) mask.line(x1, y1, x2, y2);
    }
    
    /**
     * Erases a certain rectangle
     *
     * @param xmin (int)
     * @param ymin (int)
     * @param xmax (int) 
     * @param ymax (int)
     */
    public synchronized void eraseRect(int xmin, int ymin, int xmax, int ymax) {
        if(rastPortPtr == 0) return;
        if(xmin > xmax) {
            int help = xmin;
            xmin = xmax;
            xmax = help;
        }
        
        if(ymin > ymax) {
            int help = ymin;
            ymin = ymax;
            ymax = help;
        }
        
        nativeEraseRect(rastPortPtr, xmin, ymin, xmax, ymax);
        changed = true;
        if(mask != null) {
            // pen 0 is a colour like the others
            mask.rectFill(1, xmin, ymin, xmax, ymax);
            currentPen = -1;
        }
    }
    
    /**
     * This method fills a rectangle
     *
     * @param xmin (int)
     * @param ymin (int)
     * @param xmax (int)
     * @param ymax (int)
     */
    public synchronized void rectFill(int xmin, int ymin, int xmax, int ymax) {
        if(rastPortPtr == 0) return;
        if(xmin > xmax) {
            int help = xmin;
            xmin = xmax;
            xmax = help;
        }
        
        if(ymin > ymax) {
            int help = ymin;
            ymin = ymax;
            ymax = help;
        }
        
        nativeRectFill(rastPortPtr, xmin, ymin, xmax, ymax);
        changed = true;
        if(mask != null) mask.rectFill(xmin, ymin, xmax, ymax);
    }
    
    /**
     * Draws an ellipse
     *
     * @param cx (int)
     * @param cy (int)
     * @param radx (int)
     * @param rady (int)
     */
    public synchronized void drawEllipse(int cx, int cy, int radx, int rady) {
        if(rastPortPtr == 0) return;
        nativeDrawEllipse(rastPortPtr, cx, cy, radx, rady);
        changed = true;
        if(mask != null) mask.drawEllipse(cx, cy, radx, rady);
    }
    
    /**
     * Finds the pen that comes closest to a colour
     *
     * @param r (int) the red component (0-255)
     * @param g (int) the green component (0-255)
     * @param b (int) the blue component (0-255)
     * @return the pen number (int)
     */
    public int findPen(int r, int g, int b) {
        return viewPort.getPen(r, g, b).getPenNumber();
    }

    /**
     * Sets the drawing pen. All programs and controls that draw into a
     * window share its RastPort, so everyone names the pen with each
     * drawing call; the native call is only made when it changes.
     *
     * @param pen (int) the pen number
     */
    public synchronized void setPen(int pen) {
        if(rastPortPtr == 0 || pen == currentPen) return;
        nativeSetColor(rastPortPtr, pen & 0xFF);
        currentPen = pen;
        if(mask != null) mask.setPen((pen & TRANSPARENT) != 0 ? 0 : 1);
    }

    /** Draws a line with a pen */
    public synchronized void line(int pen, int x1, int y1, int x2, int y2) {
        if(rastPortPtr == 0) return;
        if(pen != currentPen) setPen(pen);
        line(x1, y1, x2, y2);
    }

    /** Fills a rectangle (corners included) with a pen */
    public synchronized void rectFill(int pen, int xmin, int ymin, int xmax, int ymax) {
        if(rastPortPtr == 0) return;
        if(pen != currentPen) setPen(pen);
        rectFill(xmin, ymin, xmax, ymax);
    }

    /** Draws connected lines with a pen (see polyDraw) */
    public synchronized void polyDraw(int pen, int[] xy, int nPoints) {
        if(rastPortPtr == 0) return;
        if(pen != currentPen) setPen(pen);
        polyDraw(xy, nPoints);
    }

    /** Draws a text with a pen */
    public synchronized void drawString(int pen, String text, int x, int y) {
        if(rastPortPtr == 0) return;
        if(pen != currentPen) setPen(pen);
        drawString(text, x, y);
    }

    /**
     * Draws a text in a font
     *
     * @param pen (int) the pen
     * @param font (Font) an open font, null: the font of the window
     * @param style (int) see DrawList.font()
     * @param text (String)
     * @param x (int) the left end of its baseline
     * @param y (int)
     */
    public synchronized void drawString(int pen, Font font, int style, String text, int x, int y) {
        if(rastPortPtr == 0) return;
        if(pen != currentPen) setPen(pen);
        nativeDrawStyled(rastPortPtr, font == null ? 0 : font.textFontPtr, style, text, x, y);
        changed = true;
        if(mask != null) mask.drawString(mask.currentPen, font, style, text, x, y);
    }

    /**
     * Draws a control from a list of commands, all at once (not for
     * pictures with a mask)
     *
     * @param list (DrawList) the commands
     */
    public synchronized void paint(DrawList list) {
        if(rastPortPtr == 0) return;
        nativePaint(rastPortPtr, list.list, list.commands, list.texts);
        currentPen = -1;
        changed = true;
    }

    /** Draws a part of a picture */
    public synchronized void drawBitMap(BitMap b, int sx, int sy, int dx, int dy, int w, int h) {
        if(rastPortPtr == 0) return;
        b.draw(rastPortPtr, sx, sy, dx, dy, w, h, mask == null ? BitMap.PIXELS : BitMap.MASKED);
        changed = true;
        if(mask != null) b.draw(mask.rastPortPtr, sx, sy, dx, dy, w, h, BitMap.SHAPE);
    }

    /**
     * Draws a part of a picture in another size
     *
     * @param box (int[]) x1, y1, x2, y2 of the part (x2 and y2 are the
     *                    first pixel after it; x2 < x1: mirrored), x, y,
     *                    width and height here, x1, y1, x2, y2 to clip to
     */
    public synchronized void drawBitMap(BitMap b, int[] box) {
        if(rastPortPtr == 0) return;
        b.drawScaled(rastPortPtr, box, mask == null ? BitMap.PIXELS : BitMap.MASKED);
        changed = true;
        if(mask != null) b.drawScaled(mask.rastPortPtr, box, BitMap.SHAPE);
    }

    /** Copies a rectangle to another place */
    public synchronized void copy(int x, int y, int w, int h, int toX, int toY) {
        if(rastPortPtr == 0) return;
        nativeCopy(rastPortPtr, x, y, w, h, toX, toY);
        changed = true;
        if(mask != null) mask.copy(x, y, w, h, toX, toY);
    }

    /**
     * Moves the content of a rectangle left (dx > 0) or right and up
     * (dy > 0) or down and clears the part that comes free
     */
    public synchronized void scroll(int dx, int dy, int xmin, int ymin, int xmax, int ymax) {
        if(rastPortPtr != 0) nativeScroll(rastPortPtr, dx, dy, xmin, ymin, xmax, ymax);
        changed = true;
    }

    /**
     * All that is drawn from now on turns these planes over: drawn a second
     * time, it is gone again. The caller holds this object's monitor until
     * it has set the bits to 0 again.
     *
     * @param planes (int) a bit for each plane, 0: normal drawing
     */
    public synchronized void setXor(int planes) {
        if(rastPortPtr != 0) nativeSetXor(rastPortPtr, planes);
    }

    /**
     * Limits drawing to a rectangle (corners included). The caller holds
     * this object's monitor from here to clearClip(), so that no other
     * thread draws with the wrong clipping.
     */
    public synchronized void setClip(int xmin, int ymin, int xmax, int ymax) {
        if(rastPortPtr == 0 || xmax < xmin || ymax < ymin) return;
        nativeSetClip(rastPortPtr, xmin, ymin, xmax, ymax);
        if(mask != null) mask.setClip(xmin, ymin, xmax, ymax);
    }

    /** Ends setClip() */
    public synchronized void clearClip() {
        if(rastPortPtr != 0) nativeSetClip(rastPortPtr, 0, 0, -1, -1);
        if(mask != null) mask.clearClip();
    }

    /**
     * This method draws a poligon
     *
     * @param xPoints (int[]) the x Coordinates
     * @param yPoints (int[]) the y Coordinates
     * @param nPoints (int) the number of points to draw
     */
    public synchronized void drawPolygon(int[] xPoints, int[] yPoints, int nPoints) {
        if(rastPortPtr == 0) return;
        nativeMove(rastPortPtr, xPoints[0], yPoints[0]);
        for(int i=1; i<nPoints; i++) {
            nativeDraw(rastPortPtr, xPoints[i], yPoints[i]);
        }
        nativeDraw(rastPortPtr, xPoints[0], yPoints[0]);
        changed = true;
        if(mask != null) mask.drawPolygon(xPoints, yPoints, nPoints);
    }
    
    /**
     * Draws connected lines through a list of points with one native call
     *
     * @param xy (int[]) the points: x0, y0, x1, y1, ...
     * @param nPoints (int) the number of points
     */
    public synchronized void polyDraw(int[] xy, int nPoints) {
        if(rastPortPtr == 0 || nPoints < 1) return;
        nativeMove(rastPortPtr, xy[0], xy[1]);
        if(nPoints > 1) nativePolyDraw(rastPortPtr, xy, nPoints);
        changed = true;
        if(mask != null) mask.polyDraw(xy, nPoints);
    }
    
    /**
     * This method draws a certain String at the given position
     *
     * @param text (String) the text to print
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     */
    public synchronized void drawString(String text, int x, int y) {
        if(rastPortPtr == 0) return;
        nativeDrawString(rastPortPtr, text, x, y);
        changed = true;
        if(mask != null) mask.drawString(text, x, y);
    }
    
    /**
     * This method sets the font int the rastport
     *
     * @param font (Font) the font object
     */
    public synchronized void setFont(Font font) throws IntuitionException {
        if(rastPortPtr == 0) return;
        nativeSetFont(rastPortPtr, font.getTextFontPtr());
    }
    
    /**
     * This method returns the currently set font
     *
     * @return the font object
     */
    public synchronized Font getFont() {
        if(rastPortPtr == 0) return null;
        return nativeGetFont(rastPortPtr);
    }
    
    
    /**
     * Closes the rastport to make sure that nothing gets drawn to a
     * window that has been closed
     */
    public synchronized void close() {
        if(areaBuffer != 0) nativeReleaseAreaBuffer(areaBuffer);
        areaBuffer = 0;
        this.rastPortPtr = 0;
        if(mask != null) mask.close();
    }
    
    /**
     * Initializes the rastport's area fill to a certain size and provides
     * an appropriately sized buffer for vectors
     *
     * @param size (int)
     */
    public synchronized void areaInit(int size) throws AreaException {
        if(rastPortPtr == 0) return;
        if(areaBuffer != 0) nativeReleaseAreaBuffer(areaBuffer);
        this.areaSize = size;
        areaBuffer = nativeAreaInit(this.rastPortPtr, size);
        
        if(areaBuffer == 0) throw new AreaException("Cannot create area buffer");
        if(mask != null) mask.areaInit(size);
    }
    
    /**
     * This method defines a new starting point in the area vector list
     *
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     */
    public synchronized void areaMove(int x, int y) throws AreaException {
        if(rastPortPtr == 0) return;
        if(areaBuffer == 0) throw new AreaException("No buffer defined");
        nativeAreaMove(rastPortPtr, x, y);
        if(mask != null) mask.areaMove(x, y);
    }
    
    /**
     * This method draws a new line into the area vector list
     *
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     */
    public synchronized void areaDraw(int x, int y) throws AreaException {
        if(rastPortPtr == 0) return;
        if(areaBuffer == 0) throw new AreaException("No buffer defined");
        nativeAreaDraw(rastPortPtr, x, y);
        if(mask != null) mask.areaDraw(x, y);
    }
    
    /**
     * This method draws an ellipse into the area vector list
     *
     * @param x (int) the center x coordinate
     * @param y (int) the center y coordinate
     * @param radX (int) the x radius
     * @param radY (int) the y radius
     */
    public synchronized void areaEllipse(int x, int y, int radX, int radY) throws AreaException {
        if(rastPortPtr == 0) return;
        if(areaBuffer == 0) throw new AreaException("No buffer defined");
        nativeAreaEllipse(rastPortPtr, x, y, radX, radY);
        if(mask != null) mask.areaEllipse(x, y, radX, radY);
    }
    
    /**
     * This method initiates the rendering of an area buffer.
     */
    public synchronized void areaEnd() throws AreaException {
        if(rastPortPtr == 0) return;
        if(areaBuffer == 0) throw new AreaException("No buffer defined");
        nativeAreaEnd(rastPortPtr);
        changed = true;
        if(mask != null) mask.areaEnd();
        // The buffers are only needed for one area
        nativeReleaseAreaBuffer(areaBuffer);
        areaBuffer = 0;
    }
    
    /* --------------------------------------------------------------
     * NATIVE METHODS
     * -------------------------------------------------------------- */
    
    /**
     * Sets another color on the RastPort
     *
     * @param rastPortPtr (int)
     * @param r (int)
     * @param g (int)
     * @param b (int)
     */
    protected static native void nativeSetColor(int rastPortPtr, int penNumber);
    
    /**
     * moves the rasport pointer
     *
     * @param rastPortPtr (int)
     * @param x (int)
     * @param y (int)
     */
    protected static native void nativeMove(int rastPortPtr, int x, int y);
    
    /**
     * Draws a line
     *
     * @param rastPortPtr (int)
     * @param x (int)
     * @param y (int)
     */
    protected static native void nativeDraw(int rastPortPtr, int x, int y);
    
    /**
     * Draws connected lines from the current position through the points
     *
     * @param rastPortPtr (int)
     * @param xy (int[]) x0, y0, x1, y1, ...
     * @param nPoints (int)
     */
    protected static native void nativePolyDraw(int rastPortPtr, int[] xy, int nPoints);
    
    /**
     * Erases a certain rectangle
     *
     * @param rastPortPtr (int)
     * @param xmin (int)
     * @param ymin (int)
     * @param xmax (int)
     * @param ymax (int)
     */
    protected static native void nativeEraseRect(int rastPortPtr, int xmin, int ymin, int xmax, int ymax);
    
    /**
     * Flood fills an area, starting at the given coordinates
     *
     * @param rastPortPtr (int)
     * @param mode (int)
     * @param x (int)
     * @param y (int)
     */
    protected static native void nativeFlood(int rastPortPtr, int mode, int x, int y);
    
    /**
     * Draws a filled rectanfle
     *
     * @param rastPortPtr (int)
     * @param xmin (int)
     * @param ymin (int)
     * @param xmax (int)
     * @param ymax (int)
     */
    protected static native void nativeRectFill(int rastPortPtr, int xmin, int ymin, int xmax, int ymax);
    
    /**
     * Draws an ellipse
     *
     * @param rastPortPtr (int)
     * @param cx (int)
     * @param cy (int)
     * @param radx (int)
     * @param rady (int)
     */
    protected static native void nativeDrawEllipse(int rastPortPtr, int cx, int cy, int radx, int rady);
    
    /**
     * Draws a String
     *
     * @param rastPortPtr (int)
     * @param text (String)
     * @param x (int)
     * @param y (int)
     */
    protected static native void nativeDrawString(int rastPortPtr, String text, int x, int y);
    
    /**
     * Changes the font in the rastport
     *
     * @param rastPortPtr (int)
     * @param textFontPtr (int)
     */
    protected static native void nativeSetFont(int rastPortPtr, int textFontPtr);

    /** Draws with COMPLEMENT into these planes only, 0: normally again */
    protected static native void nativeSetXor(int rastPortPtr, int planes);

    /**
     * Draws a text in another font (0: that of the window) and style; the
     * RastPort has its own font again afterwards
     */
    protected static native void nativeDrawStyled(int rastPortPtr, int textFontPtr, int style, String text, int x, int y);
    
    /**
     * Returns the font that is currently selected
     *
     * @param rastPortPtr (int)
     * @return the current Font (Font)
     */
    protected static native Font nativeGetFont(int rastPortPtr);
    
    /**
     * This method releases a previously allocated buffer for areas
     *
     * @param areaBuffer (int) the pointer to the area buffer
     */
    protected static native void nativeReleaseAreaBuffer(int areaBuffer);
    
    /**
     * This method initializes the area info and the area buffer.
     *
     * @param rastPortPtr (int) the pointer to the RastPort structure
     * @param size (int) the number of vectors that should go into the buffer
     * @return the pointer to the buffer (int)
     */
    protected static native int nativeAreaInit(int rastPortPtr, int size);
    
    /**
     * This method defines a new starting point in the area vector buffer
     *
     * @param rastPortPtr (int) the pointer to the RastPort structure
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     */
    protected static native void nativeAreaMove(int rastPortPtr, int x, int y);
    
    /**
     * This method draws a line in the area vector table
     *
     * @param rastPortPtr (int) the pointer to the RastPort structure
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     */
    protected static native void nativeAreaDraw(int rastPortPtr, int x, int y);
    
    /**
     * This method draws an ellipse in the area vector table
     *
     * @param rastPortPtr (int) the pointer to the RastPort structre
     * @param x (int) the center x coordinate
     * @param y (int) the center y coordinate
     * @param radX (int) the radius in x dimension
     * @param radY (int) the radius in y dimension
     */
    protected static native void nativeAreaEllipse(int rastPortPtr, int x, int y, int radX, int radY);
    
    /**
     * This method finalizes and renders the area.
     *
     * @param rastPortPtr (int) the pointer to the RastPort structure
     */
    protected static native void nativeAreaEnd(int rastPortPtr);

    /**
     * Limits drawing to a rectangle, xmax < xmin removes the limit
     */
    protected static native void nativeSetClip(int rastPortPtr, int xmin, int ymin, int xmax, int ymax);

    /**
     * Moves the content of a rectangle
     */
    protected static native void nativeScroll(int rastPortPtr, int dx, int dy, int xmin, int ymin, int xmax, int ymax);

    /**
     * Copies a rectangle to another place
     */
    protected static native void nativeCopy(int rastPortPtr, int x, int y, int w, int h, int toX, int toY);

    /**
     * Carries out the commands of a DrawList
     */
    protected static native void nativePaint(int rastPortPtr, int[] list, int n, String[] texts);
}

/*
 * IntuiWindowGfx.java
 *
 * Created on 13. MŠrz 2005, 11:18
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import org.jamiga.intuition.*;

/**
 * This class replicates an AWT Graphics interface for drawing into windows
 * or screens
 *
 * @author  Peter Werno
 */
public class IntuiWindowGfx extends Graphics {
    /** Stores the underlying drawable object */
    Drawable drawable;
    /** Stores the related rast port */
    RastPort rastPort;
    /** Stores the related viewport */
    ViewPort viewPort;
    /** Stores the current drawing color */
    Color activeColor = Color.BLACK;
    /**
     * Offset added to all coordinates (translate()). In a GimmeZeroZero
     * window the RastPort starts inside the borders, while AWT counts
     * from the top left corner of the window: the offset is minus the
     * border widths there.
     */
    int tx, ty;
    /** The offset of a GimmeZeroZero window itself (without translate()) */
    int tx0, ty0;
    
    /**
     * Creates a new instance of IntuiWindowGfx
     *
     * @param win (Window) the related drawable object
     */
    IntuiWindowGfx(Drawable drawable) {
        this.drawable = drawable;
        try {
            this.rastPort = drawable.getRastPort();
            this.viewPort = drawable.getViewPort();
        }
        catch (Exception e) {}
        if(drawable instanceof org.jamiga.intuition.Window) {
            org.jamiga.intuition.Window win = (org.jamiga.intuition.Window)drawable;
            if(win.isGimmeZeroZero()) {
                tx = tx0 = -win.getLeftBorderWidth();
                ty = ty0 = -win.getTopBorderWidth();
            }
        }
    }

    /** Copies the coordinates with the offset added (or the same array without offset) */
    private static int[] shifted(int[] p, int n, int d) {
        if(d == 0) return p;
        int[] r = new int[n];
        for(int i = 0; i < n; i++) r[i] = p[i] + d;
        return r;
    }
    
    /**
     * Clears a given rectangle
     *
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     */
    public void clearRect(int x, int y, int width, int height) {
        x += tx; y += ty;
        // RectFill() draws nothing at all with a negative corner
        if(x < 0) { width += x; x = 0; }
        if(y < 0) { height += y; y = 0; }
        if(width <= 0 || height <= 0) return;
        this.rastPort.eraseRect(x, y, x+width-1, y+height-1);
    }
    
    public void clipRect(int x, int y, int width, int height) {
        System.out.println("WindowGfx.clipRect");
        // COME BACK !!!!
    }
    
    public void copyArea(int x, int y, int width, int height, int dx, int dy) {
        System.out.println("WindowGfx.copyArea");
        // COME BACK !!!!
    }
    
    /**
     * Returns itself :/
     *
     * @return a graphics object (Graphics)
     */
    public Graphics create() {
        // A copy: translate() on it must not move this one
        IntuiWindowGfx g = new IntuiWindowGfx(drawable);
        g.tx = tx;
        g.ty = ty;
        g.tx0 = tx0;
        g.ty0 = ty0;
        g.activeColor = activeColor;
        return g;
    }
    
    public void dispose() {
        System.out.println("WindowGfx.dispose");
        // COME BACK !!!!
    }
    
    /**
     * Draws an arc at a certain position. An arc is the outline of a circle
     * or ellipse, but limited from an angle start & end point
     *
     * @param x (int) the x coordinate of the top left corner
     * @param y (int) the y coordinate of the top left corner
     * @param width (int) the width of the ellipse that WOULD be there
     * @param height (int) the height of the ellipse that WOULD be there
     * @param startAngle (int)
     * @param arcAngle (int)
     */
    public void drawArc(int x, int y, int width, int height, int startAngle, int arcAngle) {
        int[] xy = arcPoints(x + tx, y + ty, width, height, startAngle, arcAngle, false);
        rastPort.polyDraw(xy, xy.length / 2);
    }

    /**
     * Fills a polygon (RastPort coordinates: x0, y0, x1, y1, ...) with the
     * Amiga's area functions. The polygon is clipped to the drawing area
     * first (Sutherland-Hodgman), because AreaEnd() needs a TmpRas as
     * large as the area and the native side only has one of layer size.
     */
    private void fillArea(int[] xy) {
        int maxX, maxY;
        if(drawable instanceof org.jamiga.intuition.Window && (tx0 != 0 || ty0 != 0)) {
            org.jamiga.intuition.Window win = (org.jamiga.intuition.Window)drawable;
            maxX = win.getWidth() - win.getLeftBorderWidth() - win.getRightBorderWidth() - 1;
            maxY = win.getHeight() - win.getTopBorderWidth() - win.getBottomBorderWidth() - 1;
        }
        else {
            maxX = drawable.getWidth() - 1;
            maxY = drawable.getHeight() - 1;
        }
        if(maxX < 0 || maxY < 0) return;
        int n = xy.length / 2;
        n = clipEdge(xy, n, 0, 0);          // x >= 0
        if(n >= 3) n = clipEdge(xy = clipped, n, 1, maxX);  // x <= maxX
        if(n >= 3) n = clipEdge(xy = clipped, n, 2, 0);     // y >= 0
        if(n >= 3) n = clipEdge(xy = clipped, n, 3, maxY);  // y <= maxY
        if(n < 3) return;
        xy = clipped;
        synchronized(rastPort) {
            try {
                rastPort.areaInit(n + 2);
                rastPort.areaMove(xy[0], xy[1]);
                for(int i = 1; i < n; i++) rastPort.areaDraw(xy[2 * i], xy[2 * i + 1]);
                rastPort.areaEnd();
            }
            catch(IntuitionException ie) {
                // no memory for the area buffers: nothing drawn
            }
        }
    }

    /** Result of clipEdge() */
    private int[] clipped;

    /**
     * Clips a polygon against one edge (0: x >= v, 1: x <= v, 2: y >= v,
     * 3: y <= v); the result goes to "clipped"
     *
     * @return the number of points left
     */
    private int clipEdge(int[] xy, int n, int edge, int v) {
        int[] out = new int[4 * n + 4];
        int k = 0;
        int px = xy[2 * (n - 1)], py = xy[2 * (n - 1) + 1];
        boolean pin = inside(px, py, edge, v);
        for(int i = 0; i < n; i++) {
            int cx = xy[2 * i], cy = xy[2 * i + 1];
            boolean cin = inside(cx, cy, edge, v);
            if(cin != pin) {
                // intersection of the edge (px,py)-(cx,cy) with the line
                if(edge < 2) {
                    out[k++] = v;
                    out[k++] = py + (int)((long)(cy - py) * (v - px) / (cx - px));
                }
                else {
                    out[k++] = px + (int)((long)(cx - px) * (v - py) / (cy - py));
                    out[k++] = v;
                }
            }
            if(cin) {
                out[k++] = cx;
                out[k++] = cy;
            }
            px = cx; py = cy; pin = cin;
        }
        clipped = out;
        return k / 2;
    }

    private static boolean inside(int x, int y, int edge, int v) {
        switch(edge) {
            case 0: return x >= v;
            case 1: return x <= v;
            case 2: return y >= v;
            default: return y <= v;
        }
    }

    /** sin(0..90 degrees) * 16384 */
    private static final short[] SIN = {
        0, 286, 572, 857, 1143, 1428, 1713, 1997, 2280, 2563,
        2845, 3126, 3406, 3686, 3964, 4240, 4516, 4790, 5063, 5334,
        5604, 5872, 6138, 6402, 6664, 6924, 7182, 7438, 7692, 7943,
        8192, 8438, 8682, 8923, 9162, 9397, 9630, 9860, 10087, 10311,
        10531, 10749, 10963, 11174, 11381, 11585, 11786, 11982, 12176, 12365,
        12551, 12733, 12911, 13085, 13255, 13421, 13583, 13741, 13894, 14044,
        14189, 14330, 14466, 14598, 14726, 14849, 14968, 15082, 15191, 15296,
        15396, 15491, 15582, 15668, 15749, 15826, 15897, 15964, 16026, 16083,
        16135, 16182, 16225, 16262, 16294, 16322, 16344, 16362, 16374, 16382,
        16384
    };

    /**
     * Points on an arc, integer arithmetic only (no floating point, which
     * is slow on an Amiga without FPU). Points are about 2 pixels apart.
     *
     * @param withCenter (boolean) start and end at the centre (for fillArc)
     * @return x0, y0, x1, y1, ... (int[])
     */
    private static int[] arcPoints(int x, int y, int width, int height, int startAngle, int arcAngle,
                                   boolean withCenter) {
        int r = Math.max(width, height) / 2;
        int step = r > 0 ? 115 / r : 10;
        if (step < 1) step = 1;
        if (step > 10) step = 10;
        int dir = 1;
        if (arcAngle < 0) {
            dir = -1;
            arcAngle = -arcAngle;
        }
        if (arcAngle > 360) arcAngle = 360;
        int n = arcAngle / step + 2 + (withCenter ? 2 : 0);
        int[] xy = new int[2 * n];
        // centre in half pixels: centerX = x + width / 2.0
        int cx2 = 2 * x + width;
        int cy2 = 2 * y + height;
        int k = 0;
        if (withCenter) {
            xy[k++] = cx2 >> 1;
            xy[k++] = cy2 >> 1;
        }
        // Java angles run counter-clockwise from 3 o'clock, screen y grows downwards
        for (int a = 0; ; a += step) {
            if (a > arcAngle) a = arcAngle;
            // sin and cos from the table, written out here because a method
            // call per point costs more than the rest of the loop
            int d = (startAngle + dir * a) % 360;
            if (d < 0) d += 360;
            int s = d <= 90 ? SIN[d] : d <= 180 ? SIN[180 - d] : d <= 270 ? -SIN[d - 180] : -SIN[360 - d];
            d += 90;
            if (d >= 360) d -= 360;
            int c = d <= 90 ? SIN[d] : d <= 180 ? SIN[180 - d] : d <= 270 ? -SIN[d - 180] : -SIN[360 - d];
            xy[k++] = (cx2 * 16384 + c * width) >> 15;
            xy[k++] = (cy2 * 16384 - s * height) >> 15;
            if (a == arcAngle) break;
        }
        if (withCenter) {
            xy[k++] = cx2 >> 1;
            xy[k++] = cy2 >> 1;
        }
        if (k == xy.length) return xy;
        int[] res = new int[k];
        System.arraycopy(xy, 0, res, 0, k);
        return res;
    }
    
    public boolean drawImage(Image image, int x, int y, java.awt.image.ImageObserver observer) {
        System.out.println("WindowGfx.drawImage");
        // COME BACK !!!!
        return false;
    }
    
    public boolean drawImage(Image image, int x, int y, Color bgcolor, java.awt.image.ImageObserver observer) {
        System.out.println("WindowGfx.drawImage");
        // COME BACK !!!!
        return false;
    }
    
    public boolean drawImage(Image image, int x, int y, int width, int height, java.awt.image.ImageObserver observer) {
        System.out.println("WindowGfx.drawImage");
        // COME BACK !!!!
        return false;
    }
    
    public boolean drawImage(Image image, int x, int y, int width, int height, Color bgcolor, java.awt.image.ImageObserver observer) {
        System.out.println("WindowGfx.drawImage");
        // COME BACK !!!!
        return false;
    }
    
    public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, java.awt.image.ImageObserver observer) {
        System.out.println("WindowGfx.drawImage");
        // COME BACK !!!!
        return false;
    }
    
    public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color bgcolor, java.awt.image.ImageObserver observer) {
        System.out.println("WindowGfx.drawImage");
        // COME BACK !!!!
        return false;
    }
    
    /**
     * Draws a line from one to another point
     *
     * @param x1 (int) x-coordinate start point
     * @param y1 (int) y-coordinate start point
     * @param x2 (int) x-coordinate end point
     * @param y2 (int) y-coordinate end point
     */
    public void drawLine(int x1, int y1, int x2, int y2) {
        this.rastPort.line(x1 + tx, y1 + ty, x2 + tx, y2 + ty);
    }
    
    /**
     * Draws an oval into the window
     *
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     */
    public void drawOval(int x, int y, int width, int height) {
        this.rastPort.drawEllipse(x + tx + width/2, y + ty + height/2, width/2, height/2);
    }
    
    /**
     * Draws a polygon into the window
     *
     * @param xPoints (int[]) the x coordinates
     * @param yPoints (int[]) the y coordinates
     * @param npoints (int) the number of points to draw
     */
    public void drawPolygon(int[] xPoints, int[] yPoints, int npoints) {
        this.rastPort.drawPolygon(shifted(xPoints, npoints, tx), shifted(yPoints, npoints, ty), npoints);
    }
    
    /**
     * Draws a number of lines into the window. Unlike drawPoligon,
     * the object is not "closed", if the last coordinate differs from the
     * first.
     *
     * @param xPoints (int[]) the x coordinates.
     * @param yPoints (int[]) the y coordinates.
     * @param nPoints (int) the number of points to use
     */
    public void drawPolyline(int[] xPoints, int[] yPoints, int npoints) {
        if(npoints > 0) {
            rastPort.move(xPoints[0] + tx, yPoints[0] + ty);
            for(int i=1; i<npoints; i++) {
                rastPort.draw(xPoints[i] + tx, yPoints[i] + ty);
            }
        }
    }
    
    /**
     * This method draws a rectangle with rounded edges.
     *
     * @param x (int) the x coordinate of the top left corner
     * @param y (int) the y coordinate of the top left corner
     * @param width (int) the width of the rectangle
     * @param height (int) the height of the rectangle
     * @param arcWidth (int) the width of the arc of the edges
     * @param arcHeight (int) the height of the arc of the edges
     */
    public void drawRoundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
        
        drawLine(x + arcWidth / 2, y, x + width - 1 - arcWidth / 2, y);
        drawLine(x + arcWidth / 2, y + height - 1, x + width - 1 - arcWidth / 2, y + height - 1);
        drawLine(x, y + arcHeight / 2, x, y + height - 1 - arcHeight / 2);
        drawLine(x + width - 1, y + arcHeight / 2, x + width - 1, y + height - 1 - arcHeight / 2);
        
        this.drawArc(x, y, arcWidth, arcHeight, 90, 90);
        this.drawArc(x, y + height - 1 - arcHeight, arcWidth, arcHeight, 180, 90);
        this.drawArc(x + width - 1 - arcWidth, y, arcWidth, arcHeight, 0, 90);
        this.drawArc(x + width - 1 - arcWidth, y + height - 1 - arcHeight, arcWidth, arcHeight, 270, 90);
    }
    
    /**
     * This method prints a string into the window
     *
     * @param string (String) the string to print
     * @param x (int)
     * @param y (int)
     */
    public void drawString(String string, int x, int y) {
        this.rastPort.drawString(string, x + tx, y + ty);
    }
    
    /**
     * This method prints a text from an attributed character iterator
     * into the window
     *
     * @param ci (AttributedCharacterIterator)
     * @param x (int)
     * @param y (int)
     */
    public void drawString(java.text.AttributedCharacterIterator ci, int x, int y) {
        StringBuffer result = new StringBuffer("");
        for(char c = ci.first(); c != java.text.CharacterIterator.DONE; c = ci.next()) {
            result.append(c);
        }
        this.rastPort.drawString(result.toString(), x + tx, y + ty);
    }
    
    /**
     * This method draws a filled arc (see drawArc for details)
     *
     * @param x (int) the x coordinate of the top left corner
     * @param y (int) the y coordinate of the top left corner
     * @param width (int) the width of the theoretical "Ellipse"
     * @param height (int) the height of the theoretical "Ellipse"
     * @param startAngle (int)
     * @param arcAngle (int)
     */
    public void fillArc(int x, int y, int width, int height, int startAngle, int arcAngle) {
        
        fillArea(arcPoints(x + tx, y + ty, width, height, startAngle, arcAngle, true));
    }
    
    /**
     * This method draws a filled oval at a given position
     *
     * @param x (int) the x coordinate of the left upper corner
     * @param y (int) the y coordinate of the left upper corner
     * @param width (int) the width of the oval
     * @param height (int) the height of the oval
     */
    public void fillOval(int x, int y, int width, int height) {
        fillArea(arcPoints(x + tx, y + ty, width, height, 0, 360, false));
    }
    
    /**
     * This method draws a filled polygon to the window
     *
     * @param xPoints (int[]) the x coordinates of the individual points
     * @param yPoints (int[]) the y coordinates of the individual points
     * @param npoints (int) the number of points to draw
     */
    public void fillPolygon(int[] xPoints, int[] yPoints, int npoints) {
        
        if(npoints < 3) return;
        int[] xy = new int[2 * npoints];
        for(int i = 0; i < npoints; i++) {
            xy[2 * i] = xPoints[i] + tx;
            xy[2 * i + 1] = yPoints[i] + ty;
        }
        fillArea(xy);
    }
    
    /**
     * Draws a filled rectangle into the window
     *
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param  height (int)
     */
    public void fillRect(int x, int y, int width, int height) {
        x += tx; y += ty;
        // RectFill() draws nothing at all with a negative corner
        if(x < 0) { width += x; x = 0; }
        if(y < 0) { height += y; y = 0; }
        if(width <= 0 || height <= 0) return;
        this.rastPort.rectFill(x, y, x+width-1, y+height-1);
    }
    
    /**
     * This method draws a filled rectangle with rounded edges. For details
     * please see drawRoundRect
     *
     * @param x (int) the x coordinate of the top left corner
     * @param y (int) the y coordinate of the top left corner
     * @param width (int) the width of the rectangle
     * @param height (int) the height of the rectangle
     * @param arcWidth (int) the width of the "theoretical" ellipse
     * @param arcHeight (int) the height of the "theoretical" ellipse
     */
    public void fillRoundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
        
        fillOval(x, y, arcWidth, arcHeight);
        fillOval(x + width - arcWidth, y, arcWidth, arcHeight);
        fillOval(x, y + height - arcHeight, arcWidth, arcHeight);
        fillOval(x + width - arcWidth, y + height - arcHeight, arcWidth, arcHeight);
        
        fillRect(x + arcWidth / 2, y, width - arcWidth, height);
        fillRect(x, y + arcHeight / 2, width, height - arcHeight);
    }
    
    public Shape getClip() {
        System.out.println("WindowGfx.getClip");
        // COME BACK !!!!
        return null;
    }
    
    /**
     * Returns the clip rectangle
     *
     * @return the clip (Rectangle)
     */
    public Rectangle getClipBounds() {
        return new Rectangle(0, 0, drawable.getWidth(), drawable.getHeight());
    }
    
    /**
     * Returns the currently selected Color
     *
     * @return the current color (Color)
     */
    public Color getColor() {
        return this.activeColor;
    }
    
    /**
     * Returns the currently active Font
     *
     * @return the font (Font)
     */
    public java.awt.Font getFont() {
        System.out.println("WindowGfx.getFont");
        return null;    // COME BACK !!!!
    }
    
    /**
     * Returns the active font's font metrics
     *
     * @return the font metrics (FontMetrics)
     */
    public FontMetrics getFontMetrics(java.awt.Font font) {
        System.out.println("WindowGfx.getFontMetrics");
        return null;    // COME BACK !!!!
    }
    
    public void setClip(Shape clip) {
        System.out.println("WindowGfx.setClip");
        // COME BACK !!!!
    }
    
    public void setClip(int x, int y, int width, int height) {
        System.out.println("WindowGfx.setClip");
        // COME BACK !!!!
    }
    
    /**
     * Set a new drawing color
     *
     * @param color (Color) the new color
     */
    public void setColor(Color color) {
        this.activeColor = color;
        this.rastPort.setColor(color.getRed(), color.getGreen(), color.getBlue());
    }
    
    public void setFont(java.awt.Font font) {
        System.out.println("WindowGfx.setFont");
        // COME BACK !!!!
    }
    
    public void setPaintMode() {
        System.out.println("WindowGfx.setPaintMode");
        // COME BACK !!!!
    }
    
    public void setXORMode(Color color) {
        System.out.println("WindowGfx.setXORMode");
        // COME BACK !!!!
    }
    
    public void translate(int x, int y) {
        tx += x;
        ty += y;
    }
    
}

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
        return this;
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
        System.out.println("WindowGfx.drawArc");
        
        double sa = (double)startAngle * Math.PI / 180.0;
        double angleStep = Math.PI / 180.0;
        double radX = (double)width / 2.0;
        double radY = (double)height / 2.0;
        double centerX = (double)x + radX;
        double centerY = (double)y + radY;

        if (arcAngle < 0) {
            angleStep = -angleStep;
            arcAngle = -arcAngle;
        }
        
        // Java angles run counter-clockwise from 3 o'clock, screen y grows downwards
        if (arcAngle > 360) arcAngle = 360;
        double dx = centerX + Math.cos(sa) * radX;
        double dy = centerY - Math.sin(sa) * radY;
        rastPort.move((int)dx, (int)dy);
        for(int i=1; i<=arcAngle; i++) {
            sa += angleStep;
            dx = centerX + Math.cos(sa) * radX;
            dy = centerY - Math.sin(sa) * radY;
            rastPort.draw((int)dx, (int)dy);
        }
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
        this.rastPort.line(x1, y1, x2, y2);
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
        this.rastPort.drawEllipse(x + width/2, y + height/2, width/2, height/2);
    }
    
    /**
     * Draws a polygon into the window
     *
     * @param xPoints (int[]) the x coordinates
     * @param yPoints (int[]) the y coordinates
     * @param npoints (int) the number of points to draw
     */
    public void drawPolygon(int[] xPoints, int[] yPoints, int npoints) {
        this.rastPort.drawPolygon(xPoints, yPoints, npoints);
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
        System.out.println("WindowGfx,drawPolyline");
        if(npoints > 0) {
            rastPort.move(xPoints[0], yPoints[0]);
            for(int i=1; i<npoints; i++) {
                rastPort.draw(xPoints[i], yPoints[i]);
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
        System.out.println("WindowGfx.drawRoundRect");
        
        rastPort.line(x + arcWidth / 2, y, x + width - 1 - arcWidth / 2, y);
        rastPort.line(x + arcWidth / 2, y + height - 1, x + width - 1 - arcWidth / 2, y + height - 1);
        rastPort.line(x, y + arcHeight / 2, x, y + height - 1 - arcHeight / 2);
        rastPort.line(x + width - 1, y + arcHeight / 2, x + width - 1, y + height - 1 - arcHeight / 2);
        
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
        this.rastPort.drawString(string, x, y);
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
        this.rastPort.drawString(result.toString(), x, y);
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
        System.out.println("WindowGfx.fillArc");
        
        try {
            double sa = (double)startAngle * Math.PI / 180.0;
            double angleStep = Math.PI / 180.0;
            double radX = (double)width / 2.0;
            double radY = (double)height / 2.0;
            double centerX = (double)x + radX;
            double centerY = (double)y + radY;
            
            if (arcAngle < 0) {
                angleStep = -angleStep;
                arcAngle = -arcAngle;
            }
            if (arcAngle > 360) arcAngle = 360;
            rastPort.areaInit(arcAngle + 4);
            rastPort.areaMove((int)centerX, (int)centerY);
            
            for(int i=0; i<=arcAngle; i++) {
                double dx = centerX + Math.cos(sa) * radX;
                double dy = centerY - Math.sin(sa) * radY;
                rastPort.areaDraw((int)dx, (int)dy);
                sa += angleStep;
            }
            rastPort.areaDraw((int)centerX, (int)centerY);
            
            rastPort.areaEnd();
        }
        catch (IntuitionException ie) {}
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
        System.out.println("WindowGfx.fillOval");
        try {
            rastPort.areaInit(10);
            rastPort.areaEllipse(x + width/2, y + height/2, width/2, height/2);
            rastPort.areaEnd();
        }
        catch(IntuitionException ie) {
            // Do nothing
        }
    }
    
    /**
     * This method draws a filled polygon to the window
     *
     * @param xPoints (int[]) the x coordinates of the individual points
     * @param yPoints (int[]) the y coordinates of the individual points
     * @param npoints (int) the number of points to draw
     */
    public void fillPolygon(int[] xPoints, int[] yPoints, int npoints) {
        System.out.println("WindowGfx.fillPolygon");
        
        try {
            if(npoints > 1) {
                rastPort.areaInit(npoints + 2);
                rastPort.areaMove(xPoints[0], yPoints[0]);
                for(int i=1; i<npoints; i++) {
                    rastPort.areaDraw(xPoints[i], yPoints[i]);
                }
                rastPort.areaDraw(xPoints[0], yPoints[0]);
                rastPort.areaEnd();
            }
        }
        catch (IntuitionException ie) {
            // Do nothing
        }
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
        System.out.println("WindowGfx.fillRoundRect");
        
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
        System.out.println("WindowGfx.translate");
        // COME BACK !!!!
    }
    
}

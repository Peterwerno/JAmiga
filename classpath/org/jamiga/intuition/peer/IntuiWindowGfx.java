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
    /** The pen for activeColor; named with every call, see RastPort.setPen() */
    int pen;
    /** The pen that clearRect() fills with */
    int backPen;
    /** The pen for the text of controls */
    int textPen;
    /**
     * The clip rectangle in RastPort coordinates (corners included), only
     * used while "clipped" is set
     */
    boolean clipped;
    int clipX1, clipY1, clipX2, clipY2;
    /** The component's own area, which setClip() cannot leave (only with "hasArea") */
    private boolean hasArea;
    private int areaX1, areaY1, areaX2, areaY2;
    /** The commands of a control between begin() and end(), else null */
    private DrawList list;
    /** The font set with setFont(); text is drawn in the window's font */
    java.awt.Font font;
    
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
        int[] pens = Screen.workbenchScreen.getDrawPens();
        pen = pens[Screen.PEN_TEXT];
        backPen = pens[Screen.PEN_BACKGROUND];
        textPen = pen;
        if(drawable instanceof org.jamiga.intuition.Window) {
            org.jamiga.intuition.Window win = (org.jamiga.intuition.Window)drawable;
            if(win.isGimmeZeroZero()) {
                tx = tx0 = -win.getLeftBorderWidth();
                ty = ty0 = -win.getTopBorderWidth();
            }
        }
    }

    /**
     * Copies all but the clip rectangle and the font
     */
    private IntuiWindowGfx(IntuiWindowGfx g) {
        drawable = g.drawable;
        rastPort = g.rastPort;
        viewPort = g.viewPort;
        tx0 = g.tx0;
        ty0 = g.ty0;
        tx = g.tx;
        ty = g.ty;
        activeColor = g.activeColor;
        pen = g.pen;
        backPen = g.backPen;
        textPen = g.textPen;
        hasArea = g.hasArea;
        areaX1 = g.areaX1;
        areaY1 = g.areaY1;
        areaX2 = g.areaX2;
        areaY2 = g.areaY2;
    }

    /**
     * Makes the Graphics of a component from that of its container, as
     * long as the program has not changed that one
     *
     * @param c (Component) the component
     * @param g (IntuiWindowGfx) an object to use again, or null
     * @return the Graphics; null when nothing of the component is in sight
     */
    IntuiWindowGfx child(Component c, IntuiWindowGfx g) {
        int x = tx + c.getX(), y = ty + c.getY(), x2 = x + c.getWidth() - 1, y2 = y + c.getHeight() - 1;
        int x1 = x, y1 = y;
        if(hasArea) {
            if(x1 < areaX1) x1 = areaX1;
            if(y1 < areaY1) y1 = areaY1;
            if(x2 > areaX2) x2 = areaX2;
            if(y2 > areaY2) y2 = areaY2;
        }
        if(x1 > x2 || y1 > y2) return null;
        if(g == null) g = new IntuiWindowGfx(this);
        else {
            g.activeColor = activeColor;
            g.pen = pen;
            g.backPen = backPen;
            g.font = null;
        }
        g.tx = x;
        g.ty = y;
        g.areaX1 = g.clipX1 = x1;
        g.areaY1 = g.clipY1 = y1;
        g.areaX2 = g.clipX2 = x2;
        g.areaY2 = g.clipY2 = y2;
        g.hasArea = g.clipped = true;
        if(c.isForegroundSet()) g.setColor(c.getForeground());
        if(c.isBackgroundSet()) g.setBackPen(c.getBackground());
        g.textPen = g.pen;
        return g;
    }

    /* ----- controls: commands that are carried out all at once ----- */

    /** The list that is not in use (the event thread needs only one) */
    private static DrawList spare;

    private static synchronized DrawList takeList() {
        DrawList l = spare;
        spare = null;
        return l == null ? new DrawList() : l;
    }

    /**
     * Starts drawing a part of a control. It is filled with the background
     * colour, and all that is drawn until end() appears at once. Only the
     * methods a control needs work in between: fillRect(), bevel(),
     * label(), line(), ghost() and limit().
     */
    void begin(int x, int y, int width, int height) {
        DrawList l = takeList();
        if(clipped) l.start(tx, ty, clipX1, clipY1, clipX2, clipY2);
        else l.start(tx, ty, 0, 0, 32767, 32767);
        l.region(backPen, x, y, width, height);
        list = l;
    }

    /**
     * Draws this control, which is in the container g, together with it:
     * the commands go to the list that g has begun
     */
    void join(IntuiWindowGfx g, int width, int height) {
        DrawList l = list = g.list;
        l.origin(tx, ty);
        l.clip(clipX1 - tx, clipY1 - ty, clipX2 - clipX1 + 1, clipY2 - clipY1 + 1);
        if(backPen != g.backPen) l.fill(backPen, 0, 0, width, height);
    }

    void end() {
        DrawList l = list;
        list = null;
        rastPort.paint(l);
        spare = l;
    }

    void bevel(int leftTop, int rightBottom, int x, int y, int width, int height) {
        list.bevel(leftTop, rightBottom, x, y, width, height);
    }

    /** A text in a box, see DrawList.text() */
    void label(int p, String s, int flags, int underline, int x, int y, int width, int height) {
        list.text(p, s, flags, underline, x, y, width, height);
    }

    void line(int p, int x1, int y1, int x2, int y2) {
        list.line(p, x1, y1, x2, y2);
    }

    void ghost(int p, int x, int y, int width, int height) {
        list.ghost(p, x, y, width, height);
    }

    /** Limits what follows to a rectangle */
    void limit(int x, int y, int width, int height) {
        // never more than what is in sight
        int x1 = Math.max(x, clipX1 - tx), y1 = Math.max(y, clipY1 - ty);
        int x2 = Math.min(x + width - 1, clipX2 - tx), y2 = Math.min(y + height - 1, clipY2 - ty);
        list.clip(x1, y1, x2 - x1 + 1, y2 - y1 + 1);
    }

    /** Limits this object for good to a rectangle, also after setClip() */
    void limitArea(int x, int y, int width, int height) {
        x += tx;
        y += ty;
        int x2 = x + width - 1, y2 = y + height - 1;
        if(hasArea) {
            if(x < areaX1) x = areaX1;
            if(y < areaY1) y = areaY1;
            if(x2 > areaX2) x2 = areaX2;
            if(y2 > areaY2) y2 = areaY2;
        }
        areaX1 = x;
        areaY1 = y;
        areaX2 = x2;
        areaY2 = y2;
        hasArea = true;
        noClip();
    }

    /**
     * Moves the content of the area left (dx > 0) or right and up (dy > 0)
     * or down
     *
     * @return false when nothing of it would stay: it must be drawn again
     */
    boolean scroll(int dx, int dy) {
        if(!hasArea || areaX1 < 0 || areaY1 < 0) return false;
        if(Math.abs(dx) > areaX2 - areaX1 || Math.abs(dy) > areaY2 - areaY1) return false;
        rastPort.scroll(dx, dy, areaX1, areaY1, areaX2, areaY2);
        return true;
    }

    /**
     * Moves the content of a rectangle up (dy > 0) or down
     *
     * @return false when that is not possible: it must be drawn again
     */
    boolean scroll(int dy, int x, int y, int width, int height) {
        x += tx;
        y += ty;
        int x2 = x + width - 1, y2 = y + height - 1;
        if(x < 0 || y < 0 || where(x, y, x2, y2) != INSIDE) return false;
        rastPort.scroll(0, dy, x, y, x2, y2);
        return true;
    }

    /**
     * Limits this object to a rectangle (RastPort coordinates) in addition
     * to the clip it has already
     */
    private void clipTo(int x1, int y1, int x2, int y2) {
        if(clipped) {
            if(x1 < clipX1) x1 = clipX1;
            if(y1 < clipY1) y1 = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        clipX1 = x1; clipY1 = y1; clipX2 = x2; clipY2 = y2;
        clipped = true;
    }

    /**
     * Makes this the Graphics of a component inside the window
     *
     * @param x (int) position of the component in the window
     * @param y (int)
     * @param x1 (int) its visible part, in window coordinates
     * @param y1 (int)
     * @param x2 (int) right edge, exclusive
     * @param y2 (int) lower edge, exclusive
     */
    void setArea(int x, int y, int x1, int y1, int x2, int y2) {
        areaX1 = x1 + tx;
        areaY1 = y1 + ty;
        areaX2 = x2 + tx - 1;
        areaY2 = y2 + ty - 1;
        hasArea = true;
        tx += x;
        ty += y;
        noClip();
    }

    /** Back to the component's area, or no clip at all in a window */
    private void noClip() {
        clipped = false;
        if(hasArea) clipTo(areaX1, areaY1, areaX2, areaY2);
    }

    /** Results of where() */
    private static final int INSIDE = 0, PARTLY = 1, OUTSIDE = 2;

    /**
     * Compares a drawing's bounding box (RastPort coordinates, corners
     * included) with the clip rectangle. Only drawings that cross its edge
     * need Intuition's clipping, which costs a region for each call.
     */
    private int where(int x1, int y1, int x2, int y2) {
        if(!clipped || (x1 >= clipX1 && y1 >= clipY1 && x2 <= clipX2 && y2 <= clipY2)) return INSIDE;
        if(x1 > clipX2 || y1 > clipY2 || x2 < clipX1 || y2 < clipY1) return OUTSIDE;
        return PARTLY;
    }

    /** Draws connected lines (x0, y0, x1, y1, ... in RastPort coordinates) */
    private void lines(int[] xy) {
        int n = xy.length / 2;
        if(n == 0) return;
        int w = INSIDE;
        if(clipped) {
            int x1 = xy[0], x2 = x1, y1 = xy[1], y2 = y1;
            for(int i = 2; i < xy.length; i += 2) {
                int x = xy[i], y = xy[i + 1];
                if(x < x1) x1 = x; else if(x > x2) x2 = x;
                if(y < y1) y1 = y; else if(y > y2) y2 = y;
            }
            w = where(x1, y1, x2, y2);
        }
        if(w == INSIDE) rastPort.polyDraw(pen, xy, n);
        else if(w == PARTLY) {
            synchronized(rastPort) {
                rastPort.setClip(clipX1, clipY1, clipX2, clipY2);
                rastPort.polyDraw(pen, xy, n);
                rastPort.clearClip();
            }
        }
    }

    /** Interleaves two coordinate arrays and adds the offset */
    private int[] points(int[] xPoints, int[] yPoints, int n, boolean closed) {
        int[] xy = new int[2 * (closed ? n + 1 : n)];
        for(int i = 0; i < n; i++) {
            xy[2 * i] = xPoints[i] + tx;
            xy[2 * i + 1] = yPoints[i] + ty;
        }
        if(closed && n > 0) {
            xy[2 * n] = xy[0];
            xy[2 * n + 1] = xy[1];
        }
        return xy;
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
        int x2 = x + width - 1, y2 = y + height - 1;
        if(clipped) {
            if(x < clipX1) x = clipX1;
            if(y < clipY1) y = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        if(x2 < x || y2 < y) return;
        if(backPen == 0) this.rastPort.eraseRect(x, y, x2, y2);
        else this.rastPort.rectFill(backPen, x, y, x2, y2);
    }
    
    /**
     * Limits drawing to a rectangle, in addition to the current clip
     */
    public void clipRect(int x, int y, int width, int height) {
        clipTo(x + tx, y + ty, x + tx + width - 1, y + ty + height - 1);
    }
    
    /**
     * Copies a rectangle to a place dx to the right and dy below. (Parts of
     * the window that another one covers cannot be copied.)
     */
    public void copyArea(int x, int y, int width, int height, int dx, int dy) {
        int x1 = Math.max(0, x + tx), y1 = Math.max(0, y + ty), x2 = x + tx + width - 1, y2 = y + ty + height - 1;
        // Only what comes out inside of the clip rectangle
        if(clipped) {
            x1 = Math.max(x1, clipX1 - dx);
            y1 = Math.max(y1, clipY1 - dy);
            x2 = Math.min(x2, clipX2 - dx);
            y2 = Math.min(y2, clipY2 - dy);
        }
        x1 = Math.max(x1, -dx);
        y1 = Math.max(y1, -dy);
        x2 = Math.min(x2, drawable.getWidth() - 1);
        y2 = Math.min(y2, drawable.getHeight() - 1);
        if(x1 <= x2 && y1 <= y2) rastPort.copy(x1, y1, x2 - x1 + 1, y2 - y1 + 1, x1 + dx, y1 + dy);
    }
    
    /**
     * Returns itself :/
     *
     * @return a graphics object (Graphics)
     */
    public Graphics create() {
        // A copy: translate() on it must not move this one
        IntuiWindowGfx g = new IntuiWindowGfx(this);
        g.font = font;
        g.clipped = clipped;
        g.clipX1 = clipX1;
        g.clipY1 = clipY1;
        g.clipX2 = clipX2;
        g.clipY2 = clipY2;
        return g;
    }
    
    public void dispose() {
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
        lines(xy);
    }

    /**
     * Fills a polygon (RastPort coordinates: x0, y0, x1, y1, ...) with the
     * Amiga's area functions. The polygon is clipped to the drawing area
     * first (Sutherland-Hodgman), because AreaEnd() needs a TmpRas as
     * large as the area and the native side only has one of layer size.
     */
    private void fillArea(int[] xy) {
        int minX = 0, minY = 0, maxX, maxY;
        if(drawable instanceof org.jamiga.intuition.Window && (tx0 != 0 || ty0 != 0)) {
            org.jamiga.intuition.Window win = (org.jamiga.intuition.Window)drawable;
            maxX = win.getWidth() - win.getLeftBorderWidth() - win.getRightBorderWidth() - 1;
            maxY = win.getHeight() - win.getTopBorderWidth() - win.getBottomBorderWidth() - 1;
        }
        else {
            maxX = drawable.getWidth() - 1;
            maxY = drawable.getHeight() - 1;
        }
        if(clipped) {
            if(clipX1 > minX) minX = clipX1;
            if(clipY1 > minY) minY = clipY1;
            if(clipX2 < maxX) maxX = clipX2;
            if(clipY2 < maxY) maxY = clipY2;
        }
        if(maxX < minX || maxY < minY) return;
        int n = xy.length / 2;
        n = clipEdge(xy, n, 0, minX);       // x >= minX
        if(n >= 3) n = clipEdge(xy = clipResult, n, 1, maxX);  // x <= maxX
        if(n >= 3) n = clipEdge(xy = clipResult, n, 2, minY);  // y >= minY
        if(n >= 3) n = clipEdge(xy = clipResult, n, 3, maxY);  // y <= maxY
        if(n < 3) return;
        xy = clipResult;
        synchronized(rastPort) {
            rastPort.setPen(pen);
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
    private int[] clipResult;

    /**
     * Clips a polygon against one edge (0: x >= v, 1: x <= v, 2: y >= v,
     * 3: y <= v); the result goes to "clipResult"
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
        clipResult = out;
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
    
    /**
     * Returns the picture to draw, null when it is not loaded yet: then the
     * observer (mostly the component, which draws itself again) gets to know
     * when it is
     */
    private static BitMap picture(Image image, java.awt.image.ImageObserver observer) {
        if(image == null) return null;
        IntuiImage i = IntuiImage.of(image);
        i.prepare(observer);
        return i.picture();
    }

    /**
     * Draws a part of a picture. The rows and columns of the picture that
     * the clip rectangle hides are left out: no need for a region.
     *
     * @param b (BitMap) the picture
     * @param x (int) where its top left corner is (RastPort coordinates)
     * @param y (int)
     * @param color (Color) for its transparent pixels, or null
     */
    private void draw(BitMap b, int x, int y, Color color) {
        int x1 = x, y1 = y, x2 = x + b.getWidth() - 1, y2 = y + b.getHeight() - 1;
        if(color != null) fillPen(penFor(color), Math.max(0, x1), Math.max(0, y1), x2, y2);
        if(clipped) {
            if(x1 < clipX1) x1 = clipX1;
            if(y1 < clipY1) y1 = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        if(x1 < 0) x1 = 0;
        if(y1 < 0) y1 = 0;
        if(x1 > x2 || y1 > y2) return;
        rastPort.drawBitMap(b, x1 - x, y1 - y, x1, y1, x2 - x1 + 1, y2 - y1 + 1);
    }

    private int penFor(Color c) {
        return rastPort.findPen(c.getRed(), c.getGreen(), c.getBlue());
    }

    /** One that was made for a single drawImage() is not needed any more */
    private static void drawn(Image image, BitMap b) {
        if(!(image instanceof IntuiImage)) b.close();
    }

    private static boolean complete(Image image) {
        return (IntuiImage.check(image) & java.awt.image.ImageObserver.ALLBITS) != 0;
    }

    public boolean drawImage(Image image, int x, int y, java.awt.image.ImageObserver observer) {
        return drawImage(image, x, y, null, observer);
    }

    /**
     * Draws an image
     *
     * @param image (Image)
     * @param x (int)
     * @param y (int)
     * @param bgcolor (Color) for its transparent pixels, or null
     * @param observer (ImageObserver) learns when more of it is loaded
     * @return false when it is not complete yet
     */
    public boolean drawImage(Image image, int x, int y, Color bgcolor, java.awt.image.ImageObserver observer) {
        if(image == null) return true;
        BitMap b = picture(image, observer);
        if(b == null) return false;
        draw(b, x + tx, y + ty, bgcolor);
        drawn(image, b);
        return complete(image);
    }

    public boolean drawImage(Image image, int x, int y, int width, int height, java.awt.image.ImageObserver observer) {
        return drawImage(image, x, y, width, height, null, observer);
    }

    /** Draws an image in another size; -1: in proportion */
    public boolean drawImage(Image image, int x, int y, int width, int height, Color bgcolor, java.awt.image.ImageObserver observer) {
        if(image == null || width == 0 || height == 0) return true;
        BitMap b = picture(image, observer);
        if(b == null) return false;
        int w = b.getWidth(), h = b.getHeight();
        if(width < 0 && height < 0) {
            width = w;
            height = h;
        }
        else if(width < 0) width = Math.max(1, w * height / h);
        else if(height < 0) height = Math.max(1, h * width / w);
        if(width == w && height == h) draw(b, x + tx, y + ty, bgcolor);
        else drawPart(b, x, y, x + width, y + height, 0, 0, w, h, bgcolor);
        drawn(image, b);
        return complete(image);
    }

    public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, java.awt.image.ImageObserver observer) {
        return drawImage(image, dx1, dy1, dx2, dy2, sx1, sy1, sx2, sy2, null, observer);
    }

    /**
     * Draws the part of an image between two corners into the box between
     * two others; the image is mirrored when they are the other way round
     */
    public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color bgcolor, java.awt.image.ImageObserver observer) {
        if(image == null || dx1 == dx2 || dy1 == dy2) return true;
        BitMap b = picture(image, observer);
        if(b == null) return false;
        drawPart(b, dx1, dy1, dx2, dy2, sx1, sy1, sx2, sy2, bgcolor);
        drawn(image, b);
        return complete(image);
    }

    private void drawPart(BitMap b, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color color) {
        int t;
        if(dx1 > dx2) { t = dx1; dx1 = dx2; dx2 = t; t = sx1; sx1 = sx2; sx2 = t; }
        if(dy1 > dy2) { t = dy1; dy1 = dy2; dy2 = t; t = sy1; sy1 = sy2; sy2 = t; }
        // Only what the image has: a part outside of it moves the box
        int w = b.getWidth(), h = b.getHeight();
        if(sx1 < 0 || sx2 < 0 || sx1 > w || sx2 > w) {
            int d = dx2 - dx1, s = sx2 - sx1, x = dx1;
            if(s == 0) return;
            int a = limit(sx1, w), e = limit(sx2, w);
            dx1 = x + (int)((long)(a - sx1) * d / s);
            dx2 = x + (int)((long)(e - sx1) * d / s);
            sx1 = a;
            sx2 = e;
        }
        if(sy1 < 0 || sy2 < 0 || sy1 > h || sy2 > h) {
            int d = dy2 - dy1, s = sy2 - sy1, y = dy1;
            if(s == 0) return;
            int a = limit(sy1, h), e = limit(sy2, h);
            dy1 = y + (int)((long)(a - sy1) * d / s);
            dy2 = y + (int)((long)(e - sy1) * d / s);
            sy1 = a;
            sy2 = e;
        }
        if(sx1 == sx2 || sy1 == sy2 || dx1 >= dx2 || dy1 >= dy2) return;
        dx1 += tx;
        dy1 += ty;
        dx2 += tx;
        dy2 += ty;
        if(color != null) fillPen(penFor(color), Math.max(0, dx1), Math.max(0, dy1), dx2 - 1, dy2 - 1);
        int x1 = 0, y1 = 0, x2 = drawable.getWidth() - 1, y2 = drawable.getHeight() - 1;
        if(clipped) {
            if(x1 < clipX1) x1 = clipX1;
            if(y1 < clipY1) y1 = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        if(dx2 - dx1 == sx2 - sx1 && dy2 - dy1 == sy2 - sy1) {
            // The same size
            if(x1 < dx1) x1 = dx1;
            if(y1 < dy1) y1 = dy1;
            if(x2 >= dx2) x2 = dx2 - 1;
            if(y2 >= dy2) y2 = dy2 - 1;
            if(x1 <= x2 && y1 <= y2)
                rastPort.drawBitMap(b, sx1 + x1 - dx1, sy1 + y1 - dy1, x1, y1, x2 - x1 + 1, y2 - y1 + 1);
            return;
        }
        rastPort.drawBitMap(b, new int[] { sx1, sy1, sx2, sy2, dx1, dy1, dx2 - dx1, dy2 - dy1, x1, y1, x2, y2 });
    }

    private static int limit(int v, int max) {
        return v < 0 ? 0 : v > max ? max : v;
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
        x1 += tx; y1 += ty; x2 += tx; y2 += ty;
        int w = clipped ? where(Math.min(x1, x2), Math.min(y1, y2), Math.max(x1, x2), Math.max(y1, y2)) : INSIDE;
        if(w == INSIDE) this.rastPort.line(pen, x1, y1, x2, y2);
        else if(w == PARTLY) {
            synchronized(rastPort) {
                rastPort.setClip(clipX1, clipY1, clipX2, clipY2);
                rastPort.line(pen, x1, y1, x2, y2);
                rastPort.clearClip();
            }
        }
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
        x += tx; y += ty;
        int w = where(x, y, x + width, y + height);
        if(w == OUTSIDE) return;
        synchronized(rastPort) {
            if(w == PARTLY) rastPort.setClip(clipX1, clipY1, clipX2, clipY2);
            rastPort.setPen(pen);
            rastPort.drawEllipse(x + width/2, y + height/2, width/2, height/2);
            if(w == PARTLY) rastPort.clearClip();
        }
    }
    
    /**
     * Draws a polygon into the window
     *
     * @param xPoints (int[]) the x coordinates
     * @param yPoints (int[]) the y coordinates
     * @param npoints (int) the number of points to draw
     */
    public void drawPolygon(int[] xPoints, int[] yPoints, int npoints) {
        lines(points(xPoints, yPoints, npoints, true));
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
        lines(points(xPoints, yPoints, npoints, false));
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
        x += tx; y += ty;
        int w = INSIDE;
        if(clipped) {
            int[] m = org.jamiga.intuition.Font.getDefaultMetrics();
            w = where(x, y - m[1], x + IntuiFontMetrics.width(string) - 1, y - m[1] + m[0] - 1);
        }
        if(w == INSIDE) this.rastPort.drawString(pen, string, x, y);
        else if(w == PARTLY) {
            synchronized(rastPort) {
                rastPort.setClip(clipX1, clipY1, clipX2, clipY2);
                rastPort.drawString(pen, string, x, y);
                rastPort.clearClip();
            }
        }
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
        drawString(result.toString(), x, y);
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
        if(list != null) {
            list.fill(pen, x, y, width, height);
            return;
        }
        x += tx; y += ty;
        // RectFill() draws nothing at all with a negative corner
        if(x < 0) { width += x; x = 0; }
        if(y < 0) { height += y; y = 0; }
        fillPen(pen, x, y, x + width - 1, y + height - 1);
    }

    /** Fills a rectangle in RastPort coordinates (corners included) */
    private void fillPen(int p, int x1, int y1, int x2, int y2) {
        if(clipped) {
            if(x1 < clipX1) x1 = clipX1;
            if(y1 < clipY1) y1 = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        if(x2 < x1 || y2 < y1) return;
        this.rastPort.rectFill(p, x1, y1, x2, y2);
    }

    /** Sets the colour for clearRect() */
    void setBackPen(Color color) {
        if(color != null) backPen = rastPort.findPen(color.getRed(), color.getGreen(), color.getBlue());
    }

    /** Uses a pen number directly (controls draw with the screen's pens) */
    void setPen(int p) {
        this.pen = p;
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
    
    /**
     * Returns the clip (always a rectangle), null when there is none
     */
    public Shape getClip() {
        return clipped ? getClipBounds() : null;
    }
    
    /**
     * Returns the clip rectangle; without a clip, the whole window
     *
     * @return the clip (Rectangle)
     */
    public Rectangle getClipBounds() {
        if(!clipped) return new Rectangle(tx0 - tx, ty0 - ty, drawable.getWidth(), drawable.getHeight());
        return new Rectangle(clipX1 - tx, clipY1 - ty, Math.max(0, clipX2 - clipX1 + 1), Math.max(0, clipY2 - clipY1 + 1));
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
        if(font == null) font = new java.awt.Font("Dialog", java.awt.Font.PLAIN, 12);
        return font;
    }
    
    /**
     * Returns the active font's font metrics
     *
     * @return the font metrics (FontMetrics)
     */
    public FontMetrics getFontMetrics(java.awt.Font font) {
        return new IntuiFontMetrics(font);
    }
    
    /**
     * Sets the clip to the bounds of a shape, null removes it
     */
    public void setClip(Shape clip) {
        if(clip == null) noClip();
        else {
            Rectangle r = clip.getBounds();
            setClip(r.x, r.y, r.width, r.height);
        }
    }
    
    public void setClip(int x, int y, int width, int height) {
        noClip();
        clipTo(x + tx, y + ty, x + tx + width - 1, y + ty + height - 1);
    }
    
    /**
     * Set a new drawing color
     *
     * @param color (Color) the new color
     */
    public void setColor(Color color) {
        if(color == null) return;
        this.activeColor = color;
        this.pen = this.rastPort.findPen(color.getRed(), color.getGreen(), color.getBlue());
    }
    
    /**
     * Remembers the font. Text is still drawn in the window's font.
     */
    public void setFont(java.awt.Font font) {
        // COME BACK !!!!
        if(font != null) this.font = font;
    }
    
    public void setPaintMode() {
        // COME BACK !!!!
    }
    
    public void setXORMode(Color color) {
        // COME BACK !!!!
    }
    
    public void translate(int x, int y) {
        tx += x;
        ty += y;
    }
    
}

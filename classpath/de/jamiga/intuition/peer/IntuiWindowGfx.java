/*
 * IntuiWindowGfx.java
 *
 * Created on 13. MŠrz 2005, 11:18
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.geom.AffineTransform;
import de.jamiga.intuition.*;

/**
 * This class replicates an AWT Graphics interface for drawing into windows
 * or screens
 *
 * @author  Peter Werno
 */
public class IntuiWindowGfx extends Graphics2D {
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
    /** Where the component starts: 0, 0 of setTransform() */
    private int originX, originY;
    /** Only when a program needs more than Graphics, see two() */
    private Drawing2D two;
    /** setXORMode(): the pen for the other colour, -1: normal drawing */
    private int xorPen = -1;
    /** The colour cannot be seen at all */
    private boolean hidden;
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

    /** Collects what is drawn, null: draw at once */
    private Recorder recorder;
    /** The font set with setFont(), null: Dialog 12 */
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
        if(drawable instanceof de.jamiga.intuition.Window) {
            de.jamiga.intuition.Window win = (de.jamiga.intuition.Window)drawable;
            if(win.isGimmeZeroZero()) {
                tx = tx0 = originX = -win.getLeftBorderWidth();
                ty = ty0 = originY = -win.getTopBorderWidth();
            }
        }
    }

    /**
     * Copies all but the clip rectangle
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
        recorder = g.recorder;
        font = g.font;
        originX = g.originX;
        originY = g.originY;
        xorPen = g.xorPen;
        hidden = g.hidden;
        if(g.two != null) two = new Drawing2D(this, g.two);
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
            g.font = font;
            g.two = null;
            g.xorPen = -1;
            g.hidden = false;
        }
        g.tx = g.originX = x;
        g.ty = g.originY = y;
        g.areaX1 = g.clipX1 = x1;
        g.areaY1 = g.clipY1 = y1;
        g.areaX2 = g.clipX2 = x2;
        g.areaY2 = g.clipY2 = y2;
        g.hasArea = g.clipped = true;
        if(c.isFontSet()) g.font = c.getFont();
        if(c.isForegroundSet()) g.setColor(c.getForeground());
        if(c.isBackgroundSet()) g.setBackPen(c.getBackground());
        g.textPen = g.pen;
        return g;
    }

    /* ----- controls: commands that are carried out all at once ----- */

    /** The list that is not in use (the event thread needs only one) */
    private static DrawList spare;

    static synchronized DrawList takeList() {
        DrawList l = spare;
        spare = null;
        return l == null ? new DrawList() : l;
    }

    static void giveList(DrawList l) {
        spare = l;
    }

    /**
     * Collects what is drawn with a Graphics from now on, until
     * endPaint(), and draws it at once then
     *
     * @return false if that is not possible or somebody does it already
     */
    public static boolean beginPaint(Graphics graphics) {
        if(!(graphics instanceof IntuiWindowGfx)) return false;
        IntuiWindowGfx g = (IntuiWindowGfx)graphics;
        if(g.recorder != null || g.list != null || g.rastPort.hasMask()) return false;
        int x1 = 0, y1 = 0, x2 = g.drawable.getWidth() - 1, y2 = g.drawable.getHeight() - 1;
        if(g.clipped) {
            if(g.clipX1 > x1) x1 = g.clipX1;
            if(g.clipY1 > y1) y1 = g.clipY1;
            if(g.clipX2 < x2) x2 = g.clipX2;
            if(g.clipY2 < y2) y2 = g.clipY2;
        }
        if(x1 > x2 || y1 > y2) return false;
        g.recorder = new Recorder(g.rastPort, x1, y1, x2, y2);
        return true;
    }

    /** Draws what was collected since beginPaint() returned true */
    public static void endPaint(Graphics graphics) {
        IntuiWindowGfx g = (IntuiWindowGfx)graphics;
        Recorder r = g.recorder;
        g.recorder = null;
        if(r != null) r.end();
    }

    /** Forgets what was collected since beginPaint() returned true */
    public static void dropPaint(Graphics graphics) {
        IntuiWindowGfx g = (IntuiWindowGfx)graphics;
        Recorder r = g.recorder;
        g.recorder = null;
        if(r != null) r.drop();
    }

    /** For what must be drawn at once */
    private void flush() {
        if(recorder != null) recorder.flush();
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
        listFont(list, font);
        list.text(p, s, flags, underline, x, y, width, height);
    }

    /** The font for the texts that go to a list from now on */
    static void listFont(DrawList l, java.awt.Font font) {
        Face face = IntuiFontPeer.face(font);
        if(face == null) l.font(null, 0);
        else l.font(face.font, face.style);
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
        flush();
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
        flush();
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
        originX = tx += x;
        originY = ty += y;
        noClip();
    }

    /** 0, 0 is here from now on, also after setTransform() */
    void setOrigin(int x, int y) {
        originX = tx = x;
        originY = ty = y;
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
    void lines(int[] xy) {
        int n = xy.length / 2;
        if(n == 0 || hidden) return;
        if(recording()) {
            for(int i = 0; i + 3 < xy.length; i += 2) recorder.line(this, pen, xy[i], xy[i + 1], xy[i + 2], xy[i + 3]);
            return;
        }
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
        if(w == OUTSIDE) return;
        synchronized(rastPort) {
            prepare(w);
            rastPort.polyDraw(pen, xy, n);
            restore(w);
        }
    }

    /** Goes the next command to the recorder? What it has is drawn if not. */
    private boolean recording() {
        if(recorder == null) return false;
        if(xorPen < 0) return true;
        recorder.flush();
        return false;
    }

    /** Before drawing at once, w: where(). The caller holds the monitor of rastPort. */
    private void prepare(int w) {
        if(w == PARTLY) rastPort.setClip(clipX1, clipY1, clipX2, clipY2);
        if(xorPen >= 0) rastPort.setXor((pen ^ xorPen) & 0xFF);
    }

    private void restore(int w) {
        if(xorPen >= 0) rastPort.setXor(0);
        if(w == PARTLY) rastPort.clearClip();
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
        if(isTurned()) {
            Paint p = getPaint();
            setColor(two.background);
            two.fill(new Rectangle(x, y, width, height));
            setPaint(p);
            return;
        }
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
        if(recorder != null) recorder.fill(backPen, x, y, x2, y2);
        else if(backPen == 0) this.rastPort.eraseRect(x, y, x2, y2);
        else this.rastPort.rectFill(backPen, x, y, x2, y2);
    }
    
    /**
     * Limits drawing to a rectangle, in addition to the current clip
     */
    public void clipRect(int x, int y, int width, int height) {
        if(isTurned()) {
            Rectangle r = two.toDevice(x, y, width, height);
            clipTo(r.x, r.y, r.x + r.width - 1, r.y + r.height - 1);
            return;
        }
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
        flush();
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
        if(isSpecial()) {
            two.draw(new java.awt.geom.Arc2D.Float(x, y, width, height, startAngle, arcAngle, java.awt.geom.Arc2D.OPEN));
            return;
        }
        int[] xy = arcPoints(x + tx, y + ty, width, height, startAngle, arcAngle, false);
        lines(xy);
    }

    /**
     * Fills a polygon (RastPort coordinates: x0, y0, x1, y1, ...) with the
     * Amiga's area functions. The polygon is clipped to the drawing area
     * first (Sutherland-Hodgman), because AreaEnd() needs a TmpRas as
     * large as the area and the native side only has one of layer size.
     */
    void fillArea(int[] xy) {
        if(hidden) return;
        if(painting()) {
            fillAreas(new int[][] { xy }, false);
            return;
        }
        Rectangle all = deviceClip();
        if(all.isEmpty()) return;
        int n = xy.length / 2;
        if(n >= 3) n = clipEdge(xy, n, 0, all.x);                                // x >= minimum
        if(n >= 3) n = clipEdge(xy = clipResult, n, 1, all.x + all.width - 1);   // x <= maximum
        if(n >= 3) n = clipEdge(xy = clipResult, n, 2, all.y);
        if(n >= 3) n = clipEdge(xy = clipResult, n, 3, all.y + all.height - 1);
        if(n < 3) return;
        xy = clipResult;
        flush();
        synchronized(rastPort) {
            prepare(INSIDE);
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
            restore(INSIDE);
        }
    }

    /** Not one colour but a gradient or a pattern is used */
    private boolean painting() {
        return two != null && two.paint != null && xorPen < 0;
    }

    /**
     * Fills several polygons at once, row by row
     *
     * @param areas (int[][]) polygons in RastPort coordinates
     * @param evenOdd (boolean) what is inside of two of them is a hole;
     *                          false: only if they go round it in opposite
     *                          directions
     */
    void fillAreas(int[][] areas, boolean evenOdd) {
        Rectangle all = deviceClip();
        int top = Integer.MAX_VALUE, bottom = Integer.MIN_VALUE, sum = 0;
        int left = Integer.MAX_VALUE, right = Integer.MIN_VALUE;
        for(int i = 0; i < areas.length; i++) {
            int[] xy = areas[i];
            for(int k = 1; k < xy.length; k += 2) {
                if(xy[k] < top) top = xy[k];
                if(xy[k] > bottom) bottom = xy[k];
                if(xy[k - 1] < left) left = xy[k - 1];
                if(xy[k - 1] > right) right = xy[k - 1];
            }
            sum += xy.length / 2;
        }
        top = Math.max(top, all.y);
        bottom = Math.min(bottom, all.y + all.height);
        int[] cross = new int[sum];
        Rectangle part = null;
        if(painting()) {
            part = new Rectangle(left, top, right - left, bottom - top).intersection(all);
            if(part.isEmpty()) return;
            if(!two.startPaint(part)) part = null;
        }
        for(int y = top; y < bottom; y++) {
            // Where the middle of the row crosses the edges, times two and
            // with the direction in the lowest bit
            int n = 0;
            for(int i = 0; i < areas.length; i++) {
                int[] xy = areas[i];
                int l = xy.length;
                if(l < 6) continue;
                int ax = xy[l - 2], ay = xy[l - 1];
                for(int k = 0; k < l; k += 2) {
                    int bx = xy[k], by = xy[k + 1];
                    if((ay <= y) != (by <= y)) {
                        int x = ax + (int)((long)(2 * (y - ay) + 1) * (bx - ax) / (2 * (by - ay)));
                        int v = x << 1 | (by > ay ? 1 : 0), p = n++;
                        for(; p > 0 && cross[p - 1] > v; p--) cross[p] = cross[p - 1];
                        cross[p] = v;
                    }
                    ax = bx;
                    ay = by;
                }
            }
            int inside = 0;
            for(int k = 0; k + 1 < n; k++) {
                if(evenOdd) inside ^= 1;
                else inside += (cross[k] & 1) != 0 ? 1 : -1;
                int x1 = cross[k] >> 1, x2 = (cross[k + 1] >> 1) - 1;
                if(inside == 0 || x1 > x2) continue;
                if(part == null) fillPen(pen, Math.max(0, x1), y, x2, y);
                else {
                    x1 = Math.max(x1, part.x);
                    x2 = Math.min(x2, part.x + part.width - 1);
                    if(x1 <= x2) two.paintInto(new Rectangle(x1, y, x2 - x1 + 1, 1));
                }
            }
        }
        if(part != null) two.endPaint();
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
        if(image instanceof java.awt.image.BufferedImage) return BufferedPicture.of((java.awt.image.BufferedImage)image).picture();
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
        if(color != null) fillPen(penOf(color), Math.max(0, x1), Math.max(0, y1), x2, y2);
        if(clipped) {
            if(x1 < clipX1) x1 = clipX1;
            if(y1 < clipY1) y1 = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        if(x1 < 0) x1 = 0;
        if(y1 < 0) y1 = 0;
        if(x1 > x2 || y1 > y2) return;
        if(recording() && recorder.picture(this, b, 0, 0, b.getWidth(), b.getHeight(), x, y, b.getWidth(), b.getHeight())) return;
        flush();
        rastPort.drawBitMap(b, x1 - x, y1 - y, x1, y1, x2 - x1 + 1, y2 - y1 + 1);
    }

    int penOf(Color c) {
        return rastPort.findPen(c.getRed(), c.getGreen(), c.getBlue());
    }

    /** One that was made for a single drawImage() is not needed any more */
    private static void drawn(Image image, BitMap b) {
        if(!(image instanceof IntuiImage) && !(image instanceof java.awt.image.BufferedImage) &&
           !(image instanceof IntuiVolatileImage)) b.close();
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
        if(isTurned()) two.drawImage(b, x, y, b.getWidth(), b.getHeight(), 0, 0, b.getWidth(), b.getHeight(), bgcolor);
        else draw(b, x + tx, y + ty, bgcolor);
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
        if(isTurned()) two.drawImage(b, x, y, width, height, 0, 0, w, h, bgcolor);
        else if(width == w && height == h) draw(b, x + tx, y + ty, bgcolor);
        else drawPart(b, x + tx, y + ty, x + tx + width, y + ty + height, 0, 0, w, h, bgcolor);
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
        if(isTurned()) two.drawImage(b, dx1, dy1, dx2 - dx1, dy2 - dy1, sx1, sy1, sx2, sy2, bgcolor);
        else drawPart(b, dx1 + tx, dy1 + ty, dx2 + tx, dy2 + ty, sx1, sy1, sx2, sy2, bgcolor);
        drawn(image, b);
        return complete(image);
    }

    /** Draws a part of a picture into a box between two corners (RastPort coordinates) */
    void drawPart(BitMap b, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color color) {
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
        if(color != null) fillPen(penOf(color), Math.max(0, dx1), Math.max(0, dy1), dx2 - 1, dy2 - 1);
        if(recording() && recorder.picture(this, b, sx1, sy1, sx2, sy2, dx1, dy1, dx2 - dx1, dy2 - dy1)) return;
        int x1 = 0, y1 = 0, x2 = drawable.getWidth() - 1, y2 = drawable.getHeight() - 1;
        if(clipped) {
            if(x1 < clipX1) x1 = clipX1;
            if(y1 < clipY1) y1 = clipY1;
            if(x2 > clipX2) x2 = clipX2;
            if(y2 > clipY2) y2 = clipY2;
        }
        flush();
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
        if(isSpecial()) {
            two.draw(new java.awt.geom.Line2D.Float(x1, y1, x2, y2));
            return;
        }
        if(hidden) return;
        x1 += tx; y1 += ty; x2 += tx; y2 += ty;
        if(recording()) {
            if(x1 == x2 || y1 == y2) fillPen(pen, Math.min(x1, x2), Math.min(y1, y2), Math.max(x1, x2), Math.max(y1, y2));
            else recorder.line(this, pen, x1, y1, x2, y2);
            return;
        }
        int w = clipped ? where(Math.min(x1, x2), Math.min(y1, y2), Math.max(x1, x2), Math.max(y1, y2)) : INSIDE;
        if(w == OUTSIDE) return;
        synchronized(rastPort) {
            prepare(w);
            rastPort.line(pen, x1, y1, x2, y2);
            restore(w);
        }
    }
    
    /** Draws the outline of a rectangle, width + 1 pixels wide and height + 1 high */
    public void drawRect(int x, int y, int width, int height) {
        if(width < 0 || height < 0) return;
        if(isSpecial()) {
            two.draw(new Rectangle(x, y, width, height));
            return;
        }
        if(width < 2 || height < 2) {
            fillRect(x, y, width + 1, height + 1);
            return;
        }
        fillRect(x, y, width + 1, 1);
        fillRect(x, y + height, width + 1, 1);
        fillRect(x, y + 1, 1, height - 1);
        fillRect(x + width, y + 1, 1, height - 1);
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
        if(isSpecial()) {
            two.draw(new java.awt.geom.Ellipse2D.Float(x, y, width, height));
            return;
        }
        if(hidden) return;
        if(recording()) {
            drawArc(x, y, width, height, 0, 360);
            return;
        }
        x += tx; y += ty;
        int w = where(x, y, x + width, y + height);
        if(w == OUTSIDE) return;
        synchronized(rastPort) {
            prepare(w);
            rastPort.setPen(pen);
            rastPort.drawEllipse(x + width/2, y + height/2, width/2, height/2);
            restore(w);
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
        if(isSpecial()) two.draw(path(xPoints, yPoints, npoints, true));
        else lines(points(xPoints, yPoints, npoints, true));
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
        if(isSpecial()) two.draw(path(xPoints, yPoints, npoints, false));
        else lines(points(xPoints, yPoints, npoints, false));
    }

    private static Shape path(int[] x, int[] y, int n, boolean closed) {
        java.awt.geom.GeneralPath p = new java.awt.geom.GeneralPath();
        for(int i = 0; i < n; i++) {
            if(i == 0) p.moveTo(x[0], y[0]);
            else p.lineTo(x[i], y[i]);
        }
        if(closed && n > 0) p.closePath();
        return p;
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
        
        if(isSpecial()) {
            two.draw(new java.awt.geom.RoundRectangle2D.Float(x, y, width, height, arcWidth, arcHeight));
            return;
        }
        lines(roundRect(x + tx, y + ty, width, height, arcWidth, arcHeight));
    }
    
    /**
     * This method prints a string into the window
     *
     * @param string (String) the string to print
     * @param x (int)
     * @param y (int)
     */
    public void drawString(String string, int x, int y) {
        if(isTurned()) two.drawString(string, x, y);
        else drawStringDevice(font, string, x + tx, y + ty);
    }

    /** Draws a text in a font; its place is in RastPort coordinates */
    void drawStringDevice(java.awt.Font font, String string, int x, int y) {
        if(hidden) return;
        Face face = IntuiFontPeer.face(font);
        int[] m = face == null ? de.jamiga.intuition.Font.getDefaultMetrics() : face.metrics;
        int left = x, right = x;
        if(recorder != null || clipped) {
            right += IntuiFontMetrics.width(m, string) - 1;
            if(face != null) {
                // bold and slanted letters are wider
                left -= m[0] >> 1;
                right += m[0] >> 1;
            }
        }
        if(recording()) {
            recorder.text(this, font, pen, string, x, y - m[1], left, right, m[0]);
            return;
        }
        int w = clipped ? where(left, y - m[1], right, y - m[1] + m[0] - 1) : INSIDE;
        if(w == OUTSIDE) return;
        synchronized(rastPort) {
            prepare(w);
            if(face == null) rastPort.drawString(pen, string, x, y);
            else rastPort.drawString(pen, face.font, face.style, string, x, y);
            restore(w);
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
        
        if(isTurned()) two.fill(new java.awt.geom.Arc2D.Float(x, y, width, height, startAngle, arcAngle, java.awt.geom.Arc2D.PIE));
        else fillArea(arcPoints(x + tx, y + ty, width, height, startAngle, arcAngle, true));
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
        if(isTurned()) two.fill(new java.awt.geom.Ellipse2D.Float(x, y, width, height));
        else fillOvalDevice(x + tx, y + ty, width, height);
    }

    void fillOvalDevice(int x, int y, int width, int height) {
        if(width > 0 && height > 0) fillArea(arcPoints(x, y, width - 1, height - 1, 0, 360, false));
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
        if(isTurned()) {
            two.fill(path(xPoints, yPoints, npoints, true));
            return;
        }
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
        if(isTurned()) two.fill(new Rectangle(x, y, width, height));
        else fillDevice(x + tx, y + ty, width, height);
    }

    /** Fills a rectangle with the colour or the gradient (RastPort coordinates) */
    void fillDevice(int x, int y, int width, int height) {
        if(width <= 0 || height <= 0) return;
        if(painting() && two.fillPaint(x, y, width, height)) return;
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
        if(x2 < x1 || y2 < y1 || hidden) return;
        if(recording()) recorder.fill(p, x1, y1, x2, y2);
        else if(xorPen < 0) rastPort.rectFill(p, x1, y1, x2, y2);
        else {
            synchronized(rastPort) {
                prepare(INSIDE);
                rastPort.rectFill(p, x1, y1, x2, y2);
                restore(INSIDE);
            }
        }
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
        
        if(isTurned()) {
            two.fill(new java.awt.geom.RoundRectangle2D.Float(x, y, width, height, arcWidth, arcHeight));
            return;
        }
        if(width > 0 && height > 0) fillArea(roundRect(x + tx, y + ty, width - 1, height - 1, arcWidth, arcHeight));
    }
    
    /** The points of a rectangle with round corners; the first is also the last */
    private static int[] roundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
        arcWidth = Math.min(Math.abs(arcWidth), width);
        arcHeight = Math.min(Math.abs(arcHeight), height);
        int right = x + width - arcWidth, bottom = y + height - arcHeight;
        int[][] corners = {
            arcPoints(right, y, arcWidth, arcHeight, 0, 90, false),
            arcPoints(x, y, arcWidth, arcHeight, 90, 90, false),
            arcPoints(x, bottom, arcWidth, arcHeight, 180, 90, false),
            arcPoints(right, bottom, arcWidth, arcHeight, 270, 90, false)
        };
        int n = 0;
        for(int i = 0; i < 4; i++) n += corners[i].length;
        int[] xy = new int[n + 2];
        n = 0;
        for(int i = 0; i < 4; i++) {
            System.arraycopy(corners[i], 0, xy, n, corners[i].length);
            n += corners[i].length;
        }
        xy[n] = xy[0];
        xy[n + 1] = xy[1];
        return xy;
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
        if(isTurned()) return two.toUser(deviceClip());
        if(!clipped) return new Rectangle(tx0 - tx, ty0 - ty, drawable.getWidth(), drawable.getHeight());
        return new Rectangle(clipX1 - tx, clipY1 - ty, Math.max(0, clipX2 - clipX1 + 1), Math.max(0, clipY2 - clipY1 + 1));
    }
    
    /** The clip rectangle in RastPort coordinates, inside of the drawable */
    Rectangle deviceClip() {
        Rectangle all;
        if(drawable instanceof de.jamiga.intuition.Window && (tx0 != 0 || ty0 != 0)) {
            de.jamiga.intuition.Window win = (de.jamiga.intuition.Window)drawable;
            all = new Rectangle(0, 0, win.getWidth() - win.getLeftBorderWidth() - win.getRightBorderWidth(),
                                win.getHeight() - win.getTopBorderWidth() - win.getBottomBorderWidth());
        }
        else all = new Rectangle(0, 0, drawable.getWidth(), drawable.getHeight());
        return clipped ? all.intersection(new Rectangle(clipX1, clipY1, clipX2 - clipX1 + 1, clipY2 - clipY1 + 1)) : all;
    }

    /** Is anything of a rectangle in sight? */
    public boolean hitClip(int x, int y, int width, int height) {
        if(isTurned()) return width > 0 && height > 0 && two.toDevice(x, y, width, height).intersects(deviceClip());
        x += tx;
        y += ty;
        return width > 0 && height > 0 && where(x, y, x + width - 1, y + height - 1) != OUTSIDE;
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
        PaperContext o = isTurned() ? PaperContext.outlines() : null;
        if(o != null) return o.metrics(font);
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
        clipRect(x, y, width, height);
    }
    
    /**
     * Set a new drawing color
     *
     * @param color (Color) the new color
     */
    public void setColor(Color color) {
        if(color != null && two != null) {
            two.paint = null;
            if(two.composite != AlphaComposite.SrcOver || hidden || color.getAlpha() == 0) {
                activeColor = color;
                findPen();
                return;
            }
        }
        // (black is what getColor() says at first, whatever the text pen is)
        if(color == null || (color == activeColor && color != Color.BLACK)) return;
        activeColor = color;
        if(color.getAlpha() == 0) {
            two();
            findPen();
        }
        else pen = viewPort.findPen(color.getRGB());
    }

    /** Finds the pen when the colour or the composite is something special */
    private void findPen() {
        hidden = false;
        boolean clear = false;
        float alpha = activeColor.getAlpha() / 255F;
        if(two.composite instanceof AlphaComposite) {
            AlphaComposite c = (AlphaComposite)two.composite;
            alpha *= c.getAlpha();
            // Colours cannot be mixed, there are too few of them
            if(c.getRule() == AlphaComposite.CLEAR || (c.getRule() == AlphaComposite.SRC && alpha < 0.1F)) clear = true;
            else if(alpha < 0.1F || c.getRule() == AlphaComposite.DST) hidden = true;
        }
        if(!clear) pen = viewPort.findPen(activeColor.getRGB());
        else if(rastPort.hasMask()) pen = RastPort.TRANSPARENT;
        else pen = viewPort.findPen(0xFF000000);
    }
    
    /**
     * Sets the font for the texts that follow
     */
    public void setFont(java.awt.Font font) {
        if(font != null) this.font = font;
    }
    
    public void setPaintMode() {
        xorPen = -1;
    }
    
    /**
     * From now on what is drawn changes this colour to the active one and
     * back, and turns over the others: drawn a second time, it is gone
     *
     * @param color (Color) mostly the background colour
     */
    public void setXORMode(Color color) {
        if(color != null) xorPen = viewPort.findPen(color.getRGB());
    }
    
    public void translate(int x, int y) {
        if(isTurned()) two.at.translate(x, y);
        else {
            tx += x;
            ty += y;
        }
    }

    /* ----- Graphics2D ----- */

    private Drawing2D two() {
        if(two == null) two = new Drawing2D(this);
        return two;
    }

    /** Are the coordinates scaled, turned or fractions of pixels? */
    private boolean isTurned() {
        return two != null && two.at != null;
    }

    /** The same, or lines that are not one pixel wide */
    private boolean isSpecial() {
        return two != null && (two.at != null || !two.isThin());
    }

    /** Draws a part of a picture (RastPort coordinates) */
    void drawDevice(BitMap b, int sx, int sy, int dx, int dy, int width, int height) {
        flush();
        rastPort.drawBitMap(b, sx, sy, dx, dy, width, height);
    }

    public void draw(Shape s) {
        two().draw(s);
    }

    public void fill(Shape s) {
        two().fill(s);
    }

    public boolean hit(Rectangle rect, Shape s, boolean onStroke) {
        Rectangle r = new Rectangle(rect.x - originX, rect.y - originY, rect.width, rect.height);
        if(onStroke) s = getStroke().createStrokedShape(s);
        return getTransform().createTransformedShape(s).intersects(r);
    }

    public void drawString(String s, float x, float y) {
        if(isTurned()) two.drawString(s, x, y);
        else drawString(s, Drawing2D.round(x), Drawing2D.round(y));
    }

    public void drawString(java.text.AttributedCharacterIterator ci, float x, float y) {
        StringBuffer b = new StringBuffer();
        for(char c = ci.first(); c != java.text.CharacterIterator.DONE; c = ci.next()) b.append(c);
        drawString(b.toString(), x, y);
    }

    public void drawGlyphVector(java.awt.font.GlyphVector v, float x, float y) {
        if(v instanceof IntuiGlyphVector) ((IntuiGlyphVector)v).draw(this, x, y);
        else fill(v.getOutline(x, y));
    }

    public java.awt.font.FontRenderContext getFontRenderContext() {
        PaperContext o = isTurned() ? PaperContext.outlines() : null;
        return o != null ? o : new java.awt.font.FontRenderContext(null, false, false);
    }

    public boolean drawImage(Image image, AffineTransform t, java.awt.image.ImageObserver observer) {
        if(t == null) return drawImage(image, 0, 0, observer);
        AffineTransform old = two().full();
        transform(t);
        boolean result = drawImage(image, 0, 0, observer);
        two.setFull(old);
        return result;
    }

    public void drawImage(java.awt.image.BufferedImage image, java.awt.image.BufferedImageOp op, int x, int y) {
        drawImage(op == null ? image : op.filter(image, null), x, y, null);
    }

    public void drawRenderedImage(java.awt.image.RenderedImage image, AffineTransform t) {
        if(!(image instanceof Image)) throw new UnsupportedOperationException();
        drawImage((Image)image, t, null);
    }

    public void drawRenderableImage(java.awt.image.renderable.RenderableImage image, AffineTransform t) {
        drawRenderedImage(image.createDefaultRendering(), t);
    }

    public GraphicsConfiguration getDeviceConfiguration() {
        return IntuiGraphicsEnvironment.get().getConfiguration();
    }

    public void setPaint(Paint paint) {
        if(paint == null) return;
        if(paint instanceof Color) setColor((Color)paint);
        else {
            two().paint = null;
            two.paint = paint;
            Color c = two.average();
            if(c != null) {
                setColor(c);
                two.paint = paint;      // setColor() has taken it away
            }
        }
    }

    public Paint getPaint() {
        return two != null && two.paint != null ? two.paint : activeColor;
    }

    public void setComposite(Composite composite) {
        if(composite == null) throw new IllegalArgumentException();
        two().composite = composite;
        findPen();
    }

    public Composite getComposite() {
        return two == null ? AlphaComposite.SrcOver : two.composite;
    }

    public void setStroke(Stroke stroke) {
        if(stroke == null) throw new IllegalArgumentException();
        two().stroke = stroke;
    }

    public Stroke getStroke() {
        return two().stroke;
    }

    /** The colour for clearRect() */
    public void setBackground(Color color) {
        if(color == null) return;
        two().background = color;
        if(color.getAlpha() == 0 && rastPort.hasMask()) backPen = RastPort.TRANSPARENT;
        else setBackPen(color);
    }

    public Color getBackground() {
        return two().background;
    }

    public void setRenderingHint(RenderingHints.Key key, Object value) {
        two().hints.put(key, value);
    }

    public Object getRenderingHint(RenderingHints.Key key) {
        return two().hints.get(key);
    }

    public void setRenderingHints(java.util.Map hints) {
        two().hints.clear();
        two.hints.putAll(hints);
    }

    public void addRenderingHints(java.util.Map hints) {
        two().hints.putAll(hints);
    }

    public RenderingHints getRenderingHints() {
        return (RenderingHints)two().hints.clone();
    }

    public void translate(double x, double y) {
        transform(AffineTransform.getTranslateInstance(x, y));
    }

    public void rotate(double theta) {
        transform(AffineTransform.getRotateInstance(theta));
    }

    public void rotate(double theta, double x, double y) {
        transform(AffineTransform.getRotateInstance(theta, x, y));
    }

    public void scale(double x, double y) {
        transform(AffineTransform.getScaleInstance(x, y));
    }

    public void shear(double x, double y) {
        transform(AffineTransform.getShearInstance(x, y));
    }

    public void transform(AffineTransform t) {
        AffineTransform a = two().full();
        a.concatenate(t);
        two.setFull(a);
    }

    public void setTransform(AffineTransform t) {
        AffineTransform a = AffineTransform.getTranslateInstance(originX, originY);
        if(t != null) a.concatenate(t);
        two().setFull(a);
    }

    public AffineTransform getTransform() {
        AffineTransform a = two().full();
        a.preConcatenate(AffineTransform.getTranslateInstance(-originX, -originY));
        return a;
    }

    /** The clip is always a rectangle: the box around the shape */
    public void clip(Shape s) {
        if(s == null) return;
        Rectangle r = s.getBounds();
        clipRect(r.x, r.y, r.width, r.height);
    }
}

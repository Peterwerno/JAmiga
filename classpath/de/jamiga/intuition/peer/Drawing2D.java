/*
 * Drawing2D.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.geom.*;
import java.util.Vector;
import de.jamiga.intuition.BitMap;

/**
 * What an IntuiWindowGfx needs only when a program uses it as a Graphics2D:
 * shapes, thick and dashed lines, gradients, and coordinates that are scaled
 * or turned. Shapes become polygons with whole numbers as coordinates, so
 * there is no smoothing of edges.
 */
final class Drawing2D {
    private final IntuiWindowGfx g;

    /**
     * From the coordinates of the program to those of the RastPort; null as
     * long as they are only moved by whole pixels (tx and ty of g)
     */
    AffineTransform at;
    Stroke stroke = PLAIN;
    /** A gradient or a pattern, null: the colour of g */
    Paint paint;
    Composite composite = AlphaComposite.SrcOver;
    RenderingHints hints = new RenderingHints(null);
    Color background = Color.white;

    private static final Stroke PLAIN = new BasicStroke();

    Drawing2D(IntuiWindowGfx g) {
        this.g = g;
    }

    Drawing2D(IntuiWindowGfx g, Drawing2D d) {
        this.g = g;
        if(d.at != null) at = new AffineTransform(d.at);
        stroke = d.stroke;
        paint = d.paint;
        composite = d.composite;
        hints = (RenderingHints)d.hints.clone();
        background = d.background;
    }

    /** Is there nothing special about the lines? */
    boolean isThin() {
        if(!(stroke instanceof BasicStroke)) return false;
        BasicStroke b = (BasicStroke)stroke;
        return b == PLAIN || (b.getLineWidth() * scale() < 1.5 && b.getDashArray() == null);
    }

    /* ----- coordinates ----- */

    AffineTransform full() {
        return at != null ? new AffineTransform(at) : AffineTransform.getTranslateInstance(g.tx, g.ty);
    }

    /** Takes over a transformation to the coordinates of the RastPort */
    void setFull(AffineTransform t) {
        double x = t.getTranslateX(), y = t.getTranslateY();
        int ix = (int)Math.round(x), iy = (int)Math.round(y);
        if((t.getType() & ~AffineTransform.TYPE_TRANSLATION) == 0 && Math.abs(x - ix) < 0.001 && Math.abs(y - iy) < 0.001) {
            at = null;
            g.tx = ix;
            g.ty = iy;
        }
        else at = t;
    }

    /** Horizontal lines stay horizontal, and vertical ones vertical */
    private boolean isStraight() {
        return at == null || (Math.abs(at.getShearX()) < 0.0001 && Math.abs(at.getShearY()) < 0.0001);
    }

    /** How much larger lengths get, on average */
    private double scale() {
        return at == null ? 1 : Math.sqrt(Math.abs(at.getDeterminant()));
    }

    static int round(double d) {
        return (int)Math.floor(d + 0.5);
    }

    /** The clip rectangle of g in the coordinates of the program */
    Rectangle toUser(Rectangle r) {
        try {
            return at.createInverse().createTransformedShape(r).getBounds();
        }
        catch(NoninvertibleTransformException e) {
            return new Rectangle();
        }
    }

    /** The box around a rectangle, in the coordinates of the RastPort */
    Rectangle toDevice(double x, double y, double width, double height) {
        double[] p = { x, y, x + width, y, x + width, y + height, x, y + height };
        at.transform(p, 0, p, 0, 4);
        double x1 = p[0], x2 = x1, y1 = p[1], y2 = y1;
        for(int i = 2; i < 8; i += 2) {
            x1 = Math.min(x1, p[i]);
            x2 = Math.max(x2, p[i]);
            y1 = Math.min(y1, p[i + 1]);
            y2 = Math.max(y2, p[i + 1]);
        }
        int l = round(x1), t = round(y1);
        return new Rectangle(l, t, round(x2) - l, round(y2) - t);
    }

    /* ----- shapes ----- */

    /** Connected points in the coordinates of the RastPort */
    private static final class Line {
        double[] xy = new double[16];
        int n;
        boolean closed;

        void add(double x, double y) {
            if(n > 0 && xy[2 * n - 2] == x && xy[2 * n - 1] == y) return;
            if(2 * n == xy.length) {
                double[] longer = new double[4 * n];
                System.arraycopy(xy, 0, longer, 0, 2 * n);
                xy = longer;
            }
            xy[2 * n] = x;
            xy[2 * n + 1] = y;
            n++;
        }
    }

    /** The outline of a shape, curves as many short lines */
    private Vector outline(Shape s) {
        Vector lines = new Vector();
        PathIterator i = s.getPathIterator(full(), 0.4);
        double[] c = new double[6];
        double startX = 0, startY = 0;
        Line l = null;
        for(; !i.isDone(); i.next()) {
            switch(i.currentSegment(c)) {
                case PathIterator.SEG_MOVETO:
                    l = new Line();
                    lines.addElement(l);
                    l.add(startX = c[0], startY = c[1]);
                    break;
                case PathIterator.SEG_LINETO:
                    if(l == null) {
                        // goes on after SEG_CLOSE
                        l = new Line();
                        lines.addElement(l);
                        l.add(startX, startY);
                    }
                    l.add(c[0], c[1]);
                    break;
                case PathIterator.SEG_CLOSE:
                    if(l != null) {
                        l.closed = true;
                        while(l.n > 1 && l.xy[2 * l.n - 2] == startX && l.xy[2 * l.n - 1] == startY) l.n--;
                    }
                    l = null;
                    break;
            }
        }
        return lines;
    }

    private static int[] points(Line l, boolean closed) {
        int[] p = new int[2 * (closed ? l.n + 1 : l.n)];
        for(int i = 0; i < 2 * l.n; i++) p[i] = round(l.xy[i]);
        if(closed && l.n > 0) {
            p[2 * l.n] = p[0];
            p[2 * l.n + 1] = p[1];
        }
        return p;
    }

    void fill(Shape s) {
        if(at == null) {
            // Forms that there are faster ways for
            if(s instanceof Rectangle2D) {
                Rectangle2D r = (Rectangle2D)s;
                int x = round(r.getX()), y = round(r.getY());
                g.fillRect(x, y, round(r.getMaxX()) - x, round(r.getMaxY()) - y);
                return;
            }
            if(s instanceof Ellipse2D) {
                Ellipse2D e = (Ellipse2D)s;
                g.fillOval(round(e.getX()), round(e.getY()), round(e.getWidth()), round(e.getHeight()));
                return;
            }
            if(s instanceof RoundRectangle2D) {
                RoundRectangle2D r = (RoundRectangle2D)s;
                g.fillRoundRect(round(r.getX()), round(r.getY()), round(r.getWidth()), round(r.getHeight()),
                                round(r.getArcWidth()), round(r.getArcHeight()));
                return;
            }
        }
        else if(s instanceof Rectangle2D && isStraight()) {
            Rectangle2D r = (Rectangle2D)s;
            Rectangle d = toDevice(r.getX(), r.getY(), r.getWidth(), r.getHeight());
            g.fillDevice(d.x, d.y, d.width, d.height);
            return;
        }
        Vector lines = outline(s);
        int[][] areas = new int[lines.size()][];
        for(int i = 0; i < areas.length; i++) areas[i] = points((Line)lines.elementAt(i), false);
        if(areas.length == 1) g.fillArea(areas[0]);
        else g.fillAreas(areas, s.getPathIterator(null).getWindingRule() == PathIterator.WIND_EVEN_ODD);
    }

    void draw(Shape s) {
        boolean thin = isThin();
        if(at == null && thin) {
            if(s instanceof Rectangle2D) {
                Rectangle2D r = (Rectangle2D)s;
                g.drawRect(round(r.getX()), round(r.getY()), round(r.getWidth()), round(r.getHeight()));
                return;
            }
            if(s instanceof Line2D) {
                Line2D l = (Line2D)s;
                g.drawLine(round(l.getX1()), round(l.getY1()), round(l.getX2()), round(l.getY2()));
                return;
            }
            if(s instanceof Ellipse2D) {
                Ellipse2D e = (Ellipse2D)s;
                g.drawOval(round(e.getX()), round(e.getY()), round(e.getWidth()), round(e.getHeight()));
                return;
            }
        }
        if(!thin && !(stroke instanceof BasicStroke)) {
            fill(stroke.createStrokedShape(s));
            return;
        }
        Vector lines = outline(s);
        for(int i = 0; i < lines.size(); i++) {
            Line l = (Line)lines.elementAt(i);
            if(thin) g.lines(points(l, l.closed));
            else stroke(l);
        }
    }

    /* ----- thick and dashed lines ----- */

    private void stroke(Line l) {
        BasicStroke b = (BasicStroke)stroke;
        double scale = scale();
        double width = Math.max(1, b.getLineWidth() * scale);
        float[] dash = b.getDashArray();
        if(dash == null) {
            thick(l, b, width);
            return;
        }
        double sum = 0;
        for(int i = 0; i < dash.length; i++) sum += dash[i];
        if(sum * scale < 0.5) {
            thick(l, b, width);
            return;
        }
        // Where in the pattern the line starts
        int k = 0;
        boolean on = true;
        double rest = b.getDashPhase() % (sum * 2);
        while(rest >= dash[k]) {
            rest -= dash[k];
            k = (k + 1) % dash.length;
            on = !on;
        }
        rest = (dash[k] - rest) * scale;
        Line piece = null;
        int count = l.closed ? l.n + 1 : l.n;
        for(int i = 1; i < count; i++) {
            int to = i % l.n;
            double x = l.xy[2 * i - 2], y = l.xy[2 * i - 1], dx = l.xy[2 * to] - x, dy = l.xy[2 * to + 1] - y;
            double length = Math.sqrt(dx * dx + dy * dy), at = 0;
            if(length == 0) continue;
            if(on && piece == null) (piece = new Line()).add(x, y);
            while(length - at > rest) {
                at += rest;
                double px = x + dx * at / length, py = y + dy * at / length;
                if(on) {
                    piece.add(px, py);
                    thick(piece, b, width);
                    piece = null;
                }
                else (piece = new Line()).add(px, py);
                on = !on;
                k = (k + 1) % dash.length;
                rest = dash[k] * scale;
            }
            rest -= length - at;
            if(on) piece.add(x + dx, y + dy);
        }
        if(on && piece != null) thick(piece, b, width);
    }

    /** Draws connected lines: a polygon for each, and one for each corner */
    private void thick(Line l, BasicStroke b, double width) {
        if(width < 1.5) {
            g.lines(points(l, l.closed));
            return;
        }
        double h = width / 2;
        int n = l.n, count = l.closed && n > 2 ? n : n - 1, cap = b.getEndCap(), join = b.getLineJoin();
        boolean closed = count == n;
        double[] p = l.xy;
        if(n == 1) {
            // Only a point
            if(cap == BasicStroke.CAP_ROUND) dot(p[0], p[1], h);
            else if(cap == BasicStroke.CAP_SQUARE) quad(p[0] - h, p[1], p[0] + h, p[1], 0, h);
            return;
        }
        // The direction of each line, one pixel long
        double[] d = new double[2 * count];
        for(int i = 0; i < count; i++) {
            int k = (i + 1) % n;
            double dx = p[2 * k] - p[2 * i], dy = p[2 * k + 1] - p[2 * i + 1], length = Math.sqrt(dx * dx + dy * dy);
            d[2 * i] = dx / length;
            d[2 * i + 1] = dy / length;
        }
        for(int i = 0; i < count; i++) {
            int k = (i + 1) % n;
            double x1 = p[2 * i], y1 = p[2 * i + 1], x2 = p[2 * k], y2 = p[2 * k + 1], dx = d[2 * i] * h, dy = d[2 * i + 1] * h;
            if(cap == BasicStroke.CAP_SQUARE && !closed) {
                if(i == 0) {
                    x1 -= dx;
                    y1 -= dy;
                }
                if(i == count - 1) {
                    x2 += dx;
                    y2 += dy;
                }
            }
            quad(x1, y1, x2, y2, -dy, dx);
            if(closed || i < count - 1) corner(x2, y2, d[2 * i], d[2 * i + 1], d[2 * k], d[2 * k + 1], h, join, b.getMiterLimit());
        }
        if(cap == BasicStroke.CAP_ROUND && !closed) {
            dot(p[0], p[1], h);
            dot(p[2 * n - 2], p[2 * n - 1], h);
        }
    }

    /** A line from one point to the other; nx, ny leads to its edge */
    private void quad(double x1, double y1, double x2, double y2, double nx, double ny) {
        if(Math.abs(x1 - x2) < 0.01 || Math.abs(y1 - y2) < 0.01) {
            // Upright ones have exactly the width that is wanted
            int left = round(Math.min(x1, x2) - Math.abs(nx)), top = round(Math.min(y1, y2) - Math.abs(ny));
            int right = round(Math.max(x1, x2) + Math.abs(nx)), bottom = round(Math.max(y1, y2) + Math.abs(ny));
            g.fillDevice(left, top, Math.max(1, right - left), Math.max(1, bottom - top));
            return;
        }
        // An area takes in the pixels of its edge: half a pixel less
        double f = 1 - 0.5 / Math.sqrt(nx * nx + ny * ny);
        nx *= f;
        ny *= f;
        g.fillArea(new int[] {
            round(x1 + nx), round(y1 + ny), round(x2 + nx), round(y2 + ny),
            round(x2 - nx), round(y2 - ny), round(x1 - nx), round(y1 - ny)
        });
    }

    private void dot(double x, double y, double h) {
        int left = round(x - h), top = round(y - h), size = round(2 * h) - 1;
        g.fillOvalDevice(left, top, size, size);
    }

    /** The outer side of the corner between two lines */
    private void corner(double x, double y, double ax, double ay, double bx, double by, double h, int join, float limit) {
        double cross = ax * by - ay * bx, dot = ax * bx + ay * by;
        if(Math.abs(cross) < 0.01 && dot > 0) return;
        // Many short lines of a curve: the gap is too small to be seen
        if(Math.abs(cross) * h < 0.7 && dot > 0) return;
        if(join == BasicStroke.JOIN_ROUND) {
            dot(x, y, h);
            return;
        }
        double s = cross > 0 ? h : -h;
        double px = x + ay * s, py = y - ax * s, qx = x + by * s, qy = y - bx * s;
        // The length of the tip in line widths is 1 / sin(angle / 2)
        if(join == BasicStroke.JOIN_MITER && 2 / (1 + dot) <= limit * limit) {
            double f = s / (1 + dot), mx = x + (ay + by) * f, my = y - (ax + bx) * f;
            if(Math.abs(dot) < 0.01 && (Math.abs(ax) < 0.01 || Math.abs(ay) < 0.01)) {
                // A rectangle: a square exactly as large as the lines are wide
                int left = round(Math.min(x, mx)), top = round(Math.min(y, my));
                g.fillDevice(left, top, round(Math.max(x, mx)) - left, round(Math.max(y, my)) - top);
            }
            else g.fillArea(new int[] { round(x), round(y), round(px), round(py), round(mx), round(my), round(qx), round(qy) });
        }
        else g.fillArea(new int[] { round(x), round(y), round(px), round(py), round(qx), round(qy) });
    }

    /* ----- gradients and patterns ----- */

    /** The colour to use where the paint itself is not supported */
    Color average() {
        if(paint instanceof GradientPaint) {
            Color a = ((GradientPaint)paint).getColor1(), b = ((GradientPaint)paint).getColor2();
            return new Color((a.getRed() + b.getRed()) / 2, (a.getGreen() + b.getGreen()) / 2, (a.getBlue() + b.getBlue()) / 2);
        }
        return null;
    }

    /**
     * Fills a rectangle (RastPort coordinates) with the gradient or pattern
     *
     * @return false if that is not possible: take the average colour
     */
    boolean fillPaint(int x, int y, int width, int height) {
        Rectangle all = new Rectangle(x, y, width, height), r = all.intersection(g.deviceClip());
        if(r.isEmpty()) return true;
        if(!startPaint(r)) return false;
        paintInto(r);
        endPaint();
        return true;
    }

    /** What the gradient or pattern looks like, and where it begins */
    private BitMap tile;
    private int tileX, tileY;

    /**
     * Gets ready to fill parts of r, a rectangle in RastPort coordinates,
     * with paintInto(); endPaint() must follow
     *
     * @return false if that is not possible: take the average colour
     */
    boolean startPaint(Rectangle r) {
        if(paint instanceof TexturePaint) {
            TexturePaint t = (TexturePaint)paint;
            Rectangle2D a = t.getAnchorRect();
            double[] p = { a.getX(), a.getY() };
            full().transform(p, 0, p, 0, 1);
            tile = BufferedPicture.of(t.getImage()).picture();
            tileX = round(p[0]);
            tileY = round(p[1]);
            return tile != null;
        }
        if(!(paint instanceof GradientPaint)) return false;
        GradientPaint gp = (GradientPaint)paint;
        double[] p = { gp.getPoint1().getX(), gp.getPoint1().getY(), gp.getPoint2().getX(), gp.getPoint2().getY() };
        full().transform(p, 0, p, 0, 2);
        double dx = p[2] - p[0], dy = p[3] - p[1], square = dx * dx + dy * dy;
        if(square == 0) return false;
        // One that runs along an edge needs only a strip, which is repeated
        int w = Math.abs(dx) < 0.01 ? Math.min(32, r.width) : r.width, h = Math.abs(dy) < 0.01 ? Math.min(16, r.height) : r.height;
        BitMap b = new BitMap(w, h, false);
        boolean done = false;
        try {
            if(!b.start(w, h, false)) return false;
            // In steps of 1/65536
            int stepX = (int)(dx / square * 65536), stepY = (int)(dy / square * 65536);
            int at = (int)Math.max(-1e9, Math.min(1e9, ((r.x - p[0]) * dx + (r.y - p[1]) * dy) / square * 65536));
            int[] colours = colours(gp.getColor1(), gp.getColor2()), row = new int[w];
            boolean cyclic = gp.isCyclic();
            for(int j = 0; j < h; j++, at += stepY) {
                int v = at;
                for(int i = 0; i < w; i++, v += stepX) {
                    int k = v >> 10;
                    if(cyclic) {
                        k &= 127;
                        if(k > 63) k = 127 - k;
                    }
                    else if(k < 0) k = 0;
                    else if(k > 63) k = 63;
                    row[i] = colours[k];
                }
                b.setPixels(0, j, w, 1, row, 0, w);
            }
            b.finish();
            tile = b;
            tileX = r.x;
            tileY = r.y;
            done = true;
        }
        finally {
            if(!done) b.close();
        }
        return true;
    }

    void paintInto(Rectangle r) {
        tile(tile, tileX, tileY, r);
    }

    void endPaint() {
        // (that of a TexturePaint belongs to its image)
        if(paint instanceof GradientPaint) tile.close();
        tile = null;
    }

    /** 64 colours between two */
    private static int[] colours(Color a, Color b) {
        int[] c = new int[64];
        for(int i = 0; i < 64; i++)
            c[i] = 0xFF000000 | mix(a.getRed(), b.getRed(), i) << 16 | mix(a.getGreen(), b.getGreen(), i) << 8 | mix(a.getBlue(), b.getBlue(), i);
        return c;
    }

    private static int mix(int a, int b, int i) {
        return a + (b - a) * i / 63;
    }

    /** Fills r with copies of a picture; one of them is at x, y */
    private void tile(BitMap b, int x, int y, Rectangle r) {
        int w = b.getWidth(), h = b.getHeight();
        int left = x - ((x - r.x + w - 1) / w) * w, top = y - ((y - r.y + h - 1) / h) * h;
        while(left + w <= r.x) left += w;
        while(top + h <= r.y) top += h;
        for(int j = top; j < r.y + r.height; j += h)
            for(int i = left; i < r.x + r.width; i += w) {
                int x1 = Math.max(i, r.x), y1 = Math.max(j, r.y);
                g.drawDevice(b, x1 - i, y1 - j, x1, y1, Math.min(i + w, r.x + r.width) - x1, Math.min(j + h, r.y + r.height) - y1);
            }
    }

    /* ----- pictures and text ----- */

    /** Draws a part of a picture into a box in the coordinates of the program */
    void drawImage(BitMap b, double dx, double dy, double width, double height, int sx1, int sy1, int sx2, int sy2, Color color) {
        if(isStraight()) {
            double[] p = { dx, dy, dx + width, dy + height };
            at.transform(p, 0, p, 0, 2);
            g.drawPart(b, round(p[0]), round(p[1]), round(p[2]), round(p[3]), sx1, sy1, sx2, sy2, color);
            return;
        }
        if(sx1 == sx2 || sy1 == sy2) return;
        AffineTransform t = full();
        t.translate(dx, dy);
        t.scale(width / (sx2 - sx1), height / (sy2 - sy1));
        t.translate(-sx1, -sy1);
        int[] pixels = b.getPixels();
        if(pixels != null) turned(pixels, b.getWidth(), t, Math.min(sx1, sx2), Math.min(sy1, sy2),
                                  Math.max(sx1, sx2), Math.max(sy1, sy2), color == null ? 0 : color.getRGB() | 0xFF000000);
    }

    /**
     * Draws the pixels x1 - x2 and y1 - y2 (exclusive) of a picture, turned
     * and scaled by a transformation to the coordinates of the RastPort
     */
    private void turned(int[] pixels, int scan, AffineTransform t, int x1, int y1, int x2, int y2, int color) {
        x1 = Math.max(0, x1);
        y1 = Math.max(0, y1);
        x2 = Math.min(scan, x2);
        y2 = Math.min(pixels.length / scan, y2);
        AffineTransform back;
        try {
            back = t.createInverse();
        }
        catch(NoninvertibleTransformException e) {
            return;
        }
        Rectangle r = t.createTransformedShape(new Rectangle(x1, y1, x2 - x1, y2 - y1)).getBounds().intersection(g.deviceClip());
        if(r.isEmpty()) return;
        // In steps of 1/65536 pixels of the picture
        int ux = (int)(back.getScaleX() * 65536), uy = (int)(back.getShearY() * 65536);
        int vx = (int)(back.getShearX() * 65536), vy = (int)(back.getScaleY() * 65536);
        double[] p = { r.x + 0.5, r.y + 0.5 };
        back.transform(p, 0, p, 0, 1);
        int ax = (int)(p[0] * 65536), ay = (int)(p[1] * 65536);
        BitMap b = new BitMap(r.width, r.height, false);
        try {
            if(!b.start(r.width, r.height, false)) return;
            int[] row = new int[r.width];
            for(int j = 0; j < r.height; j++, ax += vx, ay += vy) {
                int x = ax, y = ay;
                for(int i = 0; i < row.length; i++, x += ux, y += uy) {
                    int px = x >> 16, py = y >> 16, c = 0;
                    if(px >= x1 && px < x2 && py >= y1 && py < y2) {
                        c = pixels[py * scan + px];
                        if(c == 0) c = color;
                    }
                    row[i] = c;
                }
                b.setPixels(0, j, row.length, 1, row, 0, row.length);
            }
            b.finish();
            g.drawDevice(b, 0, 0, r.x, r.y, r.width, r.height);
        }
        finally {
            b.close();
        }
    }

    /** The font for the current scale */
    private Font font, scaled;
    private int size;

    void drawString(String s, double x, double y) {
        PaperContext o = PaperContext.outlines();
        if(o != null) {
            Font f = g.getFont();
            if(paint == null && composite == AlphaComposite.SrcOver && f.getSize2D() * scale() < 100) {
                AffineTransform m = full();
                double[] p = { x, y, 1, 0 };
                m.transform(p, 0, p, 0, 1);
                m.deltaTransform(p, 2, p, 2, 1);
                if(f.isTransformed()) m.concatenate(f.getTransform());
                float w = 0;
                m.scale(f.getSize2D(), f.getSize2D());
                for(int i = 0; i < s.length(); i++) {
                    char c = s.charAt(i);
                    int gx = round(p[0] + w * p[2]), gy = round(p[1] + w * p[3]);
                    int[] r = o.dots(f, c, m);
                    for(int k = 0; k < r.length; k += 4) g.fillDevice(gx + r[k], gy + r[k + 1], r[k + 2], r[k + 3]);
                    w += o.advance(f, c);
                }
                return;
            }
            GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
            AffineTransform t = AffineTransform.getTranslateInstance(x, y);
            for(int i = 0; i < s.length(); i++) {
                char c = s.charAt(i);
                o.append(path, f, c, t);
                t.translate(o.advance(f, c), 0);
            }
            fill(path);
            return;
        }
        double[] p = { x, y };
        at.transform(p, 0, p, 0, 1);
        Font f = g.getFont();
        int want = Math.max(1, round(f.getSize() * scale()));
        if(want != f.getSize()) {
            if(font != f || size != want) {
                scaled = f.deriveFont((float)want);
                font = f;
                size = want;
            }
            f = scaled;
        }
        if(isStraight() && at.getScaleX() > 0) {
            g.drawStringDevice(f, s, round(p[0]), round(p[1]));
            return;
        }
        // Turned: draw it into a picture first
        IntuiFontMetrics m = new IntuiFontMetrics(f);
        int slant = m.height() / 2 + 1, w = m.width(s) + 2 * slant, h = m.height();
        double k = scale();
        BitMap b = new BitMap(w, h, true, true);
        try {
            IntuiWindowGfx bg = new IntuiWindowGfx(b);
            bg.setColor(g.getColor());
            bg.setFont(f);
            bg.drawString(s, slant, m.baseline());
            int[] pixels = b.getPixels();
            if(pixels == null) return;
            AffineTransform t = full();
            t.translate(x, y);
            t.scale(1 / k, 1 / k);
            t.translate(-slant, -m.baseline());
            turned(pixels, w, t, 0, 0, w, h, 0);
        }
        finally {
            b.close();
        }
    }
}

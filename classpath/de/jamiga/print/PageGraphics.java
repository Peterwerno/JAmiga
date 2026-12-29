/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package de.jamiga.print;

import de.jamiga.intuition.peer.IntuiToolkit;
import de.jamiga.intuition.peer.PaperGraphics;
import java.awt.*;
import java.awt.font.FontRenderContext;
import java.awt.font.GlyphVector;
import java.awt.font.TextAttribute;
import java.awt.geom.*;
import java.awt.image.BufferedImage;
import java.awt.image.BufferedImageOp;
import java.awt.image.ColorModel;
import java.awt.image.ImageObserver;
import java.awt.image.Raster;
import java.awt.image.RenderedImage;
import java.awt.image.renderable.RenderableImage;
import java.awt.print.PrinterGraphics;
import java.awt.print.PrinterJob;
import java.text.AttributedCharacterIterator;
import java.util.Map;

/** What a program draws a page with. An Output does the work, in the coordinates of the paper there. */
class PageGraphics extends Graphics2D implements PrinterGraphics, PaperGraphics {
    private static final BasicStroke PLAIN = new BasicStroke();

    /** Fonts with the widths they have on paper */
    static final FontRenderContext CONTEXT = new PrintContext();

    private static final FontRenderContext SCREEN = new FontRenderContext(null, false, false);

    final Output out;
    private final PrinterJob job;
    /** From the points of the page to the paper */
    private final AffineTransform base;
    /** From the coordinates of the program to the paper */
    private AffineTransform at;
    private Shape[] clip;

    private Color color = Color.black, background = Color.white;
    private Paint paint = color;
    private Font font = new Font("Dialog", Font.PLAIN, 12);
    private Stroke stroke = PLAIN;
    private Composite composite = AlphaComposite.SrcOver;
    private RenderingHints hints = new RenderingHints(null);
    private boolean closed;
    /** Texts are as wide as on the screen */
    private boolean screen;

    /**
     * @param base from points to the coordinates of the paper
     * @param area (in points) outside of it nothing is drawn at first
     */
    PageGraphics(Output out, AffineTransform base, Rectangle2D area, PrinterJob job) {
        this.out = out;
        this.base = base;
        this.job = job;
        at = new AffineTransform(base);
        clip = area == null ? Output.NONE : new Shape[] { toPaper(area) };
    }

    private PageGraphics(PageGraphics g) {
        out = g.out;
        base = g.base;
        job = g.job;
        at = new AffineTransform(g.at);
        clip = g.clip;
        color = g.color;
        background = g.background;
        paint = g.paint;
        font = g.font;
        stroke = g.stroke;
        composite = g.composite;
        hints = (RenderingHints)g.hints.clone();
        screen = g.screen;
    }

    public boolean isLikeScreen() {
        return screen;
    }

    public void likeScreen() {
        screen = true;
    }

    public PrinterJob getPrinterJob() {
        return job;
    }

    public Graphics create() {
        return new PageGraphics(this);
    }

    public void dispose() {
        closed = true;
    }

    /* ----- coordinates ----- */

    /** From the coordinates of the program to those of the output */
    final AffineTransform toPaper() {
        return new AffineTransform(at);
    }

    private boolean isStraight() {
        return at.getShearX() == 0 && at.getShearY() == 0 || at.getScaleX() == 0 && at.getScaleY() == 0;
    }

    /** A copy of a shape on the paper; rectangles stay rectangles */
    private Shape toPaper(Shape s) {
        if(s instanceof Rectangle2D && isStraight()) {
            Rectangle2D r = (Rectangle2D)s;
            double[] p = { r.getX(), r.getY(), r.getMaxX(), r.getMaxY() };
            at.transform(p, 0, p, 0, 2);
            return new Rectangle2D.Double(Math.min(p[0], p[2]), Math.min(p[1], p[3]), Math.abs(p[2] - p[0]), Math.abs(p[3] - p[1]));
        }
        GeneralPath path = new GeneralPath();
        PathIterator i = s.getPathIterator(at);
        path.setWindingRule(i.getWindingRule());
        path.append(i, false);
        return path;
    }

    private Shape toUser(Shape s) {
        AffineTransform back;
        try {
            back = at.createInverse();
        }
        catch(NoninvertibleTransformException e) {
            return new Rectangle();
        }
        if(s instanceof Rectangle2D && isStraight()) {
            Rectangle2D r = (Rectangle2D)s;
            double[] p = { r.getX(), r.getY(), r.getMaxX(), r.getMaxY() };
            back.transform(p, 0, p, 0, 2);
            // (without the last digits, which are only rounding)
            for(int i = 0; i < 4; i++) {
                double n = Math.floor(p[i] + 0.5);
                if(Math.abs(p[i] - n) < 1e-4) p[i] = n;
            }
            Rectangle2D u = new Rectangle2D.Double(Math.min(p[0], p[2]), Math.min(p[1], p[3]), Math.abs(p[2] - p[0]), Math.abs(p[3] - p[1]));
            Rectangle whole = u.getBounds();
            return whole.equals(u) ? (Rectangle2D)whole : u;
        }
        return back.createTransformedShape(s);
    }

    public AffineTransform getTransform() {
        return new AffineTransform(at);
    }

    public void setTransform(AffineTransform t) {
        at = new AffineTransform(t);
    }

    public void transform(AffineTransform t) {
        at.concatenate(t);
    }

    public void translate(int x, int y) {
        at.translate(x, y);
    }

    public void translate(double x, double y) {
        at.translate(x, y);
    }

    public void rotate(double theta) {
        at.rotate(theta);
        // cos(90 degrees) is not quite 0
        clean();
    }

    public void rotate(double theta, double x, double y) {
        at.rotate(theta, x, y);
        clean();
    }

    private void clean() {
        double[] m = new double[6];
        at.getMatrix(m);
        double e = (Math.abs(m[0]) + Math.abs(m[1]) + Math.abs(m[2]) + Math.abs(m[3])) * 1e-9;
        boolean changed = false;
        for(int i = 0; i < 4; i++) if(m[i] != 0 && Math.abs(m[i]) < e) {
            m[i] = 0;
            changed = true;
        }
        if(changed) at = new AffineTransform(m);
    }

    public void scale(double x, double y) {
        at.scale(x, y);
    }

    public void shear(double x, double y) {
        at.shear(x, y);
    }

    /* ----- clip ----- */

    private static Shape[] with(Shape[] clip, Shape s) {
        if(clip.length == 1 && clip[0] instanceof Rectangle2D && s instanceof Rectangle2D) {
            Rectangle2D a = (Rectangle2D)clip[0], b = (Rectangle2D)s;
            double x = Math.max(a.getX(), b.getX()), y = Math.max(a.getY(), b.getY());
            return new Shape[] { new Rectangle2D.Double(x, y, Math.max(0, Math.min(a.getMaxX(), b.getMaxX()) - x),
                                                       Math.max(0, Math.min(a.getMaxY(), b.getMaxY()) - y)) };
        }
        Shape[] all = new Shape[clip.length + 1];
        System.arraycopy(clip, 0, all, 0, clip.length);
        all[clip.length] = s;
        return all;
    }

    /** The box around what is not cut off, on the paper; null: nothing is */
    private Rectangle2D box() {
        if(clip.length == 0) return null;
        Rectangle2D r = clip[0].getBounds2D();
        for(int i = 1; i < clip.length; i++) {
            Rectangle2D b = clip[i].getBounds2D();
            if(!r.intersects(b)) return new Rectangle2D.Double(r.getX(), r.getY(), 0, 0);
            r = r.createIntersection(b);
        }
        return r;
    }

    public void clip(Shape s) {
        clip = s == null ? Output.NONE : with(clip, toPaper(s));
    }

    public void clipRect(int x, int y, int width, int height) {
        clip(new Rectangle(x, y, width, height));
    }

    public void setClip(Shape s) {
        clip = s == null ? Output.NONE : new Shape[] { toPaper(s) };
    }

    public void setClip(int x, int y, int width, int height) {
        setClip(new Rectangle(x, y, width, height));
    }

    public Shape getClip() {
        if(clip.length == 0) return null;
        if(clip.length == 1) return toUser(clip[0]);
        Area a = new Area(clip[0]);
        for(int i = 1; i < clip.length; i++) a.intersect(new Area(clip[i]));
        return toUser(a);
    }

    public Rectangle getClipBounds() {
        Rectangle2D r = box();
        return r == null ? null : toUser(r).getBounds();
    }

    public boolean hitClip(int x, int y, int width, int height) {
        Rectangle2D r = box();
        return r == null || toPaper(new Rectangle(x, y, width, height)).getBounds2D().intersects(r);
    }

    public boolean hit(Rectangle rect, Shape s, boolean onStroke) {
        if(onStroke) s = stroke.createStrokedShape(s);
        return at.createTransformedShape(s).intersects(rect);
    }

    /* ----- state ----- */

    public Color getColor() {
        return color;
    }

    public void setColor(Color c) {
        if(c != null) paint = color = c;
    }

    public Paint getPaint() {
        return paint;
    }

    public void setPaint(Paint p) {
        if(p == null) return;
        paint = p;
        if(p instanceof Color) color = (Color)p;
    }

    public Color getBackground() {
        return background;
    }

    public void setBackground(Color c) {
        background = c;
    }

    public Font getFont() {
        return font;
    }

    public void setFont(Font f) {
        if(f != null) font = f;
    }

    public Stroke getStroke() {
        return stroke;
    }

    public void setStroke(Stroke s) {
        if(s != null) stroke = s;
    }

    public Composite getComposite() {
        return composite;
    }

    public void setComposite(Composite c) {
        if(c != null) composite = c;
    }

    /** Paper has nothing to turn round */
    public void setPaintMode() {
        composite = AlphaComposite.SrcOver;
    }

    public void setXORMode(Color c) {
    }

    public Object getRenderingHint(RenderingHints.Key key) {
        return hints.get(key);
    }

    public void setRenderingHint(RenderingHints.Key key, Object value) {
        if(value == null) hints.remove(key);
        else hints.put(key, value);
    }

    public RenderingHints getRenderingHints() {
        return (RenderingHints)hints.clone();
    }

    public void setRenderingHints(Map m) {
        hints = new RenderingHints(null);
        addRenderingHints(m);
    }

    public void addRenderingHints(Map m) {
        hints.putAll(m);
    }

    public GraphicsConfiguration getDeviceConfiguration() {
        return GraphicsEnvironment.getLocalGraphicsEnvironment().getDefaultScreenDevice().getDefaultConfiguration();
    }

    public FontRenderContext getFontRenderContext() {
        return screen ? SCREEN : CONTEXT;
    }

    public FontMetrics getFontMetrics(Font f) {
        return screen ? Toolkit.getDefaultToolkit().getFontMetrics(f) : new PaperMetrics(f);
    }

    /* ----- shapes ----- */

    private int alpha() {
        if(!(composite instanceof AlphaComposite)) return 255;
        AlphaComposite a = (AlphaComposite)composite;
        if(a.getRule() == AlphaComposite.CLEAR || a.getRule() == AlphaComposite.DST) return 0;
        return Math.round(a.getAlpha() * 255);
    }

    private int argb(Color c) {
        int a = alpha(), v = c.getRGB();
        return a == 255 ? v : v & 0xFFFFFF | (v >>> 24) * a / 255 << 24;
    }

    public void fill(Shape s) {
        if(out == Output.NOTHING) return;
        if(!closed) paper(toPaper(s));
    }

    /** Fills a shape on the paper with the current colour or pattern */
    private void paper(Shape s) {
        if(out == Output.NOTHING) return;
        if(paint instanceof Color) {
            int c = argb((Color)paint);
            if(c >>> 24 != 0) out.fill(s, c, clip);
        }
        else pattern(s);
    }

    public void draw(Shape s) {
        if(out == Output.NOTHING) return;
        if(closed) return;
        if(!(stroke instanceof BasicStroke)) {
            fill(stroke.createStrokedShape(s));
            return;
        }
        BasicStroke b = (BasicStroke)stroke;
        double k = Math.sqrt(Math.abs(at.getDeterminant()));
        double[] d = { 0, 0, 1, 0, 0, 1 };
        at.transform(d, 0, d, 0, 3);
        double kx = Point2D.distance(d[0], d[1], d[2], d[3]), ky = Point2D.distance(d[0], d[1], d[4], d[5]);
        Shape on;
        if(Math.abs(kx - ky) > 0.02 * k && b.getLineWidth() * k > 2)
            // Wider in one direction than in the other
            on = toPaper(new Stroker(b.getLineWidth(), b.getEndCap(), b.getLineJoin(), b.getMiterLimit(),
                                     b.getDashArray(), b.getDashPhase()).outline(s));
        else {
            float width = Math.max(1, (float)(b.getLineWidth() * k));
            float[] dash = b.getDashArray();
            if(dash != null) {
                float[] scaled = new float[dash.length];
                for(int i = 0; i < dash.length; i++) scaled[i] = (float)(dash[i] * k);
                dash = scaled;
            }
            Shape line = toPaper(s);
            if(paint instanceof Color) {
                int c = argb((Color)paint);
                if(c >>> 24 != 0) out.stroke(line, width, b.getEndCap(), b.getLineJoin(), b.getMiterLimit(), dash,
                                             (float)(b.getDashPhase() * k), c, clip);
                return;
            }
            on = new Stroker(width, b.getEndCap(), b.getLineJoin(), b.getMiterLimit(), dash, (float)(b.getDashPhase() * k)).outline(line);
        }
        paper(on);
    }

    public void drawLine(int x1, int y1, int x2, int y2) {
        draw(new Line2D.Float(x1, y1, x2, y2));
    }

    public void drawRect(int x, int y, int width, int height) {
        if(width >= 0 && height >= 0) draw(new Rectangle(x, y, width, height));
    }

    public void fillRect(int x, int y, int width, int height) {
        if(width > 0 && height > 0) fill(new Rectangle(x, y, width, height));
    }

    public void clearRect(int x, int y, int width, int height) {
        Paint p = paint;
        paint = background == null ? Color.white : background;
        fillRect(x, y, width, height);
        paint = p;
    }

    public void drawRoundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
        draw(new RoundRectangle2D.Float(x, y, width, height, arcWidth, arcHeight));
    }

    public void fillRoundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
        fill(new RoundRectangle2D.Float(x, y, width, height, arcWidth, arcHeight));
    }

    public void drawOval(int x, int y, int width, int height) {
        draw(new Ellipse2D.Float(x, y, width, height));
    }

    public void fillOval(int x, int y, int width, int height) {
        fill(new Ellipse2D.Float(x, y, width, height));
    }

    public void drawArc(int x, int y, int width, int height, int start, int angle) {
        draw(new Arc2D.Float(x, y, width, height, start, angle, Arc2D.OPEN));
    }

    public void fillArc(int x, int y, int width, int height, int start, int angle) {
        fill(new Arc2D.Float(x, y, width, height, start, angle, Arc2D.PIE));
    }

    private static GeneralPath path(int[] x, int[] y, int n, boolean closed) {
        GeneralPath p = new GeneralPath(GeneralPath.WIND_EVEN_ODD, n + 2);
        for(int i = 0; i < n; i++) {
            if(i == 0) p.moveTo(x[0], y[0]);
            else p.lineTo(x[i], y[i]);
        }
        if(closed && n > 0) p.closePath();
        return p;
    }

    public void drawPolyline(int[] x, int[] y, int n) {
        if(n > 0) draw(path(x, y, n, false));
    }

    public void drawPolygon(int[] x, int[] y, int n) {
        if(n > 0) draw(path(x, y, n, true));
    }

    public void fillPolygon(int[] x, int[] y, int n) {
        if(n > 0) fill(path(x, y, n, true));
    }

    /** Nothing can be read back from paper */
    public void copyArea(int x, int y, int width, int height, int dx, int dy) {
    }

    /* ----- gradients and patterns: a picture that is cut off by the shape ----- */

    private static final int ROOM = 120000;

    private void pattern(Shape s) {
        Rectangle2D r = s.getBounds2D(), box = box();
        if(box != null) {
            if(!r.intersects(box)) return;
            r = r.createIntersection(box);
        }
        if(r.getWidth() <= 0 || r.getHeight() <= 0) return;
        // Not more than about 150 pixels for an inch
        double k = Math.max(1, Math.sqrt(Math.abs(base.getDeterminant())) * 72 / 150);
        k = Math.max(k, Math.sqrt(r.getWidth() * r.getHeight() / ROOM));
        int w = Math.max(1, (int)Math.ceil(r.getWidth() / k)), h = Math.max(1, (int)Math.ceil(r.getHeight() / k));
        AffineTransform t = new AffineTransform(r.getWidth() / w, 0, 0, r.getHeight() / h, r.getX(), r.getY()), back;
        try {
            back = at.createInverse();
        }
        catch(NoninvertibleTransformException e) {
            return;
        }
        back.concatenate(t);
        int[] p = new int[w * h];
        if(paint instanceof GradientPaint) gradient((GradientPaint)paint, back, p, w, h);
        else if(paint instanceof TexturePaint) texture((TexturePaint)paint, back, p, w, h);
        else {
            PaintContext c = null;
            try {
                AffineTransform forth = t.createInverse();
                forth.concatenate(at);
                Rectangle all = new Rectangle(0, 0, w, h);
                c = paint.createContext(ColorModel.getRGBdefault(), all, back.createTransformedShape(all).getBounds2D(), forth, hints);
                ColorModel m = c.getColorModel();
                Raster raster = c.getRaster(0, 0, w, h);
                Object data = null;
                for(int y = 0, i = 0; y < h; y++)
                    for(int x = 0; x < w; x++) p[i++] = m.getRGB(data = raster.getDataElements(raster.getMinX() + x, raster.getMinY() + y, data));
            }
            catch(NoninvertibleTransformException e) {
                return;
            }
            finally {
                if(c != null) c.dispose();
            }
        }
        out.image(new Picture(p, w, h).faded(alpha()), t, with(clip, s));
    }

    private static void gradient(GradientPaint g, AffineTransform t, int[] p, int w, int h) {
        double ax = g.getPoint1().getX(), ay = g.getPoint1().getY();
        double dx = g.getPoint2().getX() - ax, dy = g.getPoint2().getY() - ay, square = dx * dx + dy * dy;
        if(square == 0) square = 1e-9;
        dx /= square;
        dy /= square;
        // How far it is at 0, 0, and what a step in each direction adds
        double from = (t.getTranslateX() - ax) * dx + (t.getTranslateY() - ay) * dy;
        double sx = t.getScaleX() * dx + t.getShearY() * dy, sy = t.getShearX() * dx + t.getScaleY() * dy;
        int a = g.getColor1().getRGB(), b = g.getColor2().getRGB();
        int[] colours = new int[257];
        for(int i = 0; i <= 256; i++) {
            int c = 0;
            for(int s = 0; s < 32; s += 8) {
                int u = a >>> s & 255, v = b >>> s & 255;
                c |= u + ((v - u) * i >> 8) << s;
            }
            colours[i] = c;
        }
        boolean cyclic = g.isCyclic();
        for(int y = 0, i = 0; y < h; y++) {
            double v = from + (y + 0.5) * sy + 0.5 * sx;
            for(int x = 0; x < w; x++, v += sx) {
                double k = v;
                if(cyclic) {
                    k = Math.abs(k) % 2;
                    if(k > 1) k = 2 - k;
                }
                p[i++] = colours[k <= 0 ? 0 : k >= 1 ? 256 : (int)(k * 256)];
            }
        }
    }

    private static void texture(TexturePaint g, AffineTransform t, int[] p, int w, int h) {
        BufferedImage image = g.getImage();
        Rectangle2D r = g.getAnchorRect();
        int iw = image.getWidth(), ih = image.getHeight();
        int[] from = image.getRGB(0, 0, iw, ih, null, 0, iw);
        for(int y = 0, i = 0; y < h; y++) {
            for(int x = 0; x < w; x++) {
                double ux = (x + 0.5) * t.getScaleX() + (y + 0.5) * t.getShearX() + t.getTranslateX();
                double uy = (x + 0.5) * t.getShearY() + (y + 0.5) * t.getScaleY() + t.getTranslateY();
                ux = (ux - r.getX()) / r.getWidth();
                uy = (uy - r.getY()) / r.getHeight();
                p[i++] = from[Math.min(ih - 1, (int)((uy - Math.floor(uy)) * ih)) * iw + Math.min(iw - 1, (int)((ux - Math.floor(ux)) * iw))];
            }
        }
    }

    /* ----- text ----- */

    /** From a font of the size 1 to the paper */
    private static AffineTransform letters(Font f, AffineTransform at, double x, double y) {
        AffineTransform t = new AffineTransform(at);
        t.translate(x, y);
        if(f.isTransformed()) t.concatenate(f.getTransform());
        t.scale(f.getSize2D(), f.getSize2D());
        return t;
    }

    private void text(Font f, String s, double x, double y, float[] places) {
        if(out == Output.NOTHING) return;
        if(closed || s.length() == 0) return;
        AffineTransform t = letters(f, at, x, y);
        int number = Outlines.number(f);
        if(screen && places == null) places = fit(f, s, number, t);
        if(paint instanceof Color) {
            int c = argb((Color)paint);
            if(c >>> 24 != 0) out.text(number, s, t, places, c, clip);
        }
        else paper(outline(number, s, t, places));
    }

    /**
     * Makes a text as wide as it is on the screen: by letters that are up to
     * a third narrower or wider, and by the space between them. They are not
     * higher than there, as they would be cut off at the edges of a line.
     *
     * @param t is changed for that
     * @return where each letter is
     */
    private static float[] fit(Font f, String s, int number, AffineTransform t) {
        int n = s.length();
        Outlines o = Outlines.get(number);
        FontMetrics m = Toolkit.getDefaultToolkit().getFontMetrics(f);
        float paper = o.advance(s), want = m.stringWidth(s) / f.getSize2D();
        float high = (m.getAscent() + m.getDescent()) / f.getSize2D() / (o.ascent + o.descent);
        if(paper <= 0 || want <= 0) return null;
        float by = Math.max(0.67f, Math.min(want / paper, 1.33f)), space = (want / by - paper) / n, x = 0;
        t.scale(by, Math.max(0.5f, Math.min(high, 1)));
        float[] places = new float[n];
        for(int i = 0; i < n; i++) {
            places[i] = x;
            x += o.advance(s.charAt(i)) + space;
        }
        return places;
    }

    static GeneralPath outline(int number, String s, AffineTransform t, float[] places) {
        GeneralPath path = new GeneralPath(GeneralPath.WIND_NON_ZERO);
        Outlines o = Outlines.get(number);
        AffineTransform one = new AffineTransform(t);
        double at = 0, x = t.getTranslateX(), y = t.getTranslateY(), dx = t.getScaleX(), dy = t.getShearY();
        for(int i = 0; i < s.length(); i++) {
            if(places != null) at = places[i];
            one.setTransform(dx, dy, t.getShearX(), t.getScaleY(), x + dx * at, y + dy * at);
            o.append(path, s.charAt(i), one);
            at += o.advance(s.charAt(i));
        }
        return path;
    }

    public void drawString(String s, int x, int y) {
        text(font, s, x, y, null);
    }

    public void drawString(String s, float x, float y) {
        text(font, s, x, y, null);
    }

    public void drawString(AttributedCharacterIterator i, int x, int y) {
        drawString(i, (float)x, (float)y);
    }

    public void drawString(AttributedCharacterIterator i, float x, float y) {
        StringBuffer b = new StringBuffer();
        for(char c = i.first(); c != AttributedCharacterIterator.DONE; ) {
            int end = i.getRunLimit();
            b.setLength(0);
            for(; c != AttributedCharacterIterator.DONE && i.getIndex() < end; c = i.next()) b.append(c);
            // (the attributes of the last character)
            int now = i.getIndex();
            i.setIndex(Math.max(i.getBeginIndex(), Math.min(now, i.getEndIndex()) - 1));
            Map m = i.getAttributes();
            i.setIndex(now);
            x += run(b.toString(), m, x, y);
            c = now >= i.getEndIndex() ? AttributedCharacterIterator.DONE : i.current();
        }
    }

    /** Draws characters with the same attributes, and returns their width */
    private float run(String s, Map m, float x, float y) {
        Font f = (Font)m.get(TextAttribute.FONT);
        if(f == null) f = m.get(TextAttribute.FAMILY) != null || m.get(TextAttribute.SIZE) != null || m.get(TextAttribute.WEIGHT) != null ||
                          m.get(TextAttribute.POSTURE) != null ? Font.getFont(m) : font;
        Outlines o = Outlines.get(f);
        float size = f.getSize2D(), w = screen ? Toolkit.getDefaultToolkit().getFontMetrics(f).stringWidth(s) : o.advance(s) * size;
        Paint old = paint, back = (Paint)m.get(TextAttribute.BACKGROUND), fore = (Paint)m.get(TextAttribute.FOREGROUND);
        if(back != null) {
            paint = back;
            fill(new Rectangle2D.Float(x, y - o.ascent * size, w, (o.ascent + o.descent) * size));
        }
        paint = fore != null ? fore : old;
        text(f, s, x, y, null);
        if(m.get(TextAttribute.UNDERLINE) != null)
            fill(new Rectangle2D.Float(x, y + o.underline * size, w, o.thickness * size));
        if(TextAttribute.STRIKETHROUGH_ON.equals(m.get(TextAttribute.STRIKETHROUGH)))
            fill(new Rectangle2D.Float(x, y - 0.3f * size, w, o.thickness * size));
        paint = old;
        return w;
    }

    public void drawGlyphVector(GlyphVector v, float x, float y) {
        if(!IntuiToolkit.draw(this, v, x, y)) fill(v.getOutline(x, y));
    }

    /* ----- pictures ----- */

    /** Waits until it is loaded: paper cannot be drawn on again later */
    private static boolean load(Image image) {
        if(image.getWidth(null) >= 0 && image.getHeight(null) >= 0 && image instanceof BufferedImage) return true;
        MediaTracker t = new MediaTracker(new Canvas());
        t.addImage(image, 0);
        try {
            t.waitForAll();
        }
        catch(InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        return image.getWidth(null) > 0 && image.getHeight(null) > 0;
    }

    /** The last one: many programs draw the same picture several times */
    private static java.lang.ref.WeakReference lastImage;
    private static java.lang.ref.WeakReference lastPicture;

    private void image(Image image, int x, int y, int w, int h, AffineTransform t, Color back) {
        if(out == Output.NOTHING) return;
        if(closed) return;
        // Only what can be seen
        AffineTransform on = new AffineTransform(at);
        on.concatenate(t);
        Rectangle2D box = box();
        if(box != null) {
            Rectangle2D r = on.createTransformedShape(new Rectangle(0, 0, w, h)).getBounds2D();
            if(!r.intersects(box)) return;
        }
        boolean whole = !(image instanceof BufferedImage) && back == null && x == 0 && y == 0 &&
                        w == image.getWidth(null) && h == image.getHeight(null);
        Picture p = null;
        synchronized(PageGraphics.class) {
            if(whole && lastImage != null && lastImage.get() == image) p = (Picture)lastPicture.get();
        }
        if(p == null) p = Picture.of(image, x, y, w, h, back);
        if(p == null) return;
        if(whole) synchronized(PageGraphics.class) {
            lastImage = new java.lang.ref.WeakReference(image);
            lastPicture = new java.lang.ref.WeakReference(p);
        }
        int a = alpha();
        if(a != 0) out.image(p.faded(a), on, clip);
    }

    public boolean drawImage(Image image, AffineTransform t, ImageObserver o) {
        if(image != null && load(image)) image(image, 0, 0, image.getWidth(null), image.getHeight(null), t == null ? new AffineTransform() : t, null);
        return true;
    }

    public void drawImage(BufferedImage image, BufferedImageOp op, int x, int y) {
        drawImage(op == null ? image : op.filter(image, null), x, y, null);
    }

    public void drawRenderedImage(RenderedImage image, AffineTransform t) {
        if(image instanceof BufferedImage) {
            drawImage((BufferedImage)image, t, null);
            return;
        }
        BufferedImage b = new BufferedImage(image.getColorModel(), image.copyData(null), image.getColorModel().isAlphaPremultiplied(), null);
        AffineTransform moved = new AffineTransform(t);
        moved.translate(image.getMinX(), image.getMinY());
        drawImage(b, moved, null);
    }

    public void drawRenderableImage(RenderableImage image, AffineTransform t) {
        drawRenderedImage(image.createDefaultRendering(), t);
    }

    public boolean drawImage(Image image, int x, int y, ImageObserver o) {
        return drawImage(image, x, y, (Color)null, o);
    }

    public boolean drawImage(Image image, int x, int y, Color back, ImageObserver o) {
        if(image != null && load(image))
            image(image, 0, 0, image.getWidth(null), image.getHeight(null), AffineTransform.getTranslateInstance(x, y), back);
        return true;
    }

    public boolean drawImage(Image image, int x, int y, int width, int height, ImageObserver o) {
        return drawImage(image, x, y, width, height, null, o);
    }

    public boolean drawImage(Image image, int x, int y, int width, int height, Color back, ImageObserver o) {
        if(image == null || !load(image)) return true;
        int w = image.getWidth(null), h = image.getHeight(null);
        if(width < 0) width = height < 0 ? w : w * height / h;
        if(height < 0) height = h * width / w;
        return drawImage(image, x, y, x + width, y + height, 0, 0, w, h, back, o);
    }

    public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, ImageObserver o) {
        return drawImage(image, dx1, dy1, dx2, dy2, sx1, sy1, sx2, sy2, null, o);
    }

    public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color back, ImageObserver o) {
        if(image == null || !load(image) || dx1 == dx2 || dy1 == dy2 || sx1 == sx2 || sy1 == sy2) return true;
        // From the pixels to the place
        double kx = (double)(dx2 - dx1) / (sx2 - sx1), ky = (double)(dy2 - dy1) / (sy2 - sy1);
        int x = Math.max(0, Math.min(sx1, sx2)), y = Math.max(0, Math.min(sy1, sy2));
        int w = Math.min(image.getWidth(null), Math.max(sx1, sx2)) - x, h = Math.min(image.getHeight(null), Math.max(sy1, sy2)) - y;
        if(w > 0 && h > 0) image(image, x, y, w, h, new AffineTransform(kx, 0, 0, ky, dx1 + (x - sx1) * kx, dy1 + (y - sy1) * ky), back);
        return true;
    }
}

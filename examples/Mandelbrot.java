/*
 * Mandelbrot.java - JAmiga example: drawing from a worker, integer maths
 *
 * The picture is computed in the main thread and drawn row by row, so
 * the window can be closed or resized at any time; a new window size
 * computes the picture again at that size. Fixed point arithmetic
 * (12 bit fraction), so it needs no floating point and runs on a plain
 * 68000. Click into the picture to zoom in (half size) there, any key
 * zooms out again. Two numbers as arguments are the size of the picture.
 *
 * MandelbrotFPU does the same with doubles. To compare both, each prints
 * the time for its picture, without drawing: see measure().
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;

public class Mandelbrot extends Frame {
    // steps for a point that stays black: at the start, and more per zoom
    static final int STEPS = 32, MORE = 16;
    static final Color[] PALETTE = new Color[16];
    static {
        for (int i = 0; i < 16; i++)
            PALETTE[i] = new Color((i * 16) & 255, (i * 48) & 255, 255 - i * 16);
    }

    // view: centre and width in 1/4096 units
    private int cx = -3072, cy = 0, span = 3 * 4096;
    int zoom;           // how often it is zoomed in
    // picture size (the inside of the window) and its pixels
    int w, h;
    int[] pixels;
    int max = STEPS;    // steps for a black point of this picture
    int rowsDone;       // rows of pixels[] that are computed
    int painted;        // rows already given to the screen
    int drawn;          // rows that are on the screen
    boolean restart = true;

    public Mandelbrot(String title, int width, int height) {
        super(title);
        w = width;
        h = height;
        pixels = new int[w * h];
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        addMouseListener(new MouseAdapter() {
            public void mouseClicked(MouseEvent e) {
                Insets in = getInsets();
                int px = e.getX() - in.left, py = e.getY() - in.top;
                synchronized (Mandelbrot.this) {
                    if (px < 0 || py < 0 || px >= w || py >= h) return;
                    zoomIn(px - w / 2, py - h / 2);
                    zoom++;
                    newPicture();
                }
            }
        });
        addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) {
                synchronized (Mandelbrot.this) {
                    zoomOut();
                    zoom--;
                    newPicture();
                }
            }
        });
        addComponentListener(new ComponentAdapter() {
            public void componentResized(ComponentEvent e) { checkSize(); }
        });
    }

    // What is different with doubles: these three methods (and iterate)

    /** Half the width, with the point (dx, dy) from the centre as new centre */
    void zoomIn(int dx, int dy) {
        cx += dx * span / w;
        cy += dy * span / w;
        span = Math.max(span / 2, 1);
    }

    void zoomOut() {
        span *= 2;
    }

    /** Computes one row of a picture with vw x vh points */
    void row(int[] pix, int py, int vw, int vh, int max) {
        int y0 = cy + (py - vh / 2) * span / vw;
        for (int px = 0; px < vw; px++)
            pix[py * vw + px] = iterate(cx + (px - vw / 2) * span / vw, y0, max);
    }

    private static int iterate(int x0, int y0, int max) {
        int x = 0, y = 0;
        for (int i = 0; i < max; i++) {
            int xx = (x * x) >> 12, yy = (y * y) >> 12;
            if (xx + yy > 4 * 4096) return i;
            y = ((x * y) >> 11) + y0;
            x = xx - yy + x0;
        }
        return max;
    }

    /** A new size of the window, or its borders are others than thought */
    void checkSize() {
        Insets in = getInsets();
        int nw = getWidth() - in.left - in.right;
        int nh = getHeight() - in.top - in.bottom;
        synchronized (this) {
            if (nw < 1 || nh < 1 || (nw == w && nh == h)) return;
            w = nw;
            h = nh;
            pixels = new int[w * h];
            newPicture();
        }
    }

    /** Starts the computation again (call with the lock held) */
    void newPicture() {
        restart = true;
        rowsDone = 0;
        painted = 0;
        drawn = 0;
        max = STEPS + MORE * Math.max(zoom, 0);
        notifyAll();
    }

    /*
     * Computes the picture in its own thread, so the window stays usable
     * (close gadget, size gadget, zoom) while it is being drawn: work
     * done in paint() would block all events of the window until it is
     * finished.
     */
    void compute() {
        while (true) {
            int vw, vh, vmax;
            int[] pix;
            synchronized (this) {
                while (!restart) {
                    try { wait(); } catch (InterruptedException e) { return; }
                }
                restart = false;
                vw = w; vh = h; vmax = max; pix = pixels;
            }
            repaint();      // clears what is still there from before
            int py;
            for (py = 0; py < vh; py++) {
                row(pix, py, vw, vh, vmax);
                synchronized (this) {
                    if (restart) break;     // zoomed or resized meanwhile
                    rowsDone = py + 1;
                }
                if ((py & 7) == 7 || py == vh - 1) repaint();
            }
            if (py == vh) measure(pix, vw, vh, vmax);
        }
    }

    /*
     * Computes the finished picture again and prints the time, for a
     * comparison of processors, or of integers with doubles. Nothing is
     * drawn meanwhile. The clock of the Amiga counts in steps of 20 ms, so
     * a fast Amiga computes the picture several times, for a second or more.
     */
    void measure(int[] pix, int vw, int vh, int vmax) {
        synchronized (this) {
            // (a hidden window may never be drawn)
            long end = System.currentTimeMillis() + 5000;
            while (!restart && drawn < vh) {
                long left = end - System.currentTimeMillis();
                if (left <= 0) break;
                try { wait(left); } catch (InterruptedException e) { return; }
            }
        }
        long steps = 0;
        for (int i = 0; i < vw * vh; i++) steps += pix[i];
        int times = 0;
        long t0 = System.currentTimeMillis(), t;
        do {
            for (int py = 0; py < vh; py++) {
                row(pix, py, vw, vh, vmax);
                synchronized (this) {
                    if (restart) return;
                }
            }
            times++;
            t = System.currentTimeMillis() - t0;
        } while (t < 1000);
        System.out.println(getTitle() + " " + vw + "x" + vh + ", max " + vmax + ": "
                           + steps + " steps, " + t / times + " ms, "
                           + t * 1000000 / times / Math.max(steps, 1) + " ns per step");
    }

    public void update(Graphics g) {
        // only the rows that are new since the last update; a new picture
        // starts with a cleared window
        int from, to;
        synchronized (this) {
            from = painted;
            to = rowsDone;
            painted = to;
        }
        if (from == 0 && to == 0) {
            Insets in = getInsets();
            g.clearRect(in.left, in.top, getWidth() - in.left - in.right, getHeight() - in.top - in.bottom);
        }
        drawRows(g, from, to);
        drawn(to);
    }

    /** The rows before this one are on the screen: measure() waits for it */
    synchronized void drawn(int to) {
        if (to <= rowsDone) drawn = to;     // (else there is a new picture)
        notifyAll();
    }

    public void paint(Graphics g) {
        checkSize();
        int to;
        synchronized (this) {
            to = rowsDone;
            painted = to;
        }
        drawRows(g, 0, to);
        drawn(to);
    }

    void drawRows(Graphics g, int from, int to) {
        Insets in = getInsets();
        int[] pix;
        int pw, black;
        synchronized (this) {
            pix = pixels;
            pw = w;
            black = max;
            if (to > h) to = h;
        }
        for (int py = from; py < to; py++) {
            int start = 0, last = -1;
            for (int px = 0; px <= pw; px++) {
                int it = (px == pw) ? -2 : pix[py * pw + px];
                if (it != last) {
                    // draw the run of equal colour before this pixel
                    if (last != -1) {
                        g.setColor(last == black ? Color.black : PALETTE[last & 15]);
                        g.drawLine(in.left + start, in.top + py, in.left + px - 1, in.top + py);
                    }
                    start = px;
                    last = it;
                }
            }
        }
    }

    /** Opens the window and computes, until the window is closed */
    void start() {
        addNotify();        // creates the peer: now getInsets() knows the borders
        Insets in = getInsets();
        setBounds(30, 30, w + in.left + in.right, h + in.top + in.bottom);
        show();
        compute();
    }

    /** Width (i = 0) or height (i = 1) of the picture, 160 x 120 without arguments */
    static int size(String[] args, int i) {
        return args.length == 2 ? Integer.parseInt(args[i]) : 160 - 40 * i;
    }

    public static void main(String[] args) {
        new Mandelbrot("Mandelbrot", size(args, 0), size(args, 1)).start();
    }
}

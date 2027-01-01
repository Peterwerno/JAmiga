/*
 * MandelbrotFPU.java - JAmiga example: the Mandelbrot set with doubles
 *
 * Like Mandelbrot.java, but it calculates with double instead of integers.
 * So it can zoom in much further (until a pixel is about 1E-15 wide) and
 * shows more detail. Made for an Amiga with an FPU (68881, 68882, 68040,
 * 68060, PiStorm) or a PowerPC; it runs without one, too, but slowly.
 * Click into the picture to zoom in (half size) there, any key zooms out
 * again.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;

public class MandelbrotFPU extends Frame {
    static final int W = 320, H = 240, MAXIT = 200;
    static final Color[] PALETTE = new Color[16];
    static {
        for (int i = 0; i < 16; i++)
            PALETTE[i] = new Color((i * 16) & 255, (i * 48) & 255, 255 - i * 16);
    }

    // view: centre and width
    double cx = -0.75, cy = 0, span = 3;
    // picture size (the inside of the window) and its pixels
    int w = W, h = H;
    int[] pixels = new int[W * H];
    int rowsDone;       // rows of pixels[] that are computed
    int painted;        // rows already on the screen
    boolean restart = true;

    public MandelbrotFPU() {
        super("MandelbrotFPU");
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        addMouseListener(new MouseAdapter() {
            public void mouseClicked(MouseEvent e) {
                Insets in = getInsets();
                int px = e.getX() - in.left, py = e.getY() - in.top;
                synchronized (MandelbrotFPU.this) {
                    if (px < 0 || py < 0 || px >= w || py >= h) return;
                    cx += (px - w / 2) * span / w;
                    cy += (py - h / 2) * span / w;
                    span /= 2;
                    newPicture();
                }
            }
        });
        addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) {
                synchronized (MandelbrotFPU.this) {
                    span *= 2;
                    newPicture();
                }
            }
        });
        addComponentListener(new ComponentAdapter() {
            public void componentResized(ComponentEvent e) { checkSize(); }
        });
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
        notify();
    }

    static int iterate(double x0, double y0) {
        double x = 0, y = 0;
        for (int i = 0; i < MAXIT; i++) {
            double xx = x * x, yy = y * y;
            if (xx + yy > 4) return i;
            y = 2 * x * y + y0;
            x = xx - yy + x0;
        }
        return MAXIT;
    }

    /*
     * Computes the picture in its own thread, so the window stays usable
     * (close gadget, size gadget, zoom) while it is being drawn: work
     * done in paint() would block all events of the window until it is
     * finished.
     */
    void compute() {
        while (true) {
            double vcx, vcy, vspan;
            int vw, vh;
            int[] pix;
            synchronized (this) {
                while (!restart) {
                    try { wait(); } catch (InterruptedException e) { return; }
                }
                restart = false;
                vcx = cx; vcy = cy; vspan = span;
                vw = w; vh = h; pix = pixels;
            }
            repaint();      // clears what is still there from before
            long t0 = System.currentTimeMillis();
            int py;
            for (py = 0; py < vh; py++) {
                double y0 = vcy + (py - vh / 2) * vspan / vw;
                for (int px = 0; px < vw; px++)
                    pix[py * vw + px] = iterate(vcx + (px - vw / 2) * vspan / vw, y0);
                synchronized (this) {
                    if (restart) break;     // zoomed or resized meanwhile
                    rowsDone = py + 1;
                }
                if ((py & 7) == 7 || py == vh - 1) repaint();
            }
            if (py == vh)
                System.out.println("MandelbrotFPU " + vw + "x" + vh + ": "
                                   + (System.currentTimeMillis() - t0) + " ms");
        }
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
    }

    public void paint(Graphics g) {
        checkSize();
        int to;
        synchronized (this) {
            to = rowsDone;
            painted = to;
        }
        drawRows(g, 0, to);
    }

    void drawRows(Graphics g, int from, int to) {
        Insets in = getInsets();
        int[] pix;
        int pw;
        synchronized (this) {
            pix = pixels;
            pw = w;
            if (to > h) to = h;
        }
        for (int py = from; py < to; py++) {
            int start = 0, last = -1;
            for (int px = 0; px <= pw; px++) {
                int it = (px == pw) ? -2 : pix[py * pw + px];
                if (it != last) {
                    // draw the run of equal colour before this pixel
                    if (last != -1) {
                        g.setColor(last == MAXIT ? Color.black : PALETTE[last & 15]);
                        g.drawLine(in.left + start, in.top + py, in.left + px - 1, in.top + py);
                    }
                    start = px;
                    last = it;
                }
            }
        }
    }

    public static void main(String[] args) {
        MandelbrotFPU f = new MandelbrotFPU();
        f.addNotify();      // creates the peer: now getInsets() knows the borders
        Insets in = f.getInsets();
        f.setBounds(30, 30, W + in.left + in.right, H + in.top + in.bottom);
        f.show();
        f.compute();
    }
}

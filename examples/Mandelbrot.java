/*
 * Mandelbrot.java - JAmiga example: drawing in paint(), integer maths
 *
 * Fixed point arithmetic (12 bit fraction), so it needs no floating
 * point and runs on a plain 68000. Click into the picture to zoom in
 * (left half size) there, any key zooms out again.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;

public class Mandelbrot extends Frame {
    static final int W = 160, H = 120, MAXIT = 32;
    static final Color[] PALETTE = new Color[16];
    static {
        for (int i = 0; i < 16; i++)
            PALETTE[i] = new Color((i * 16) & 255, (i * 48) & 255, 255 - i * 16);
    }

    // view: centre and width in 1/4096 units
    int cx = -3072, cy = 0, span = 3 * 4096;
    int[] pixels = new int[W * H];
    boolean computed;

    public Mandelbrot() {
        super("Mandelbrot");
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        addMouseListener(new MouseAdapter() {
            public void mouseClicked(MouseEvent e) {
                Insets in = getInsets();
                int px = e.getX() - in.left, py = e.getY() - in.top;
                if (px < 0 || py < 0 || px >= W || py >= H) return;
                cx += (px - W / 2) * span / W;
                cy += (py - H / 2) * span / W;
                span /= 2;
                computed = false;
                repaint();
            }
        });
        addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) {
                span *= 2;
                computed = false;
                repaint();
            }
        });
    }

    int iterate(int x0, int y0) {
        int x = 0, y = 0;
        for (int i = 0; i < MAXIT; i++) {
            int xx = (x * x) >> 12, yy = (y * y) >> 12;
            if (xx + yy > 4 * 4096) return i;
            y = ((x * y) >> 11) + y0;
            x = xx - yy + x0;
        }
        return MAXIT;
    }

    public void update(Graphics g) { paint(g); }

    public void paint(Graphics g) {
        Insets in = getInsets();
        long t0 = System.currentTimeMillis();
        for (int py = 0; py < H; py++) {
            int y0 = cy + (py - H / 2) * span / W;
            int start = 0, last = -1;
            for (int px = 0; px <= W; px++) {
                int it;
                if (px == W) it = -2;
                else if (computed) it = pixels[py * W + px];
                else {
                    it = iterate(cx + (px - W / 2) * span / W, y0);
                    pixels[py * W + px] = it;
                }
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
        if (!computed)
            System.out.println("Mandelbrot: " + (System.currentTimeMillis() - t0) + " ms");
        computed = true;
    }

    public static void main(String[] args) {
        Mandelbrot f = new Mandelbrot();
        f.setBounds(30, 30, W + 8, H + 14);
        Insets in = f.getInsets();
        f.setSize(W + in.left + in.right, H + in.top + in.bottom);
        f.show();
    }
}

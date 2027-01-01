/*
 * MandelbrotFPU.java - JAmiga example: the Mandelbrot set with doubles
 *
 * The same program as Mandelbrot.java with the same picture, but it
 * calculates with double instead of integers. So it can zoom in much
 * further (until a pixel is about 1E-15 wide), and the times of both show
 * how fast the FPU is. Made for an Amiga with an FPU (68881, 68882, 68040,
 * 68060, PiStorm) or a PowerPC; it runs without one, too, but slowly.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

public class MandelbrotFPU extends Mandelbrot {
    // view: centre and width
    private double cx = -0.75, cy = 0, span = 3;

    public MandelbrotFPU(int width, int height) {
        super("MandelbrotFPU", width, height);
    }

    void zoomIn(int dx, int dy) {
        cx += dx * span / w;
        cy += dy * span / w;
        span /= 2;
    }

    void zoomOut() {
        span *= 2;
    }

    void row(int[] pix, int py, int vw, int vh, int max) {
        double y0 = cy + (py - vh / 2) * span / vw;
        for (int px = 0; px < vw; px++)
            pix[py * vw + px] = iterate(cx + (px - vw / 2) * span / vw, y0, max);
    }

    private static int iterate(double x0, double y0, int max) {
        double x = 0, y = 0;
        for (int i = 0; i < max; i++) {
            double xx = x * x, yy = y * y;
            if (xx + yy > 4) return i;
            y = 2 * x * y + y0;
            x = xx - yy + x0;
        }
        return max;
    }

    public static void main(String[] args) {
        new MandelbrotFPU(size(args, 0), size(args, 1)).start();
    }
}

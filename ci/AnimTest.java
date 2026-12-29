import java.awt.*;
import java.awt.image.*;
import java.io.*;
import java.util.Vector;
import javax.swing.*;

/**
 * Animated GIFs on an (emulated) Amiga: do the frames come in the right
 * order and time, do they stop when nobody looks, and at their end?
 *
 * Usage: java -cp test/ AnimTest <Kugel.gif>
 */
public class AnimTest {
    static int errors;

    static void check(String name, boolean ok) {
        System.out.println((ok ? "ok    " : "WRONG ") + name);
        if(!ok) errors++;
    }

    static void word(ByteArrayOutputStream out, int v) {
        out.write(v);
        out.write(v >> 8);
    }

    /**
     * A GIF of 20 x 10 with one frame for each colour, in a rectangle of
     * its own that starts one pixel further right each time
     *
     * @param loops (int) 0: for ever, -1: no information
     * @param delay (int) 1/100 s
     */
    static byte[] gif(int frames, int loops, int delay, int dispose) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] head = { 'G', 'I', 'F', '8', '9', 'a', 20, 0, 10, 0, (byte)0x81, 0, 0 };
        out.write(head, 0, head.length);
        // black, white, black, transparent
        byte[] colours = { 0, 0, 0, -1, -1, -1, 0, 0, 0, 77, 77, 77 };
        out.write(colours, 0, colours.length);
        if(loops >= 0) {
            byte[] app = { 0x21, -1, 11, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, (byte)loops, 0, 0 };
            out.write(app, 0, app.length);
        }
        for(int i = 0; i < frames; i++) {
            byte[] control = { 0x21, (byte)0xF9, 4, (byte)(dispose << 2 | 1), (byte)delay, 0, 3, 0, 0x2C };
            out.write(control, 0, control.length);
            // The first one fills the picture with white, the others are black and 2 x 10
            int x = i == 0 ? 0 : i, w = i == 0 ? 20 : 2, n = 10 * w, colour = i == 0 ? 1 : 0;
            word(out, x);
            word(out, 0);
            word(out, w);
            word(out, 10);
            out.write(0);
            out.write(2);
            // Codes of 3 bits: clear (4) before every second pixel
            byte[] bits = new byte[(3 * (n + (n + 1) / 2 + 1) + 7) / 8];
            int at = 0;
            for(int k = 0; k <= n; k++) {
                if(k < n && k % 2 == 0) {
                    bits[at + 2 >> 3] |= 1 << (at + 2 & 7);
                    at += 3;
                }
                int code = k < n ? colour : 5;
                for(int b = 0; b < 3; b++, at++) if((code >> b & 1) != 0) bits[at >> 3] |= 1 << (at & 7);
            }
            out.write(bits.length);
            out.write(bits, 0, bits.length);
            out.write(0);
        }
        out.write(';');
        return out.toByteArray();
    }

    /** What the frame looks like: where its black pixels of the first row are */
    static String look(Component c, Image i) throws Exception {
        Image copy = c.createImage(20, 10);
        Graphics g = copy.getGraphics();
        g.setColor(Color.white);
        g.fillRect(0, 0, 20, 10);
        g.drawImage(i, 0, 0, null);
        g.dispose();
        int[] p = new int[20 * 10];
        new PixelGrabber(copy, 0, 0, 20, 10, p, 0, 20).grabPixels();
        copy.flush();
        StringBuffer s = new StringBuffer();
        for(int x = 0; x < 20; x++) {
            boolean dark = (p[x] & 0xFF00) < 0x8000;
            if(dark != (p[9 * 20 + x] & 0xFF00) < 0x8000) return "rows differ";
            s.append(dark ? '#' : '.');
        }
        String line = s.toString();
        return line.substring(0, 8);
    }

    /** Draws the frames as they come and takes notes */
    static class Observer implements ImageObserver {
        final Component c;
        final Vector looks = new Vector();
        long first, last;
        boolean draws = true, flushes, end;
        int calls;

        Observer(Component c) {
            this.c = c;
        }

        public synchronized boolean imageUpdate(Image i, int flags, int x, int y, int w, int h) {
            if((flags & (ALLBITS | ERROR)) != 0) end = true;
            if((flags & FRAMEBITS) != 0) {
                calls++;
                last = System.currentTimeMillis();
                if(first == 0) first = last;
                if(draws) try {
                    looks.addElement(look(c, i));
                    // look() draws without an observer; that is what starts the next one
                    c.getGraphics().drawImage(i, 0, 30, this);
                    // Here nobody draws it again after that, which would load it
                    if(flushes) i.flush();
                }
                catch(Exception e) {
                    looks.addElement(e.toString());
                }
            }
            notifyAll();
            return !end;
        }

        synchronized void await(int n, long ms) throws InterruptedException {
            long stop = System.currentTimeMillis() + ms;
            while(calls < n && !end) {
                long left = stop - System.currentTimeMillis();
                if(left <= 0) return;
                wait(left);
            }
        }

        synchronized void awaitEnd(long ms) throws InterruptedException {
            long stop = System.currentTimeMillis() + ms;
            while(!end) {
                long left = stop - System.currentTimeMillis();
                if(left <= 0) return;
                wait(left);
            }
        }
    }

    static Image image(byte[] b) {
        return Toolkit.getDefaultToolkit().createImage(b);
    }

    static final String[] ADDED = { "........", ".##.....", ".###....", ".####..." };
    static final String[] ALONE = { "........", ".##.....", "..##....", "...##..." };

    static void sequence(String name, Vector looks, int n, String[] want) {
        boolean ok = looks.size() >= n;
        for(int i = 0; i < looks.size(); i++) ok &= looks.elementAt(i).equals(want[i % want.length]);
        check(name + (ok ? "" : ": " + looks), ok);
    }

    /** A component that counts how often it is drawn */
    static class Seen extends JLabel {
        int n;
        Seen(Icon i) { super(i); }
        protected void paintComponent(Graphics g) {
            n++;
            super.paintComponent(g);
        }
    }

    static class SeenButton extends JButton {
        int n;
        SeenButton(Icon i) { super(i); }
        protected void paintComponent(Graphics g) {
            n++;
            super.paintComponent(g);
        }
    }

    /** Pictures and other things, all at once or one by one */
    static int[] together(Component c, Image i, boolean once) throws Exception {
        Image copy = c.createImage(160, 100);
        Graphics g = copy.getGraphics();
        g.setColor(Color.black);
        g.fillRect(0, 0, 160, 100);
        g.setClip(3, 2, 150, 90);
        boolean began = once && de.jamiga.intuition.peer.IntuiWindowGfx.beginPaint(g);
        if(once && !began) throw new Exception("beginPaint()");
        g.setColor(Color.white);
        g.fillRect(5, 5, 140, 80);
        g.drawImage(i, -10, -10, null);
        g.drawImage(i, 50, 20, 90, 35, null);
        g.drawImage(i, 140, 60, 60, 90, 10, 5, 50, 70, null);
        g.setColor(Color.black);
        g.drawLine(0, 0, 159, 99);
        g.drawString("above", 60, 50);
        g.clipRect(100, 10, 31, 80);
        g.drawImage(i, 90, 15, null);
        if(began) de.jamiga.intuition.peer.IntuiWindowGfx.endPaint(g);
        g.dispose();
        int[] p = new int[160 * 100];
        new PixelGrabber(copy, 0, 0, 160, 100, p, 0, 160).grabPixels();
        copy.flush();
        return p;
    }

    static void test(String[] args) throws Exception {
        Frame f = new Frame("AnimTest");
        f.setSize(200, 120);
        f.setVisible(true);

        // For ever, all frames stay in memory from the second round on
        Image i = image(gif(4, 0, 10, 1));
        Observer o = new Observer(f);
        f.prepareImage(i, o);
        o.await(13, 30000);
        long ms = (o.last - o.first) / Math.max(1, o.calls - 1);
        sequence("frames over each other, three rounds", o.looks, 13, ADDED);
        check("time of a frame 100 ms: " + (ms >= 95 && ms < 400 ? "ok" : ms + " ms"), ms >= 95 && ms < 400);
        check("the image never is complete", !o.end && (f.checkImage(i, null) & ImageObserver.FRAMEBITS) != 0 && (f.checkImage(i, null) & ImageObserver.ALLBITS) == 0);
        PixelGrabber g = new PixelGrabber(i, 0, 0, -1, -1, true);
        check("its pixels: the first frame", g.grabPixels() && g.getWidth() == 20 && ((int[])g.getPixels())[1] == 0xFFFFFFFF);

        // Nobody draws it: it waits
        synchronized(o) { o.draws = false; }
        Thread.sleep(1000);
        int n = o.calls;
        Thread.sleep(1000);
        check("waits when nobody draws it", o.calls == n);
        synchronized(o) { o.draws = true; }
        f.getGraphics().drawImage(i, 0, 30, o);
        o.await(n + 3, 10000);
        check("goes on when it is drawn again", o.calls >= n + 3);
        synchronized(o) { o.flushes = true; }
        Thread.sleep(1000);
        n = o.calls;
        Thread.sleep(500);
        check("flush() ends it", o.calls == n);

        // Two rounds, and each frame alone
        i = image(gif(4, 1, 5, 3));
        o = new Observer(f);
        f.prepareImage(i, o);
        o.awaitEnd(30000);
        sequence("frames that restore what was there", o.looks, 8, ALONE);
        check("ends after two rounds, " + o.calls + " frames", o.end && o.calls == 8 && look(f, i).equals(ALONE[3]));
        check("complete then", (f.checkImage(i, null) & ImageObserver.ALLBITS) != 0 && f.getGraphics().drawImage(i, 0, 30, null));

        // One round
        i = image(gif(3, -1, 0, 0));
        o = new Observer(f);
        f.prepareImage(i, o);
        o.awaitEnd(30000);
        sequence("one round", o.looks, 3, ADDED);
        check("ends after one round, " + o.calls + " frames", o.end && o.calls == 3);

        // Never kept in memory: two pictures take turns
        i = image(gif(7, -1, 5, 1));
        o = new Observer(f);
        f.prepareImage(i, o);
        o.awaitEnd(30000);
        sequence("one round of more frames", o.looks, 7, new String[] { "........", ".##.....", ".###....", ".####...", ".#####..", ".######.", ".#######" });

        // Scaled
        i = image(gif(4, 0, 10, 1)).getScaledInstance(40, 20, Image.SCALE_FAST);
        Observer scaled = new Observer(f);
        f.prepareImage(i, scaled);
        scaled.await(6, 30000);
        check("scaled", scaled.calls >= 6 && i.getWidth(null) == 40);
        i.flush();

        // Damaged: what is there is shown
        byte[] b = gif(4, 0, 10, 1), part = new byte[b.length - 20];
        System.arraycopy(b, 0, part, 0, part.length);
        i = image(part);
        o = new Observer(f);
        f.prepareImage(i, o);
        o.await(6, 30000);
        check("damaged at the end", o.calls >= 6 && !o.end);
        i.flush();

        // Painted at once, so that nothing flickers: it must look the same
        i = Toolkit.getDefaultToolkit().getImage(args[0]);
        MediaTracker t = new MediaTracker(f);
        t.addImage(i, 0);
        t.waitForAll();
        int[] one = together(f, i, false), all = together(f, i, true);
        int wrong = 0;
        for(int k = 0; k < one.length; k++) if(one[k] != all[k]) wrong++;
        check("the same picture when it is painted at once, " + wrong + " wrong", wrong == 0);
        i.flush();
        f.dispose();

        // Large ones in Swing
        ImageIcon icon = new ImageIcon(args[0]);
        check("ImageIcon", icon.getImageLoadStatus() == MediaTracker.COMPLETE && icon.getIconWidth() == 72);
        JFrame w = new JFrame("AnimTest");
        Seen label = new Seen(icon);
        SeenButton button = new SeenButton(new ImageIcon(args[0]));
        w.getContentPane().add(label, BorderLayout.WEST);
        w.getContentPane().add(button, BorderLayout.EAST);
        w.pack();
        w.setVisible(true);
        for(int k = 0; k < 100 && (label.n < 15 || button.n < 15); k++) Thread.sleep(200);
        check("JLabel", label.n >= 15);
        check("JButton", button.n >= 15);
        long t0 = System.currentTimeMillis();
        n = label.n;
        Thread.sleep(3000);
        System.out.println("time  " + (label.n - n) * 10000 / (System.currentTimeMillis() - t0) + " frames in 10 s for each of the two");
        w.getContentPane().remove(label);
        w.getContentPane().validate();
        Thread.sleep(1000);
        n = label.n;
        int m = button.n;
        Thread.sleep(1500);
        check("a label that was removed is not drawn", label.n == n);
        check("the button still is", button.n > m);
        w.setVisible(false);
        Thread.sleep(1000);
        m = button.n;
        Thread.sleep(1000);
        check("not without its window", button.n == m);
        w.setVisible(true);
        for(int k = 0; k < 50 && button.n < m + 5; k++) Thread.sleep(200);
        check("goes on with it", button.n >= m + 5);
    }

    public static void main(String[] args) throws Exception {
        try {
            test(args);
        }
        catch(Throwable t) {
            t.printStackTrace();
            errors++;
        }
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
        System.exit(0);
    }
}

/*
 * ResizeTest.java - a window whose size changes in many steps is drawn a few
 * times only, and in the end with its last size
 *
 * AmigaOS 4 sends a message for each step while the user pulls at the size
 * gadget; here the program changes the size, which gives the same messages
 * on all systems.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;

public class ResizeTest {
    static final int STEPS = 20;
    static int paints, width, height, errors;

    /** Takes a while to draw, like a page of the example Drucken */
    static class Slow extends Canvas {
        public void paint(Graphics g) {
            Dimension d = getSize();
            g.setColor(Color.blue);
            g.fillRect(0, 0, d.width, d.height);
            try {
                Thread.sleep(200);
            }
            catch(InterruptedException e) {
            }
            synchronized(ResizeTest.class) {
                paints++;
                width = d.width;
                height = d.height;
            }
        }
    }

    static void check(String what, int step, Frame f, Canvas c, int most) throws Exception {
        synchronized(ResizeTest.class) {
            paints = 0;
        }
        for(int i = 0; i < (most == 1 ? 1 : STEPS); i++) {
            Dimension d = f.getSize();
            f.setSize(d.width + step * 2, d.height + step);
            // Short, as steps 100 ms apart count as separate changes
            // (IntuiWindowPeer): setSize() itself takes about 50 ms on an
            // A1200, and a busy machine adds pauses of its own
            Thread.sleep(10);
        }
        Thread.sleep(3000);
        synchronized(ResizeTest.class) {
            Dimension d = c.getSize();
            boolean ok = paints >= 1 && paints <= most && width == d.width && height == d.height;
            if(!ok) errors++;
            System.out.println(what + ": " + (ok ? "ok" : "ERROR, drawn " + paints + " times, last " + width + " x " + height +
                                              ", is " + d.width + " x " + d.height));
        }
    }

    public static void main(String[] args) throws Exception {
        Frame f = new Frame("ResizeTest");
        Slow c = new Slow();
        f.add(c, BorderLayout.CENTER);
        f.add(new Button("Button"), BorderLayout.SOUTH);
        f.setBounds(10, 20, 200, 80);
        f.setVisible(true);
        Thread.sleep(3000);
        check("one larger size", 10, f, c, 1);
        check("one smaller size", -10, f, c, 1);
        // the first step, the last one, and some if the machine is slow
        check("larger in steps", 4, f, c, 5);
        check("smaller in steps", -4, f, c, 5);
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
        System.exit(0);
    }
}

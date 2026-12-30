/*
 * RobotTest.java - java.awt.Robot, BufferStrategy, VolatileImage and windows
 * as large as the screen. The robot uses a window, and reads the screen to
 * see what is there. Runs on a JDK too.
 *
 * Usage: RobotTest [time]     (time: also tells how fast the buffers are)
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.awt.image.*;

public class RobotTest {
    static int errors = 0;

    static void check(String what, boolean ok) {
        System.out.println((ok ? "ok: " : "ERROR: ") + what);
        if (!ok) errors++;
    }

    static void check(String what, Object is, Object wanted) {
        check(what + (wanted.equals(is) ? "" : ": " + is + ", not " + wanted), wanted.equals(is));
    }

    /** What the listeners have seen */
    static StringBuffer log = new StringBuffer();

    static synchronized void log(String s) {
        if (log.length() > 0) log.append(' ');
        log.append(s);
    }

    static synchronized String taken() {
        String s = log.toString();
        log.setLength(0);
        return s;
    }

    static Robot robot;

    /** The colour at a place of a component: B(lack), W(hite) or something else */
    static String at(Component c, int x, int y) {
        Point p = c.getLocationOnScreen();
        return name(robot.getPixelColor(p.x + x, p.y + y));
    }

    static String name(Color c) {
        int r = c.getRed(), g = c.getGreen(), b = c.getBlue();
        return r < 50 && g < 50 && b < 50 ? "B" : r > 200 && g > 200 && b > 200 ? "W" : r + "/" + g + "/" + b;
    }

    static void moveTo(Component c, int x, int y) {
        Point p = c.getLocationOnScreen();
        robot.mouseMove(p.x + x, p.y + y);
    }

    /** Waits until all is done; X11 needs a little longer */
    static void idle() {
        robot.waitForIdle();
        if (System.getProperty("java.vm.name").indexOf("JAmiga") < 0) robot.delay(100);
    }

    static void click(Component c) {
        moveTo(c, c.getWidth() / 2, c.getHeight() / 2);
        robot.mousePress(InputEvent.BUTTON1_MASK);
        robot.mouseRelease(InputEvent.BUTTON1_MASK);
    }

    static void type(int key) {
        robot.keyPress(key);
        robot.keyRelease(key);
    }

    /** Fills a buffer; one half white, one half black, and what comes first */
    static void draw(BufferStrategy s, Component c, boolean left) {
        Graphics g;
        // (twice when the buffer is new, for some programs draw only what is new)
        do g = s.getDrawGraphics(); while (s.contentsRestored());
        int w = c.getWidth(), h = c.getHeight();
        g.setColor(left ? Color.white : Color.black);
        g.fillRect(0, 0, w / 2, h);
        g.setColor(left ? Color.black : Color.white);
        g.fillRect(w / 2, 0, w - w / 2, h);
        g.dispose();
    }

    static void limits() throws AWTException {
        String s = "";
        try { robot.mousePress(1 << 20); } catch (IllegalArgumentException e) { s += "a"; }
        // (a JDK under X11 does not know this)
        try { robot.keyPress(0x7777); if (System.getProperty("java.vendor").indexOf("racle") > 0) s += "b"; }
        catch (IllegalArgumentException e) { s += "b"; }
        try { robot.delay(-1); } catch (IllegalArgumentException e) { s += "c"; }
        try { robot.setAutoDelay(60001); } catch (IllegalArgumentException e) { s += "d"; }
        try { robot.createScreenCapture(new Rectangle(0, 0, 0, 5)); } catch (IllegalArgumentException e) { s += "e"; }
        check("wrong arguments", s, "abcde");
        robot.setAutoDelay(5);
        check("text", robot.toString(), "java.awt.Robot[ autoDelay = 5, autoWaitForIdle = false ]");
        robot.setAutoDelay(0);
    }

    static void buffers(Frame f, Canvas c) throws AWTException {
        String s = "";
        try { new Canvas().createBufferStrategy(2); } catch (IllegalStateException e) { s += "a"; }
        try { c.createBufferStrategy(0); } catch (IllegalArgumentException e) { s += "b"; }
        try { c.createBufferStrategy(2, null); } catch (IllegalArgumentException e) { s += "c"; }
        check("wrong buffers", s, "abc");
        check("no buffers yet", c.getBufferStrategy() == null);

        c.createBufferStrategy(2);
        BufferStrategy b = c.getBufferStrategy();
        check("buffers", b != null && b.getCapabilities() != null);
        draw(b, c, true);
        b.show();
        idle();
        check("shown", at(c, 5, 5) + at(c, c.getWidth() - 5, c.getHeight() - 5), "WB");
        draw(b, c, false);
        check("not shown yet", at(c, 5, 5) + at(c, c.getWidth() - 5, 5), "WB");
        b.show();
        idle();
        check("shown again", at(c, 5, 5) + at(c, c.getWidth() - 5, 5), "BW");
        check("still there", !b.contentsLost());

        // the program draws alone
        c.repaint();
        idle();
        check("only its own repaint()", taken(), "paint");

        // a buffer for the other size
        c.setSize(c.getWidth() - 20, c.getHeight());
        Graphics g = b.getDrawGraphics();
        g.dispose();
        check("new after a change of the size", b.contentsRestored());
        draw(b, c, true);
        b.show();
        idle();
        check("shown in the new size", at(c, 5, 5) + at(c, c.getWidth() - 3, 5), "WB");

        c.createBufferStrategy(3);
        b = c.getBufferStrategy();
        draw(b, c, false);
        b.show();
        idle();
        check("three buffers", at(c, 5, 5) + at(c, c.getWidth() - 3, 5), "BW");

        // that of a window counts from its corner, and leaves its borders alone
        Frame w = new Frame("Buffer");
        w.setIgnoreRepaint(true);
        w.setBounds(f.getX() + 40, f.getY() + 50, 160, 100);
        w.setVisible(true);
        idle();
        robot.delay(300);
        w.createBufferStrategy(2);
        b = w.getBufferStrategy();
        Insets in = w.getInsets();
        g = b.getDrawGraphics();
        g.setColor(Color.black);
        g.fillRect(0, 0, 160, 100);
        g.setColor(Color.white);
        g.fillRect(in.left, in.top, 10, 10);
        ((Graphics2D) g).translate(30, 0);
        g.fillRect(in.left, in.top, 10, 10);
        ((Graphics2D) g).setTransform(new java.awt.geom.AffineTransform());
        g.fillRect(in.left + 60, in.top, 10, 10);
        g.dispose();
        b.show();
        idle();
        s = "";
        for (int x = 0; x < 80; x += 10) s += at(w, in.left + x + 1, in.top + 1);
        check("in a window", s, "WBBWBBWB");
        w.dispose();
        idle();
        // nothing may happen; a JDK does not want this
        try {
            draw(b, w, true);
            b.show();
        }
        catch (IllegalStateException e) {}
    }

    static void images(Canvas c) {
        VolatileImage v = c.createVolatileImage(30, 20);
        check("volatile image", v.getWidth() + "x" + v.getHeight(null) + " " +
              (v.validate(c.getGraphicsConfiguration()) != VolatileImage.IMAGE_INCOMPATIBLE) + v.contentsLost(), "30x20 truefalse");
        Graphics g = v.getGraphics();
        g.setColor(Color.white);
        g.fillRect(0, 0, 15, 20);
        g.setColor(Color.black);
        g.fillRect(15, 0, 15, 20);
        g.dispose();
        BufferedImage b = v.getSnapshot();
        check("snapshot", name(new Color(b.getRGB(3, 3))) + name(new Color(b.getRGB(20, 3))), "WB");
        g = c.getGraphics();
        g.drawImage(v, 10, 10, null);
        g.drawImage(v, 50, 10, null);
        g.dispose();
        idle();
        check("drawn twice", at(c, 12, 12) + at(c, 30, 12) + at(c, 52, 12) + at(c, 70, 12), "WBWB");
        Point p = c.getLocationOnScreen();
        BufferedImage s = robot.createScreenCapture(new Rectangle(p.x + 10, p.y + 10, 30, 20));
        String t = "";
        for (int x = 0; x < 30; x += 5) t += name(new Color(s.getRGB(x, 19)));
        check("part of the screen", s.getWidth() + "x" + s.getHeight() + " " + t, "30x20 WWWBBB");
        Dimension d = Toolkit.getDefaultToolkit().getScreenSize();
        s = robot.createScreenCapture(new Rectangle(d.width - 5, d.height - 5, 10, 10));
        check("past the edge", s.getWidth() == 10 && name(new Color(s.getRGB(9, 9))).equals("B"));
        v.flush();
        check("again after flush()", v.validate(c.getGraphicsConfiguration()) != VolatileImage.IMAGE_INCOMPATIBLE);
    }

    static void input(Canvas c, Button button, TextField text) {
        taken();
        click(button);
        idle();
        check("button", taken(), "action");

        moveTo(c, 10, 10);
        idle();
        taken();
        moveTo(c, 20, 15);
        idle();
        check("moved", taken().endsWith("moved20,15"));
        robot.mousePress(InputEvent.BUTTON1_MASK);
        idle();
        check("pressed", taken(), "pressed1-20,15");
        moveTo(c, 40, 30);
        idle();
        check("dragged", taken().endsWith("dragged40,30"));
        robot.mouseRelease(InputEvent.BUTTON1_MASK);
        idle();
        check("released", taken().startsWith("released1-40,30"));
        robot.mousePress(InputEvent.BUTTON3_MASK);
        robot.mouseRelease(InputEvent.BUTTON3_MASK);
        idle();
        check("right button", taken(), "pressed3-40,30 released3-40,30 clicked3");
        robot.mouseWheel(-1);
        robot.mouseWheel(1);
        idle();
        check("wheel", taken(), "wheel-1 wheel1");

        click(text);
        idle();
        type(KeyEvent.VK_J);
        robot.keyPress(KeyEvent.VK_SHIFT);
        type(KeyEvent.VK_A);
        robot.keyRelease(KeyEvent.VK_SHIFT);
        type(KeyEvent.VK_M);
        type(KeyEvent.VK_X);
        type(KeyEvent.VK_BACK_SPACE);
        type(KeyEvent.VK_Y);
        type(KeyEvent.VK_1);
        type(KeyEvent.VK_LEFT);
        type(KeyEvent.VK_MINUS);
        type(KeyEvent.VK_NUMPAD7);
        idle();
        check("typed", text.getText(), "jAmy-71");
        taken();
        type(KeyEvent.VK_F5);
        idle();
        check("function key", taken().startsWith("key" + KeyEvent.VK_F5));

        keys(c);

        // from the event thread it would wait for ever
        final boolean[] refused = new boolean[1];
        try {
            EventQueue.invokeAndWait(new Runnable() {
                public void run() {
                    try { robot.waitForIdle(); }
                    catch (IllegalThreadStateException e) { refused[0] = true; }
                }
            });
        }
        catch (Exception e) { System.out.println(e); }
        check("not in the event thread", refused[0]);
    }

    /** Each key on its own: a game wants to know how long it is down */
    static void keys(Canvas c) {
        c.addKeyListener(new KeyListener() {
            private void log(String what, KeyEvent e) {
                char k = e.getKeyChar();
                RobotTest.log(what + e.getKeyCode() + (k > 32 && k < 127 ? "" + k : "") + (e.isShiftDown() ? "S" : "")
                    + (e.isControlDown() ? "C" : "") + (e.isAltDown() ? "A" : ""));
            }
            public void keyPressed(KeyEvent e) { log("p", e); }
            public void keyReleased(KeyEvent e) { log("r", e); }
            public void keyTyped(KeyEvent e) { log("t", e); }
        });
        c.requestFocus();
        idle();
        taken();
        robot.keyPress(KeyEvent.VK_A);
        idle();
        check("letter down", taken(), "p65a t0a");
        robot.keyPress(KeyEvent.VK_RIGHT);
        idle();
        check("cursor key too", taken(), "p39");
        robot.keyRelease(KeyEvent.VK_A);
        idle();
        check("letter up", taken(), "r65a");
        robot.keyRelease(KeyEvent.VK_RIGHT);
        idle();
        check("cursor key up", taken(), "r39");
        robot.keyPress(KeyEvent.VK_SHIFT);
        type(KeyEvent.VK_B);
        robot.keyRelease(KeyEvent.VK_SHIFT);
        idle();
        check("shift", taken(), "p16S p66BS t0BS r66BS r16");
        robot.keyPress(KeyEvent.VK_CONTROL);
        robot.keyPress(KeyEvent.VK_SPACE);
        robot.keyRelease(KeyEvent.VK_CONTROL);
        robot.keyRelease(KeyEvent.VK_SPACE);
        idle();
        check("control", taken().startsWith("p17C p32C"));
        type(KeyEvent.VK_ALT);
        idle();
        check("alt", taken(), "p18A r18");

        // Another window comes while a key is down
        if (System.getProperty("java.vm.name").indexOf("JAmiga") >= 0) {
            robot.keyPress(KeyEvent.VK_C);
            idle();
            Frame other = new Frame("Other");
            other.setBounds(100, 60, 120, 60);
            other.setVisible(true);
            idle();
            robot.delay(300);
            check("up when the window is left", taken(), "p67c t0c r67c");
            robot.keyRelease(KeyEvent.VK_C);
            idle();
            check("not twice", taken(), "");
            other.dispose();
            idle();

            PopupMenu menu = new PopupMenu();
            MenuItem item = new MenuItem("One");
            item.addActionListener(new ActionListener() {
                public void actionPerformed(ActionEvent e) { log("One"); }
            });
            menu.add(item);
            c.add(menu);
            menu.show(c, 10, 10);
            idle();
            type(KeyEvent.VK_DOWN);
            type(KeyEvent.VK_ENTER);
            idle();
            check("menu with keys", taken(), "One");
            menu.show(c, 10, 10);
            idle();
            type(KeyEvent.VK_DOWN);
            type(KeyEvent.VK_ESCAPE);
            type(KeyEvent.VK_D);
            idle();
            check("menu closed", taken(), "p68d t0d r68d");
        }
    }

    static void fullScreen() {
        GraphicsDevice d = GraphicsEnvironment.getLocalGraphicsEnvironment().getDefaultScreenDevice();
        Window w = new Window(new Frame());
        w.setIgnoreRepaint(true);
        w.setBounds(50, 40, 100, 60);
        d.setFullScreenWindow(w);
        idle();
        robot.delay(300);
        Dimension s = Toolkit.getDefaultToolkit().getScreenSize();
        check("full screen", w.isShowing() && w.getBounds().equals(new Rectangle(0, 0, s.width, s.height)) && d.getFullScreenWindow() == w);
        w.createBufferStrategy(2);
        BufferStrategy b = w.getBufferStrategy();
        draw(b, w, true);
        b.show();
        idle();
        check("drawn on it", name(robot.getPixelColor(3, s.height - 3)) + name(robot.getPixelColor(s.width - 3, 3)), "WB");
        d.setFullScreenWindow(null);
        idle();
        robot.delay(300);
        check("small again", d.getFullScreenWindow() == null && w.getBounds().equals(new Rectangle(50, 40, 100, 60)));
        w.dispose();
    }

    static void time(Canvas c) {
        c.createBufferStrategy(2);
        BufferStrategy b = c.getBufferStrategy();
        int n = 0;
        long start = System.currentTimeMillis(), t;
        do {
            Graphics g = b.getDrawGraphics();
            g.setColor(Color.black);
            g.fillRect(0, 0, c.getWidth(), c.getHeight());
            g.setColor(Color.white);
            for (int i = 0; i < 5; i++) g.fillRect((n * (i + 1)) % 100, i * 15, 12, 12);
            g.dispose();
            b.show();
            n++;
        } while ((t = System.currentTimeMillis() - start) < 5000);
        System.out.println(c.getWidth() + " x " + c.getHeight() + " with 5 boxes: " + n * 1000 / t + " frames per second");
        Point p = c.getLocationOnScreen();
        start = System.currentTimeMillis();
        for (int i = 0; i < 5; i++) robot.mouseMove(p.x + i, p.y);
        t = System.currentTimeMillis();
        robot.createScreenCapture(new Rectangle(0, 0, 320, 200));
        System.out.println("mouse " + (t - start) / 5 + " ms, 320 x 200 read in " + (System.currentTimeMillis() - t) + " ms");
    }

    public static void main(String[] args) throws Exception {
        robot = new Robot();
        limits();

        Frame f = new Frame("Robot");
        Canvas c = new Canvas() {
            public void paint(Graphics g) { log("paint"); }
        };
        c.setIgnoreRepaint(true);
        Button button = new Button("OK");
        TextField text = new TextField(12);
        Panel p = new Panel();
        p.add(button);
        p.add(text);
        c.setSize(200, 80);
        f.add(c, BorderLayout.CENTER);
        f.add(p, BorderLayout.SOUTH);
        f.pack();
        f.setLocation(60, 40);

        button.addActionListener(new ActionListener() {
            public void actionPerformed(ActionEvent e) { log("action"); }
        });
        c.addMouseListener(new MouseAdapter() {
            private int button(MouseEvent e) {
                return (e.getModifiers() & InputEvent.BUTTON3_MASK) != 0 ? 3 : (e.getModifiers() & InputEvent.BUTTON1_MASK) != 0 ? 1 : 2;
            }
            public void mousePressed(MouseEvent e) { log("pressed" + button(e) + "-" + e.getX() + "," + e.getY()); }
            public void mouseReleased(MouseEvent e) { log("released" + button(e) + "-" + e.getX() + "," + e.getY()); }
            public void mouseClicked(MouseEvent e) { log("clicked" + button(e)); }
        });
        c.addMouseMotionListener(new MouseMotionListener() {
            public void mouseMoved(MouseEvent e) { log("moved" + e.getX() + "," + e.getY()); }
            public void mouseDragged(MouseEvent e) { log("dragged" + e.getX() + "," + e.getY()); }
        });
        c.addMouseWheelListener(new MouseWheelListener() {
            public void mouseWheelMoved(MouseWheelEvent e) { log("wheel" + e.getWheelRotation()); }
        });
        text.addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) { log("key" + e.getKeyCode()); }
        });

        f.setVisible(true);
        idle();
        robot.delay(500);
        taken();
        buffers(f, c);
        images(c);
        robot.delay(300);
        input(c, button, text);
        if (args.length > 0) time(c);
        fullScreen();
        f.dispose();
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
        System.exit(0);
    }
}

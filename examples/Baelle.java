/*
 * Baelle.java - JAmiga example: an animation without flicker
 *
 * Balls bounce in a window. Each picture is drawn into the buffer of a
 * java.awt.image.BufferStrategy first and appears at once with show(). Without
 * the check mark at "Puffer" the program draws into the window itself, and one
 * can see what the buffer is good for.
 *
 * A click into the window throws all balls up; "Vollbild" makes the window as
 * large as the screen, Esc or a click ends that.
 *
 * Usage: Baelle [number of balls]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.awt.image.BufferStrategy;
import java.awt.image.BufferedImage;

public class Baelle extends Frame implements Runnable, ActionListener {
    static final Texte T = new Texte("Baelle");

    static final int SIZE = 28, MOST = 40;
    static final Color[] COLOURS = { new Color(220, 40, 30), new Color(40, 90, 220), new Color(40, 160, 50), new Color(240, 170, 30) };
    /** Pixels per second and second */
    static final double GRAVITY = 250;

    final Image[] pictures = new Image[COLOURS.length];
    final double[] x = new double[MOST], y = new double[MOST], dx = new double[MOST], dy = new double[MOST];
    /** How high each one bounces, as a part of the height */
    final double[] jump = new double[MOST];
    int count;

    final Canvas field = new Canvas();
    final Checkbox buffer = new Checkbox(T.get("buffer"), true);
    final Label speed = new Label(T.get("speed", "000"));
    /** The window that is as large as the screen, or null */
    volatile Window full;
    volatile boolean ended;
    /** Somebody clicked into the window */
    volatile boolean kick;

    Baelle(int count) {
        super(T.get("title"));
        this.count = Math.max(1, Math.min(MOST, count));
        for (int i = 0; i < pictures.length; i++) pictures[i] = ball(COLOURS[i]);
        for (int i = 0; i < MOST; i++) {
            x[i] = Math.random() * 280;
            y[i] = Math.random() * 60;
            dx[i] = Math.random() * 160 - 80;
            jump[i] = 0.4 + Math.random() * 0.6;
        }

        field.setBackground(Color.white);
        // The thread draws all the time: no need for paint()
        field.setIgnoreRepaint(true);
        field.setSize(320, 130);
        field.addMouseListener(new MouseAdapter() {
            public void mousePressed(MouseEvent e) { kick = true; }
        });
        add(field, BorderLayout.CENTER);
        Panel p = new Panel(new FlowLayout(FlowLayout.CENTER, 6, 2));
        p.add(buffer);
        button(p, "+");
        button(p, "-");
        button(p, T.get("full"));
        p.add(speed);
        add(p, BorderLayout.SOUTH);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { ended = true; }
        });
        pack();
        setLocation(40, 25);
    }

    private void button(Panel p, String name) {
        Button b = new Button(name);
        b.addActionListener(this);
        p.add(b);
    }

    /** A ball with a transparent background */
    static Image ball(Color c) {
        BufferedImage i = new BufferedImage(SIZE, SIZE, BufferedImage.TYPE_INT_ARGB);
        Graphics g = i.createGraphics();
        g.setColor(Color.black);
        g.fillOval(0, 0, SIZE - 1, SIZE - 1);
        g.setColor(c);
        g.fillOval(1, 1, SIZE - 3, SIZE - 3);
        g.setColor(Color.white);
        g.fillOval(SIZE / 4, SIZE / 5, SIZE / 4, SIZE / 5);
        g.dispose();
        return i;
    }

    public void actionPerformed(ActionEvent e) {
        String s = e.getActionCommand();
        if (s.equals("+") && count < MOST) count++;
        else if (s.equals("-") && count > 1) count--;
        else if (s.equals(T.get("full"))) fullScreen();
    }

    static GraphicsDevice screen() {
        return GraphicsEnvironment.getLocalGraphicsEnvironment().getDefaultScreenDevice();
    }

    void fullScreen() {
        if (full != null) return;
        final Window w = new Window(this);
        w.setBackground(Color.white);
        w.setIgnoreRepaint(true);
        w.addMouseListener(new MouseAdapter() {
            public void mousePressed(MouseEvent e) { small(); }
        });
        w.addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) { if (e.getKeyCode() == KeyEvent.VK_ESCAPE) small(); }
        });
        screen().setFullScreenWindow(w);
        w.requestFocus();
        w.createBufferStrategy(2);
        full = w;
    }

    void small() {
        Window w = full;
        if (w == null) return;
        full = null;
        screen().setFullScreenWindow(null);
        w.dispose();
    }

    /* ----- the animation, in a thread of its own ----- */

    /** How fast a ball must start to get this high */
    static double speed(double height) {
        return Math.sqrt(2 * GRAVITY * Math.max(1, height));
    }

    /** Moves the balls; seconds: since the last picture */
    void move(double seconds, int width, int height) {
        int right = width - SIZE, bottom = height - SIZE;
        boolean up = kick;
        kick = false;
        for (int i = 0; i < count; i++) {
            if (up) {
                jump[i] = 0.4 + Math.random() * 0.6;
                dy[i] = -speed(bottom * jump[i]);
            }
            dy[i] += GRAVITY * seconds;
            x[i] += dx[i] * seconds;
            y[i] += dy[i] * seconds;
            if (x[i] < 0) { x[i] = 0; dx[i] = Math.abs(dx[i]); }
            if (x[i] > right) { x[i] = right; dx[i] = -Math.abs(dx[i]); }
            if (y[i] > bottom) {
                y[i] = bottom;
                dy[i] = -speed(bottom * jump[i]);
            }
        }
    }

    void draw(Graphics g, int width, int height) {
        g.setColor(Color.white);
        g.fillRect(0, 0, width, height);
        for (int i = 0; i < count; i++) g.drawImage(pictures[i % pictures.length], (int) x[i], (int) y[i], null);
    }

    public void run() {
        field.createBufferStrategy(2);
        long last = System.currentTimeMillis(), second = last;
        int pictures = 0;
        while (!ended) {
            Window w = full;
            Component c = w != null ? (Component) w : field;
            BufferStrategy s = w != null ? w.getBufferStrategy() : field.getBufferStrategy();
            int width = c.getWidth(), height = c.getHeight();
            // The same way in the same time, on a fast Amiga and on a slow one
            long now = System.currentTimeMillis();
            move(Math.min(now - last, 300) / 1000.0, width, height);
            last = now;

            boolean buffered = w != null || buffer.getState();
            Graphics g = buffered ? s.getDrawGraphics() : c.getGraphics();
            if (g != null) {
                draw(g, width, height);
                g.dispose();
                if (buffered) s.show();
            }

            pictures++;
            if (now - second >= 1000) {
                speed.setText(T.get("speed", String.valueOf(pictures * 1000 / (now - second))));
                pictures = 0;
                second = now;
            }
            // Not more than 50 pictures a second, the monitor shows no more
            try {
                Thread.sleep(Math.max(2, 20 - (System.currentTimeMillis() - now)));
            }
            catch (InterruptedException e) {}
        }
        System.exit(0);
    }

    public static void main(String[] args) {
        int n = 6;
        try {
            if (args.length > 0) n = Integer.parseInt(args[0]);
        }
        catch (NumberFormatException e) {
            System.out.println(T.get("usage"));
            return;
        }
        Baelle b = new Baelle(n);
        b.setVisible(true);
        new Thread(b).start();
    }
}

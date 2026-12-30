/*
 * Geisterhand.java - JAmiga example: a program that uses itself
 *
 * java.awt.Robot moves the mouse and presses the keys, as if the user did it:
 * it writes a name into the window, chooses a colour, draws a house and signs
 * it. At last it takes a picture of the window, shows it and saves it as
 * RAM:Geisterhand.png.
 *
 * Usage: Geisterhand [file for the picture]
 *
 * Please leave the mouse alone while it works. Closing the window ends it.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.awt.image.BufferedImage;
import java.io.File;
import java.util.Vector;
import javax.imageio.ImageIO;

public class Geisterhand extends Frame implements ActionListener {
    static final Texte T = new Texte("Geisterhand");

    final TextField name = new TextField(16);
    final Button red = new Button(T.get("red")), blue = new Button(T.get("blue")), again = new Button(T.get("again"));
    final Label status = new Label(T.get("wait"));
    final Paper paper = new Paper();
    final String file;

    /** One can draw on it with the mouse */
    static class Paper extends Canvas implements MouseListener, MouseMotionListener {
        /** The lines (Polygon), and the colour of each */
        final Vector lines = new Vector(), colours = new Vector();
        Color colour = Color.black;

        Paper() {
            setBackground(Color.white);
            setSize(300, 120);
            addMouseListener(this);
            addMouseMotionListener(this);
        }

        public void paint(Graphics g) {
            for (int i = 0; i < lines.size(); i++) {
                Polygon p = (Polygon) lines.elementAt(i);
                g.setColor((Color) colours.elementAt(i));
                g.drawPolyline(p.xpoints, p.ypoints, p.npoints);
            }
        }

        public void mousePressed(MouseEvent e) {
            Polygon p = new Polygon();
            p.addPoint(e.getX(), e.getY());
            lines.addElement(p);
            colours.addElement(colour);
        }

        private void line(MouseEvent e) {
            Polygon p = (Polygon) lines.lastElement();
            Graphics g = getGraphics();
            g.setColor(colour);
            g.drawLine(p.xpoints[p.npoints - 1], p.ypoints[p.npoints - 1], e.getX(), e.getY());
            g.dispose();
            p.addPoint(e.getX(), e.getY());
        }

        public void mouseDragged(MouseEvent e) {
            line(e);
        }

        public void mouseReleased(MouseEvent e) {
            line(e);
        }

        public void mouseClicked(MouseEvent e) {}
        public void mouseEntered(MouseEvent e) {}
        public void mouseExited(MouseEvent e) {}
        public void mouseMoved(MouseEvent e) {}
    }

    Geisterhand(String file) {
        super(T.get("title"));
        this.file = file;
        Panel p = new Panel(new FlowLayout(FlowLayout.LEFT, 6, 2));
        p.add(new Label(T.get("name") + ":"));
        p.add(name);
        p.add(red);
        p.add(blue);
        red.addActionListener(this);
        blue.addActionListener(this);
        again.addActionListener(this);
        again.setEnabled(false);
        add(p, BorderLayout.NORTH);
        add(paper, BorderLayout.CENTER);
        p = new Panel(new BorderLayout());
        p.add(status, BorderLayout.CENTER);
        p.add(again, BorderLayout.EAST);
        add(p, BorderLayout.SOUTH);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        pack();
        setLocation(60, 25);
    }

    public void actionPerformed(ActionEvent e) {
        if (e.getSource() == red) paper.colour = Color.red;
        else if (e.getSource() == blue) paper.colour = Color.blue;
        else start();
    }

    /** The robot waits for the program, so it needs a thread of its own */
    void start() {
        again.setEnabled(false);
        paper.lines.removeAllElements();
        paper.colours.removeAllElements();
        paper.colour = Color.black;
        paper.repaint();
        name.setText("");
        new Thread() {
            public void run() {
                try {
                    work();
                }
                catch (Exception e) {
                    status.setText(e.toString());
                }
                again.setEnabled(true);
            }
        }.start();
    }

    /* ----- the robot ----- */

    Robot robot;
    /** Where the mouse is */
    int x, y;

    /** Moves the mouse slowly, so that one can see it */
    void glide(int toX, int toY) {
        int steps = Math.max(1, Math.max(Math.abs(toX - x), Math.abs(toY - y)) / 8), fromX = x, fromY = y;
        for (int i = 1; i <= steps; i++) {
            robot.mouseMove(fromX + (toX - fromX) * i / steps, fromY + (toY - fromY) * i / steps);
            robot.delay(20);
        }
        x = toX;
        y = toY;
    }

    void click(Component c) {
        Point p = c.getLocationOnScreen();
        glide(p.x + c.getWidth() / 2, p.y + c.getHeight() / 2);
        robot.mousePress(InputEvent.BUTTON1_MASK);
        robot.delay(150);
        robot.mouseRelease(InputEvent.BUTTON1_MASK);
        robot.waitForIdle();
    }

    /** Letters and blanks */
    void write(String s) {
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            int key = c == ' ' ? KeyEvent.VK_SPACE : KeyEvent.VK_A + Character.toUpperCase(c) - 'A';
            boolean large = Character.isUpperCase(c);
            if (large) robot.keyPress(KeyEvent.VK_SHIFT);
            robot.keyPress(key);
            robot.keyRelease(key);
            if (large) robot.keyRelease(KeyEvent.VK_SHIFT);
            robot.delay(120);
        }
        robot.waitForIdle();
    }

    /** A line through these points of the paper: x, y, x, y, ... */
    void draw(int[] points) {
        Point p = paper.getLocationOnScreen();
        glide(p.x + points[0], p.y + points[1]);
        robot.mousePress(InputEvent.BUTTON1_MASK);
        for (int i = 2; i < points.length; i += 2) {
            glide(p.x + points[i], p.y + points[i + 1]);
            robot.waitForIdle();
        }
        robot.mouseRelease(InputEvent.BUTTON1_MASK);
        robot.waitForIdle();
    }

    void work() throws Exception {
        status.setText(T.get("wait"));
        robot = new Robot();
        Point p = getLocationOnScreen();
        x = p.x;
        y = p.y;
        robot.delay(500);
        click(name);
        write(T.get("ghost"));
        click(blue);
        draw(new int[] { 90, 105, 90, 55, 170, 55, 170, 105, 90, 105 });
        draw(new int[] { 120, 105, 120, 75, 140, 75, 140, 105 });
        click(red);
        draw(new int[] { 80, 55, 130, 15, 180, 55, 80, 55 });
        // the smoke
        draw(new int[] { 160, 32, 164, 24, 158, 16, 166, 8 });

        // The window as it is on the screen
        status.setText(T.get("done"));
        robot.waitForIdle();
        BufferedImage picture = robot.createScreenCapture(getBounds());
        boolean saved = ImageIO.write(picture, "png", new File(file));
        status.setText(saved ? T.get("saved", file) : T.get("notSaved"));
        Graphics g = paper.getGraphics();
        g.drawImage(picture, 200, 30, 90, 60, null);
        g.dispose();
    }

    public static void main(String[] args) {
        Geisterhand g = new Geisterhand(args.length > 0 ? args[0] : new File("RAM:").exists() ? "RAM:Geisterhand.png" : "Geisterhand.png");
        g.setVisible(true);
        g.start();
    }
}

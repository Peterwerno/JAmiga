/*
 * Uhr.java - JAmiga example: a clock with Graphics2D
 *
 * The face is drawn once into a BufferedImage, the hands are shapes that
 * Graphics2D turns and scales to the size of the window.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.awt.geom.*;
import java.awt.image.BufferedImage;
import java.util.Calendar;

public class Uhr extends Canvas implements Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Uhr");
    /** The hands for a clock with a radius of 100, pointing to 12 */
    static final Shape HOUR = hand(5, -55), MINUTE = hand(3, -80);

    static final Color SECONDS = new Color(0x6688BB);

    BufferedImage face, sheet;

    static Shape hand(float width, float top) {
        GeneralPath p = new GeneralPath();
        p.moveTo(-width, 12);
        p.lineTo(-width, top + 10);
        p.lineTo(0, top);
        p.lineTo(width, top + 10);
        p.lineTo(width, 12);
        p.closePath();
        return p;
    }

    /** Pixels are higher than wide on a PAL screen */
    static double ratio() {
        Dimension d = Toolkit.getDefaultToolkit().getScreenSize();
        return d.width >= 2 * d.height ? 2 : 1;
    }

    final double ratio = ratio();

    /** The middle becomes 0, 0 and the radius 100 */
    void center(Graphics2D g, int w, int h) {
        double s = Math.min(w / ratio, h) / 210;
        g.translate(w / 2, h / 2);
        g.scale(s * ratio, s);
    }

    void drawFace(int w, int h) {
        face = new BufferedImage(w, h, BufferedImage.TYPE_INT_RGB);
        Graphics2D g = face.createGraphics();
        g.setColor(getBackground());
        g.fillRect(0, 0, w, h);
        center(g, w, h);
        g.setPaint(new GradientPaint(0, -100, Color.white, 0, 100, new Color(0x999999)));
        g.fill(new Ellipse2D.Double(-100, -100, 200, 200));
        g.setColor(Color.black);
        g.setStroke(new BasicStroke(3));
        g.draw(new Ellipse2D.Double(-100, -100, 200, 200));
        for(int i = 0; i < 12; i++) {
            g.setStroke(new BasicStroke(i % 3 == 0 ? 5 : 2));
            g.draw(new Line2D.Double(0, i % 3 == 0 ? -84 : -88, 0, -96));
            g.rotate(Math.PI / 6);
        }
        g.dispose();
        sheet = new BufferedImage(w, h, BufferedImage.TYPE_INT_RGB);
    }

    public void update(Graphics g) {
        paint(g);
    }

    public void paint(Graphics screen) {
        int w = getWidth(), h = getHeight();
        if(w <= 0 || h <= 0) return;
        if(face == null || face.getWidth() != w || face.getHeight() != h) drawFace(w, h);
        Calendar now = Calendar.getInstance();
        int seconds = now.get(Calendar.SECOND);
        double minutes = now.get(Calendar.MINUTE) + seconds / 60.0;
        double hours = now.get(Calendar.HOUR) + minutes / 60;

        Graphics2D g = sheet.createGraphics();
        g.drawImage(face, 0, 0, null);
        center(g, w, h);
        AffineTransform straight = g.getTransform();
        g.setColor(Color.black);
        g.rotate(hours * Math.PI / 6);
        g.fill(HOUR);
        g.setTransform(straight);
        g.rotate(minutes * Math.PI / 30);
        g.fill(MINUTE);
        g.setTransform(straight);
        g.rotate(seconds * Math.PI / 30);
        g.setColor(SECONDS);
        g.draw(new Line2D.Double(0, 20, 0, -86));
        g.dispose();
        screen.drawImage(sheet, 0, 0, null);
    }

    public void run() {
        while(true) {
            repaint();
            try {
                Thread.sleep(1000 - System.currentTimeMillis() % 1000);
            }
            catch(InterruptedException e) {
                return;
            }
        }
    }

    public static void main(String[] args) {
        Frame f = new Frame(T.get("title"));
        f.addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                System.exit(0);
            }
        });
        Uhr u = new Uhr();
        u.setBackground(Color.lightGray);
        f.add(u);
        f.setSize(280, 160);
        f.setVisible(true);
        Thread t = new Thread(u);
        t.setDaemon(true);
        t.start();
    }
}

/*
 * DrawTest.java - how long the AWT controls take to draw
 *
 * Opens the window of examples/Bedienelemente.java and times, in the event
 * thread, drawing the whole window, each of its controls and what typical
 * input makes them draw. The times go to the file given as argument.
 * Usage: java -cp drawtest/,examples.jar DrawTest <file>
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;

public class DrawTest implements Runnable {
    static PrintWriter out;
    static Bedienelemente f;

    static void paint(Component c) {
        c.dispatchEvent(new PaintEvent(c, PaintEvent.PAINT, new Rectangle(0, 0, c.getWidth(), c.getHeight())));
    }

    static void report(String what, long start, int n) {
        long t = System.currentTimeMillis() - start;
        out.println(what + ": " + (t * 10 / n) / 10 + "." + (t * 10 / n) % 10 + " ms");
    }

    static String name(Component c) {
        String s = c.getClass().getName();
        return s.substring(s.lastIndexOf('.') + 1);
    }

    static void each(Container k) {
        for (int i = 0; i < k.getComponentCount(); i++) {
            Component c = k.getComponent(i);
            if (c instanceof Container) each((Container) c);
            else {
                long t = System.currentTimeMillis();
                for (int j = 0; j < 10; j++) paint(c);
                report("  " + name(c) + " " + c.getWidth() + "x" + c.getHeight(), t, 10);
            }
        }
    }

    static void key(Component c, int vk, char ch) {
        long w = System.currentTimeMillis();
        c.dispatchEvent(new KeyEvent(c, KeyEvent.KEY_PRESSED, w, 0, vk, ch));
        if (ch != KeyEvent.CHAR_UNDEFINED)
            c.dispatchEvent(new KeyEvent(c, KeyEvent.KEY_TYPED, w, 0, KeyEvent.VK_UNDEFINED, ch));
    }

    static void mouse(Component c, int id, int x, int y) {
        c.dispatchEvent(new MouseEvent(c, id, System.currentTimeMillis(), InputEvent.BUTTON1_MASK, x, y, 1, false));
    }

    public void run() {
        try {
            long t = System.currentTimeMillis();
            paint(f);
            report("window, first", t, 1);
            t = System.currentTimeMillis();
            for (int i = 0; i < 5; i++) paint(f);
            report("window", t, 5);
            each(f);

            Button b = f.onOff;
            t = System.currentTimeMillis();
            for (int i = 0; i < 10; i++) {
                mouse(b, MouseEvent.MOUSE_PRESSED, 5, 5);
                mouse(b, MouseEvent.MOUSE_RELEASED, -5, -5);
            }
            report("button down and up", t, 10);
            t = System.currentTimeMillis();
            for (int i = 0; i < 10; i++) key(f.name, KeyEvent.VK_X, 'x');
            report("type a letter", t, 10);
            t = System.currentTimeMillis();
            for (int i = 0; i < 6; i++) key(f.list, KeyEvent.VK_DOWN, KeyEvent.CHAR_UNDEFINED);
            report("list, cursor down", t, 6);
            t = System.currentTimeMillis();
            for (int i = 0; i < 20; i++) f.log.append("Zeile " + i + "\n");
            report("text area, append a line", t, 20);
            t = System.currentTimeMillis();
            for (int i = 0; i < 10; i++) f.value.setText(i + " %");
            report("label, new text", t, 10);
            t = System.currentTimeMillis();
            for (int i = 0; i < 10; i++) f.bar.setValue(i * 10);
            report("scrollbar, new value", t, 10);
            out.println("done");
        }
        catch (Throwable e) {
            e.printStackTrace(out);
        }
        out.flush();
        System.exit(0);
    }

    public static void main(String[] args) throws Exception {
        out = new PrintWriter(new FileWriter(args[0]), true);
        long t = System.currentTimeMillis();
        f = new Bedienelemente(null);
        report("create", t, 1);
        t = System.currentTimeMillis();
        f.setVisible(true);
        report("setVisible", t, 1);
        // behind everything the opening of the window has put in the queue
        Thread.sleep(6000);
        EventQueue.invokeLater(new DrawTest());
    }
}

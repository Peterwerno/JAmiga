/*
 * EventTest.java - how long clicks, keys and mouse movements take
 *
 * Opens a window with a few controls and puts Intuition messages into its
 * IDCMP port, as the mouse and the keyboard would. A time is what passes
 * from the message until the program has handled the event, all threads
 * included. In the end it times the garbage collector.
 * Usage: java -cp eventtest/ de.jamiga.intuition.peer.EventTest <file> [part [cold]]
 * Parts: button, checkbox, key, move, still (moves without a listener), gc
 * With JAMIGAPROF=samples only the parts named "warm", the moves
 * without a listener and the garbage are sampled; with "cold" events 2 to 11
 * instead of the warm ones.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.util.*;
import de.jamiga.msg.*;

public class EventTest implements ActionListener, MouseMotionListener, TextListener, ItemListener {
    static final int BUTTONS = de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS;
    static final int MOVE = de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE;
    static final int KEY = de.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY;

    static PrintWriter out;
    static String part;
    static boolean cold;            // sample events 2 to 11, not the warm ones
    int count = 0;
    MessagePort port, replies;
    Frame f = new Frame("EventTest");
    Button button = new Button("Knopf");
    Checkbox box = new Checkbox("Kasten");
    TextField field = new TextField(20);
    Canvas canvas = new Canvas();
    Canvas deaf = new Canvas();
    Vector sent = new Vector();     // no finalize() while the listener has them

    synchronized void done() {
        count++;
        notifyAll();
    }

    public void actionPerformed(ActionEvent e) { done(); }
    public void mouseMoved(MouseEvent e) { done(); }
    public void mouseDragged(MouseEvent e) { }
    public void textValueChanged(TextEvent e) { done(); }
    public void itemStateChanged(ItemEvent e) { done(); }

    /** Sends an IntuiMessage: position in a component */
    void send(int type, int code, Component c, int x, int y) throws Exception {
        for(; c != f; c = c.getParent()) {
            x += c.getX();
            y += c.getY();
        }
        byte[] b = new byte[64];
        b[0] = (byte)(type >> 24); b[1] = (byte)(type >> 16); b[2] = (byte)(type >> 8); b[3] = (byte)type;
        b[4] = (byte)(code >> 8); b[5] = (byte)code;
        b[12] = (byte)(x >> 8); b[13] = (byte)x;
        b[14] = (byte)(y >> 8); b[15] = (byte)y;
        Message m = new Message(b, replies);
        sent.addElement(m);
        port.putMsg(m);
    }

    void event(String what, int i) throws Exception {
        int before = count;
        if(what == "button") {
            send(BUTTONS, 0x68, button, 5, 5);
            send(BUTTONS, 0xE8, button, 5, 5);
        }
        else if(what == "checkbox") {
            send(BUTTONS, 0x68, box, 5, 5);
            send(BUTTONS, 0xE8, box, 5, 5);
        }
        else if(what == "key") {
            int code = de.jamiga.intuition.Input.findKey((char)('a' + i % 26)) & 0x7F;
            send(KEY, code, field, 5, 5);
            send(KEY, code | 0x80, field, 5, 5);
        }
        else send(MOVE, 0, canvas, 5 + i % 50, 5);
        synchronized(this) {
            while(count == before) wait(5000);
        }
    }

    void time(String what, String label, int n, boolean sample) throws Exception {
        if(sample) Runtime.getRuntime().traceMethodCalls(true);
        long t = System.currentTimeMillis();
        for(int i = 0; i < n; i++) event(what, i);
        t = System.currentTimeMillis() - t;
        if(sample) Runtime.getRuntime().traceMethodCalls(false);
        report(what + ", " + label, t, n);
    }

    static void report(String what, long t, int n) {
        t = t * 10 / n;
        out.println(what + ": " + t / 10 + "." + t % 10 + " ms");
    }

    void run() throws Exception {
        Panel p = new Panel(new GridLayout(5, 1));
        p.add(button);
        p.add(box);
        p.add(field);
        p.add(canvas);
        p.add(deaf);
        f.add(p);
        button.addActionListener(this);
        box.addItemListener(this);
        field.addTextListener(this);
        canvas.addMouseMotionListener(this);
        f.setBounds(20, 20, 300, 160);
        f.setVisible(true);
        Thread.sleep(6000);
        port = ((IntuiWindowPeer)f.getPeer()).win.getMessagePort();
        replies = new MessagePort();
        String[] all = { "button", "checkbox", "key", "move" };
        for(int i = 0; i < all.length; i++) {
            if(!wanted(all[i])) continue;
            if(all[i] == "key") send(BUTTONS, 0x68, field, 5, 5);
            if(all[i] == "key") send(BUTTONS, 0xE8, field, 5, 5);
            Thread.sleep(1000);
            time(all[i], "first", 1, false);
            time(all[i], "2 to 11", 10, cold);
            time(all[i], "warming up", 50, false);
            time(all[i], "warm", 50, !cold);
        }
        // movements that nobody listens to, until a click behind them is done
        if(wanted("still")) still();
        if(wanted("gc")) garbage();
        out.println("done");
    }

    static boolean wanted(String s) {
        return part == null || part.equals(s);
    }

    void still() throws Exception {
        for(int i = 0; i < 100; i++) send(MOVE, 0, deaf, 5 + i, 5);
        event("button", 0);
        Runtime.getRuntime().traceMethodCalls(true);
        long t = System.currentTimeMillis();
        for(int i = 0; i < 100; i++) send(MOVE, 0, deaf, 5 + i, 5);
        event("button", 0);
        t = System.currentTimeMillis() - t;
        Runtime.getRuntime().traceMethodCalls(false);
        report("move without a listener", t, 100);
    }

    static final int ROUNDS = 1500;

    void garbage() {
        long t;
        for(int i = 0; i < 4; i++) {
            t = System.currentTimeMillis();
            System.gc();
            report("System.gc()", System.currentTimeMillis() - t, 1);
        }
        Runtime.getRuntime().traceMethodCalls(true);
        // garbage as programs leave it: small strings and arrays
        long longest = 0, all4 = System.currentTimeMillis(), last = all4;
        for(int i = 0; i < ROUNDS; i++) {
            new int[5].toString();
            if(i % 20 == 0) {
                t = System.currentTimeMillis();
                if(t - last > longest) longest = t - last;
                last = t;
            }
        }
        Runtime.getRuntime().traceMethodCalls(false);
        report("garbage, one round", last - all4, ROUNDS);
        report("garbage, longest pause", longest, 1);
    }

    public static void main(String[] args) throws Exception {
        out = new PrintWriter(new FileWriter(args[0]), true);
        if(args.length > 1) part = args[1];
        cold = args.length > 2;
        try {
            new EventTest().run();
        }
        catch(Throwable e) {
            e.printStackTrace(out);
        }
        out.close();
        System.exit(0);
    }
}

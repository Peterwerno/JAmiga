/*
 * MidiSpieler.java - JAmiga example: plays MIDI files (javax.sound.midi)
 *
 *   java MidiSpieler [file or drawer] ...
 *
 * Plays the pieces of the list one after the other. The keyboard shows the
 * notes as they are heard: a receiver gets them from the sequencer.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.util.*;
import javax.sound.midi.*;

public class MidiSpieler extends Frame implements ActionListener, ItemListener, AdjustmentListener, Receiver, Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("MidiSpieler");
    static final int LOWEST = 24, KEYS = 84, WHITE = 49, KEY_WIDTH = 8, KEY_HEIGHT = 44, BLACK_WIDTH = 5, BLACK_HEIGHT = 26;
    static final boolean[] BLACK = { false, true, false, true, false, false, true, false, true, false, true, false };

    final Vector files = new Vector();
    final java.awt.List list = new java.awt.List(6);
    final Button play = new Button(T.get("play")), stop = new Button(T.get("stop")), open = new Button(T.get("file"));
    final Scrollbar position = new Scrollbar(Scrollbar.HORIZONTAL, 0, 5, 0, 5);
    final Scrollbar tempo = new Scrollbar(Scrollbar.HORIZONTAL, 100, 10, 50, 210);
    final Label time = new Label("0:00 / 0:00"), percent = new Label("100 %"), message = new Label("");
    final Keyboard keyboard = new Keyboard();

    Sequencer sequencer;
    // What the thread of the player shall do next
    int wanted = -1, seek = -1;
    boolean halt;
    // What it does
    int playing = -1, length;

    /** The keys. Only those that have changed are drawn again */
    class Keyboard extends Canvas {
        final byte[] sounding = new byte[128];
        final boolean[] shown = new boolean[KEYS];
        boolean asked;

        public Dimension getPreferredSize() { return new Dimension(WHITE * KEY_WIDTH + 1, KEY_HEIGHT + 1); }

        int x(int key) {
            int x = key / 12 * 7 * KEY_WIDTH;
            for (int i = 0; i < key % 12; i++) if (!BLACK[i]) x += KEY_WIDTH;
            return BLACK[key % 12] ? x - BLACK_WIDTH / 2 : x;
        }

        void change(int note, int by) {
            synchronized (this) {
                sounding[note] = (byte) Math.max(0, sounding[note] + by);
                if (asked) return;
                asked = true;
            }
            repaint();
        }

        void clear() {
            synchronized (this) {
                Arrays.fill(sounding, (byte) 0);
            }
            repaint();
        }

        void fill(Graphics g, int k) {
            boolean on = shown[k] = sounding[LOWEST + k] > 0;
            int left = x(k) + 1;
            g.setColor(on ? Color.blue : BLACK[k % 12] ? Color.black : Color.white);
            if (BLACK[k % 12]) {
                g.fillRect(left, 1, BLACK_WIDTH - 1, BLACK_HEIGHT - 1);
                return;
            }
            // a white one leaves out the black ones beside it
            g.fillRect(left, BLACK_HEIGHT + 1, KEY_WIDTH - 1, KEY_HEIGHT - BLACK_HEIGHT - 1);
            int right = left + KEY_WIDTH - 1;
            if (k > 0 && BLACK[(k - 1) % 12]) left = x(k - 1) + BLACK_WIDTH + 1;
            if (k + 1 < KEYS && BLACK[(k + 1) % 12]) right = x(k + 1);
            g.fillRect(left, 1, right - left, BLACK_HEIGHT);
        }

        public void update(Graphics g) {
            synchronized (this) {
                asked = false;
            }
            for (int k = 0; k < KEYS; k++) if (sounding[LOWEST + k] > 0 != shown[k]) fill(g, k);
        }

        public void paint(Graphics g) {
            g.setColor(Color.black);
            for (int k = 0; k < KEYS; k++)
                if (BLACK[k % 12]) g.drawRect(x(k), 0, BLACK_WIDTH, BLACK_HEIGHT);
                else g.drawRect(x(k), 0, KEY_WIDTH, KEY_HEIGHT);
            for (int k = 0; k < KEYS; k++) fill(g, k);
        }
    }

    MidiSpieler() {
        super(T.get("title"));
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        Panel buttons = new Panel(new GridLayout(3, 1, 4, 4));
        Button[] all = { play, stop, open };
        for (int i = 0; i < all.length; i++) {
            buttons.add(all[i]);
            all[i].addActionListener(this);
        }
        // (a panel around it: they do not grow with the window)
        Panel right = new Panel();
        right.add(buttons);
        Panel top = new Panel(new BorderLayout(4, 4));
        top.add(list, BorderLayout.CENTER);
        top.add(right, BorderLayout.EAST);

        Panel bars = new Panel(new GridLayout(2, 1, 4, 4));
        bars.add(row(T.get("position"), position, time));
        bars.add(row(T.get("tempo"), tempo, percent));
        Panel keys = new Panel();
        keys.add(keyboard);
        Panel bottom = new Panel(new BorderLayout(4, 4));
        bottom.add(bars, BorderLayout.NORTH);
        bottom.add(keys, BorderLayout.CENTER);
        bottom.add(message, BorderLayout.SOUTH);
        add(top, BorderLayout.CENTER);
        add(bottom, BorderLayout.SOUTH);
        list.addActionListener(this);
        list.addItemListener(this);
        position.addAdjustmentListener(this);
        tempo.addAdjustmentListener(this);
        pack();
    }

    static Panel row(String name, Component middle, Label right) {
        Panel p = new Panel(new BorderLayout(4, 4));
        p.add(new Label(name), BorderLayout.WEST);
        p.add(middle, BorderLayout.CENTER);
        p.add(right, BorderLayout.EAST);
        return p;
    }

    // ----- the list -----

    static boolean isMidi(String name) {
        name = name.toLowerCase();
        return name.endsWith(".mid") || name.endsWith(".midi") || name.endsWith(".rmi") || name.endsWith(".kar");
    }

    /** A file, or all MIDI files in a drawer */
    void add(File f) {
        if (f.isDirectory()) {
            String[] names = f.list();
            Arrays.sort(names);
            for (int i = 0; i < names.length; i++) if (isMidi(names[i])) add(new File(f, names[i]));
            return;
        }
        files.add(f);
        list.add(f.getName());
    }

    // ----- what the user does -----

    public void actionPerformed(ActionEvent e) {
        if (e.getSource() == stop) {
            synchronized (this) {
                halt = true;
                notify();
            }
            return;
        }
        if (e.getSource() == open) {
            FileDialog d = new FileDialog(this, T.get("midiFile"));
            d.setVisible(true);
            if (d.getFile() == null) return;
            add(new File(d.getDirectory(), d.getFile()));
            list.select(files.size() - 1);
        }
        start(list.getSelectedIndex());
    }

    public void itemStateChanged(ItemEvent e) {
        if (playing >= 0 && list.getSelectedIndex() != playing) start(list.getSelectedIndex());
    }

    public void adjustmentValueChanged(AdjustmentEvent e) {
        if (e.getSource() == tempo) {
            percent.setText(tempo.getValue() + " %");
            if (sequencer != null) sequencer.setTempoFactor(tempo.getValue() / 100f);
        }
        else
            synchronized (this) {
                seek = position.getValue();
                notify();
            }
    }

    synchronized void start(int index) {
        wanted = Math.max(0, index);
        halt = false;
        notify();
    }

    // ----- the notes, when they are heard -----

    public void send(MidiMessage m, long when) {
        if (!(m instanceof ShortMessage)) return;
        ShortMessage s = (ShortMessage) m;
        // (channel 10 has the drums)
        if (s.getChannel() == 9) return;
        if (s.getCommand() == ShortMessage.NOTE_ON && s.getData2() > 0) keyboard.change(s.getData1(), 1);
        else if (s.getCommand() == ShortMessage.NOTE_ON || s.getCommand() == ShortMessage.NOTE_OFF) keyboard.change(s.getData1(), -1);
    }

    public void close() { }

    // ----- the player -----

    public void run() {
        try {
            message.setText(T.get("moment"));
            Sequencer s = MidiSystem.getSequencer();
            s.open();
            s.getTransmitter().setReceiver(this);
            sequencer = s;
            message.setText("");
        } catch (MidiUnavailableException e) {
            message.setText(T.get("noSound", e.getMessage()));
            return;
        }
        for (;;) {
            int next, to;
            boolean end;
            synchronized (this) {
                if (wanted < 0 && seek < 0 && !halt)
                    try {
                        wait(playing >= 0 ? 500 : 0);
                    } catch (InterruptedException e) {
                        return;
                    }
                next = wanted;
                to = seek;
                end = halt;
                wanted = seek = -1;
                halt = false;
            }
            if (end || next >= 0) {
                sequencer.stop();
                keyboard.clear();
                playing = -1;
                message.setText("");
            }
            if (next >= 0 && next < files.size()) play(next);
            else if (to >= 0) {
                sequencer.setMicrosecondPosition(to * 1000000L);
                keyboard.clear();
                showTime();
            }
            else if (playing >= 0) {
                showTime();
                // The next one
                if (!sequencer.isRunning()) {
                    next = (playing + 1) % files.size();
                    list.select(next);
                    play(next);
                }
            }
        }
    }

    void play(int index) {
        File f = (File) files.get(index);
        playing = -1;
        try {
            message.setText(T.get("loading", f.getName()));
            Sequence s = MidiSystem.getSequence(f);
            sequencer.setSequence(s);
            length = (int) (s.getMicrosecondLength() / 1000000);
            position.setValues(0, 5, 0, length + 5);
            // The synthesizer calculates the sounds of the instruments first
            message.setText(T.get("computing", f.getName()));
            keyboard.clear();
            sequencer.start();
            sequencer.setTempoFactor(tempo.getValue() / 100f);
            while (sequencer.isRunning() && sequencer.getTickPosition() == 0 && !asked()) Thread.sleep(100);
            message.setText(T.get("info", f.getName(), "" + s.getTracks().length, "" + s.getTickLength() / Math.max(1, s.getResolution())));
            playing = index;
        } catch (InvalidMidiDataException e) {
            message.setText(T.get("notMidi", f.getName()));
        } catch (IOException e) {
            message.setText(T.get("error", e.getMessage()));
        } catch (InterruptedException e) {
        }
    }

    synchronized boolean asked() {
        return halt || wanted >= 0;
    }

    void showTime() {
        int now = (int) (sequencer.getMicrosecondPosition() / 1000000);
        String text = time(now) + " / " + time(length);
        if (text.equals(time.getText())) return;
        time.setText(text);
        position.setValue(now);
    }

    static String time(int s) {
        return s / 60 + ":" + s / 10 % 6 + s % 10;
    }

    public static void main(String[] args) {
        MidiSpieler m = new MidiSpieler();
        for (int i = 0; i < args.length; i++) m.add(new File(args[i]));
        if (m.files.size() > 0) m.list.select(0);
        m.setVisible(true);
        new Thread(m, "Player").start();
        if (m.files.size() > 0) m.start(0);
    }
}

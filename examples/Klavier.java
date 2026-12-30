/*
 * Klavier.java - JAmiga example: sounds (javax.sound.sampled) and keys
 *
 * Two octaves for the mouse, the upper one for the keyboard, too:
 * A S D F G H J K are the white keys, W E T Z U the black ones.
 * All notes play the same samples, at another rate for each note, as
 * music programs on the Amiga do it.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import javax.sound.sampled.*;

public class Klavier extends Frame implements ItemListener, AdjustmentListener, ActionListener, Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Klavier");
    static final int KEYS = 25, WHITE = 15, KEY_WIDTH = 24, KEY_HEIGHT = 110, BLACK_WIDTH = 14, BLACK_HEIGHT = 65;
    static final int WAVE = 32;             // samples in a wave, so the lowest C needs 32 * 130.8 of them each second
    static final int[] RATES = { 4186, 4435, 4699, 4978, 5274, 5588, 5920, 6272, 6645, 7040, 7459, 7902 };
    static final boolean[] BLACK = { false, true, false, true, false, false, true, false, true, false, true, false };
    static final String LETTERS = T.get("keys");
    static final int PIANO = 0, ORGAN = 1, BELL = 2;
    // key number and length in quarters of a beat, -1 is a rest
    static final int[] SONG = { 16,4, 16,4, 17,4, 19,4, 19,4, 17,4, 16,4, 14,4, 12,4, 12,4, 14,4, 16,4, 16,6, 14,2, 14,8,
                                16,4, 16,4, 17,4, 19,4, 19,4, 17,4, 16,4, 14,4, 12,4, 12,4, 14,4, 16,4, 14,6, 12,2, 12,8 };
    static final int[] BASS = { 0, 7, 0, 7, 0, 4, 7, 7, 0, 7, 0, 7, 0, 4, 7, 0 };    // one for each half

    final Clip[][] clips = new Clip[3][KEYS];
    final boolean[] down = new boolean[KEYS];
    final Keyboard keyboard = new Keyboard();
    final Choice sound = new Choice();
    final Scrollbar loud = new Scrollbar(Scrollbar.HORIZONTAL, 80, 10, 0, 110);
    final Button song = new Button(T.get("song"));
    final Label message = new Label(T.get("hint"));
    volatile Thread player;

    /** The keys, drawn and played */
    class Keyboard extends Canvas implements MouseListener, MouseMotionListener, KeyListener {
        int mouse = -1;

        Keyboard() {
            addMouseListener(this);
            addMouseMotionListener(this);
            addKeyListener(this);
        }

        public Dimension getPreferredSize() { return new Dimension(WHITE * KEY_WIDTH + 1, KEY_HEIGHT + 1); }
        int x(int key) {
            int x = key / 12 * 7 * KEY_WIDTH;
            for (int i = 0; i < key % 12; i++) if (!BLACK[i]) x += KEY_WIDTH;
            return BLACK[key % 12] ? x - BLACK_WIDTH / 2 : x;
        }

        final boolean[] shown = new boolean[KEYS];      // how the keys look in the window

        /** The inside of a key. A white one leaves out the black ones beside it, so that nothing flickers */
        void fill(Graphics g, int k) {
            boolean on = shown[k] = down[k];
            int left = x(k) + 1;
            if (BLACK[k % 12]) {
                g.setColor(on ? Color.blue : Color.black);
                g.fillRect(left, 1, BLACK_WIDTH - 1, BLACK_HEIGHT - 1);
                return;
            }
            g.setColor(on ? Color.blue : Color.white);
            g.fillRect(left, BLACK_HEIGHT + 1, KEY_WIDTH - 1, KEY_HEIGHT - BLACK_HEIGHT - 1);
            int right = left + KEY_WIDTH - 1;
            if (k > 0 && BLACK[(k - 1) % 12]) left = x(k - 1) + BLACK_WIDTH + 1;
            if (k + 1 < KEYS && BLACK[(k + 1) % 12]) right = x(k + 1);
            g.fillRect(left, 1, right - left, BLACK_HEIGHT);
        }

        /** After repaint(): only the keys that have changed */
        public void update(Graphics g) {
            for (int k = 0; k < KEYS; k++) if (down[k] != shown[k]) fill(g, k);
        }

        /** Everything */
        public void paint(Graphics g) {
            g.setColor(Color.black);
            for (int k = 0; k < KEYS; k++)
                if (BLACK[k % 12]) g.drawRect(x(k), 0, BLACK_WIDTH, BLACK_HEIGHT);
                else g.drawRect(x(k), 0, KEY_WIDTH, KEY_HEIGHT);
            for (int k = 0; k < KEYS; k++) fill(g, k);
        }

        /** The key at a point or -1 */
        int at(int x, int y) {
            if (y < 0 || y >= KEY_HEIGHT) return -1;
            int white = -1;
            for (int k = 0; k < KEYS; k++) {
                int left = x(k);
                if (BLACK[k % 12]) {
                    if (y < BLACK_HEIGHT && x >= left && x < left + BLACK_WIDTH) return k;
                }
                else if (x >= left && x < left + KEY_WIDTH) white = k;
            }
            return white;
        }

        void move(int key) {
            if (key == mouse) return;
            if (mouse >= 0) release(mouse);
            mouse = key;
            if (key >= 0) press(key, true);
        }

        public void mousePressed(MouseEvent e) { requestFocus(); move(at(e.getX(), e.getY())); }
        public void mouseDragged(MouseEvent e) { move(at(e.getX(), e.getY())); }
        public void mouseReleased(MouseEvent e) { move(-1); }
        public void mouseMoved(MouseEvent e) { }
        public void mouseClicked(MouseEvent e) { }
        public void mouseEntered(MouseEvent e) { }
        public void mouseExited(MouseEvent e) { }

        /** From the middle C on */
        int key(KeyEvent e) {
            int k = LETTERS.indexOf(Character.toLowerCase(e.getKeyChar() == 'y' ? 'z' : e.getKeyChar()));
            return k < 0 || k + 12 >= KEYS ? -1 : k + 12;
        }

        int typed = -1;
        long when;

        // The Amiga does not tell when a letter is released, but repeats one that is held
        public void keyPressed(KeyEvent e) {
            int k = key(e);
            if (k < 0) return;
            boolean again = k == typed && e.getWhen() - when < 200;
            when = e.getWhen();
            if (again) return;
            if (typed >= 0) release(typed);
            typed = k;
            press(k, false);
        }
        public void keyReleased(KeyEvent e) { }
        public void keyTyped(KeyEvent e) { }
    }

    Klavier() {
        super(T.get("title"));
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        sound.add(T.get("piano"));
        sound.add(T.get("organ"));
        sound.add(T.get("bell"));
        sound.addItemListener(this);
        loud.addAdjustmentListener(this);
        song.addActionListener(this);
        Panel top = new Panel(new BorderLayout(4, 4));
        top.add(sound, BorderLayout.WEST);
        top.add(loud, BorderLayout.CENTER);
        top.add(song, BorderLayout.EAST);
        add(top, BorderLayout.NORTH);
        add(keyboard, BorderLayout.CENTER);
        add(message, BorderLayout.SOUTH);
        pack();
    }

    // ----- sounds -----

    static byte[][] samples = new byte[3][];

    /** Overtones that fade away: the high ones first in a piano, a bell keeps some odd ones */
    static byte[] samples(int kind) {
        if (samples[kind] != null) return samples[kind];
        int[][] parts = { { 60, 36, 18, 10, 6 }, { 44, 34, 0, 24, 0, 0, 0, 16 }, { 40, 0, 34, 0, 0, 26, 0, 0, 0, 18 } };
        int[] wave = new int[WAVE];
        // a sine without floating point: x and y turn by a 32nd of a circle
        for (int i = 0, x = 256 << 8, y = 0; i < WAVE; i++) {
            wave[i] = y >> 8;
            y += x * 50 >> 8;
            x -= y * 50 >> 8;
        }
        byte[] data = new byte[kind == ORGAN ? WAVE * 32 : WAVE * 256];
        int[] amount = new int[parts[kind].length];
        for (int k = 0; k < amount.length; k++) amount[k] = parts[kind][k] << 16;
        for (int i = 0; i < data.length; i += WAVE) {
            for (int j = 0; j < WAVE; j++) {
                int sum = 0;
                for (int k = 0; k < amount.length; k++)
                    if (amount[k] != 0) sum += (amount[k] >> 8) * wave[j * (k + 1) % WAVE] >> 8;
                data[i + j] = (byte) Math.max(-127, Math.min(127, sum >> 8));
            }
            if (kind != ORGAN)
                for (int k = 0; k < amount.length; k++) amount[k] -= (amount[k] >> 8) * (kind == PIANO ? 3 + 2 * k : 4);
        }
        // the end without a click
        if (kind != ORGAN)
            for (int i = 0; i < 1024; i++) data[data.length - 1 - i] = (byte) (data[data.length - 1 - i] * i >> 10);
        return samples[kind] = data;
    }

    Clip clip(int kind, int key) {
        if (clips[kind][key] == null)
            try {
                byte[] data = samples(kind);
                Clip c = AudioSystem.getClip();
                c.open(new AudioFormat(RATES[key % 12] << key / 12, 8, 1, true, true), data, 0, data.length);
                setVolume(c);
                clips[kind][key] = c;
            } catch (LineUnavailableException e) {
                message.setText(T.get("noSound", e.getMessage()));
            }
        return clips[kind][key];
    }

    void setVolume(Clip c) {
        ((FloatControl) c.getControl(FloatControl.Type.VOLUME)).setValue(loud.getValue() / 100f);
    }

    /** held: the organ plays until release(), else for half a second */
    synchronized void press(int key, boolean held) {
        int kind = sound.getSelectedIndex();
        Clip c = clip(kind, key);
        if (c != null) {
            c.stop();
            c.setFramePosition(0);
            if (kind == ORGAN) c.loop(held ? Clip.LOOP_CONTINUOUSLY : (RATES[key % 12] << key / 12) / 2 / c.getFrameLength());
            else c.start();
        }
        down[key] = true;
        keyboard.repaint();
    }

    synchronized void release(int key) {
        if (clips[ORGAN][key] != null) clips[ORGAN][key].stop();
        if (!down[key]) return;
        down[key] = false;
        keyboard.repaint();
    }

    public void itemStateChanged(ItemEvent e) {
        for (int k = 0; k < KEYS; k++) release(k);
        keyboard.requestFocus();
    }

    public synchronized void adjustmentValueChanged(AdjustmentEvent e) {
        for (int i = 0; i < clips.length; i++)
            for (int k = 0; k < KEYS; k++)
                if (clips[i][k] != null) setVolume(clips[i][k]);
    }

    // ----- the song -----

    public void actionPerformed(ActionEvent e) {
        if (player == null) {
            player = new Thread(this);
            song.setLabel(T.get("stop"));
            player.start();
        }
        else player = null;
        keyboard.requestFocus();
    }

    public void run() {
        Thread me = Thread.currentThread();
        // make all notes before, so that nothing waits for them
        int kind = sound.getSelectedIndex();
        synchronized (this) {
            for (int i = 0; i < SONG.length; i += 2) clip(kind, SONG[i]);
            for (int i = 0; i < BASS.length; i++) clip(kind, BASS[i]);
        }
        long start = System.currentTimeMillis();
        int next = 0, bass = -1, ends = 0, time = 0, note = -1;
        for (; player == me; time++) {
            if (time == ends) {
                if (note >= 0) release(note);
                if (next >= SONG.length) break;
                note = SONG[next];
                ends = time + SONG[next + 1];
                next += 2;
                press(note, true);
            }
            if (time % 8 == 0) {
                if (bass >= 0) release(bass);
                if (time / 8 < BASS.length) press(bass = BASS[time / 8], true);
            }
            long wait = start + (time + 1) * 120L - System.currentTimeMillis();
            if (wait > 0)
                try {
                    Thread.sleep(wait);
                } catch (InterruptedException e) {
                    break;
                }
        }
        if (note >= 0) release(note);
        if (bass >= 0) release(bass);
        if (player == me) player = null;
        song.setLabel(T.get("song"));
    }

    public static void main(String[] args) {
        Klavier k = new Klavier();
        k.setVisible(true);
        k.keyboard.requestFocus();
        if (args.length > 0 && (args[0].equals("lied") || args[0].equals("song"))) k.actionPerformed(null);
    }
}

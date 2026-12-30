/*
 * Tonaufnahme.java - JAmiga example: records sound (javax.sound.sampled)
 *
 *   java Tonaufnahme
 *
 * Records from a sampler at the parallel port with a TargetDataLine, shows how
 * loud it is, plays the recording and saves it as a WAV file.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;
import javax.sound.sampled.*;

public class Tonaufnahme extends Frame implements ActionListener, Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Tonaufnahme");
    static final String[] RATES = { "8000 Hz", "11025 Hz", "22050 Hz" };
    static final int LEVEL_WIDTH = 256, LEVEL_HEIGHT = 16;

    final Button listen = new Button(T.get("level")), record = new Button(T.get("record")), stop = new Button(T.get("stop"));
    final Button play = new Button(T.get("play")), save = new Button(T.get("save"));
    final Choice rate = new Choice();
    final Label state = new Label(T.get("hint"));
    final Level level = new Level();

    TargetDataLine line;
    Clip clip;
    boolean keep;
    volatile boolean ended;
    ByteArrayOutputStream data;
    AudioFormat format;
    byte[] sound;

    /** How far the samples go up and down */
    class Level extends Canvas {
        int shown;

        public Dimension getPreferredSize() {
            return new Dimension(LEVEL_WIDTH + 2, LEVEL_HEIGHT + 2);
        }

        void show(int value) {
            int now = value * LEVEL_WIDTH / 128;
            Graphics g = getGraphics();
            if (g == null || now == shown) return;
            // Only what is different
            g.setColor(now > shown ? Color.blue : getBackground());
            g.fillRect(1 + Math.min(now, shown), 1, Math.abs(now - shown), LEVEL_HEIGHT);
            g.dispose();
            shown = now;
        }

        public void paint(Graphics g) {
            g.setColor(Color.black);
            g.drawRect(0, 0, LEVEL_WIDTH + 1, LEVEL_HEIGHT + 1);
            g.setColor(Color.blue);
            g.fillRect(1, 1, shown, LEVEL_HEIGHT);
        }
    }

    Tonaufnahme() {
        super(T.get("title"));
        Panel buttons = new Panel(), middle = new Panel();
        Button[] all = { listen, record, stop, play, save };
        for (int i = 0; i < all.length; i++) {
            all[i].addActionListener(this);
            buttons.add(all[i]);
        }
        for (int i = 0; i < RATES.length; i++) rate.add(RATES[i]);
        rate.select(1);
        middle.add(rate);
        middle.add(level);
        add(buttons, BorderLayout.NORTH);
        add(middle, BorderLayout.CENTER);
        add(state, BorderLayout.SOUTH);
        allow(false);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                halt();
                System.exit(0);
            }
        });
    }

    void allow(boolean running) {
        listen.setEnabled(!running);
        record.setEnabled(!running);
        rate.setEnabled(!running);
        stop.setEnabled(running);
        play.setEnabled(!running && sound != null);
        save.setEnabled(!running && sound != null);
    }

    public void actionPerformed(ActionEvent e) {
        Object from = e.getSource();
        try {
            if (from == listen) begin(false);
            else if (from == record) begin(true);
            else if (from == stop) halt();
            else if (from == play) play();
            else save();
        }
        catch (Exception x) {
            state.setText(x.getMessage() == null ? x.toString() : x.getMessage());
            allow(false);
        }
    }

    // ----- record -----

    void begin(boolean keep) throws LineUnavailableException {
        halt();
        String name = rate.getSelectedItem();
        AudioFormat f = new AudioFormat(Integer.parseInt(name.substring(0, name.indexOf(' '))), 8, 1, true, true);
        DataLine.Info info = new DataLine.Info(TargetDataLine.class, f);
        if (!AudioSystem.isLineSupported(info)) {
            state.setText(T.get("noPort"));
            return;
        }
        TargetDataLine l = (TargetDataLine) AudioSystem.getLine(info);
        l.open(f, (int) f.getSampleRate());
        this.keep = keep;
        if (keep) format = f;
        data = new ByteArrayOutputStream(keep ? 65536 : 16);
        ended = false;
        line = l;
        allow(true);
        state.setText(keep ? T.get("recording") : T.get("levelOnly"));
        l.start();
        new Thread(this).start();
    }

    /** Reads what the sampler sends, ten times a second */
    public void run() {
        TargetDataLine l = line;
        byte[] b = new byte[(int) l.getFormat().getSampleRate() / 10];
        int n, total = 0, silent = 0, second = 0, rate = b.length * 10;
        try {
            while ((n = l.read(b, 0, b.length)) > 0) {
                int low = 127, high = -128;
                // (every fourth is enough for the eye)
                for (int i = 0; i < n; i += 4) {
                    if (b[i] < low) low = b[i];
                    if (b[i] > high) high = b[i];
                }
                level.show((high - low) / 2);
                silent = high - low < 2 ? silent + n : 0;
                if (keep) data.write(b, 0, n);
                total += n;
                if (total / rate != second) {
                    second = total / rate;
                    state.setText(T.get(keep ? "recordingTime" : "levelTime", "" + second)
                                  + (silent >= rate ? ", " + T.get("nothing") : ""));
                }
            }
        }
        catch (OutOfMemoryError e) {
            state.setText(T.get("full"));
        }
        level.show(0);
        synchronized (this) {
            ended = true;
            notifyAll();
        }
    }

    void halt() {
        if (clip != null) {
            clip.close();
            clip = null;
        }
        if (line == null) return;
        // read() returns what is left, then 0
        line.stop();
        synchronized (this) {
            while (!ended) try { wait(); } catch (InterruptedException e) { break; }
        }
        line.close();
        line = null;
        if (keep) {
            sound = data.toByteArray();
            state.setText(T.get("recorded", "" + sound.length * 10L / (int) format.getSampleRate() / 10.0));
        }
        data = null;
        allow(false);
    }

    // ----- play and save -----

    void play() throws LineUnavailableException {
        halt();
        clip = (Clip) AudioSystem.getLine(new DataLine.Info(Clip.class, format));
        clip.open(format, sound, 0, sound.length);
        clip.start();
        state.setText(T.get("playing"));
        stop.setEnabled(true);
    }

    void save() throws IOException {
        FileDialog d = new FileDialog(this, T.get("saveAs"), FileDialog.SAVE);
        d.setFile(T.get("file") + ".wav");
        d.setVisible(true);
        if (d.getFile() == null) return;
        File file = new File(d.getDirectory(), d.getFile());
        AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(sound), format, sound.length);
        AudioSystem.write(in, AudioFileFormat.Type.WAVE, file);
        state.setText(T.get("saved", file.getName()));
    }

    public static void main(String[] args) {
        Tonaufnahme f = new Tonaufnahme();
        f.pack();
        f.setVisible(true);
    }
}

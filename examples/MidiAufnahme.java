/*
 * MidiAufnahme.java - JAmiga example: records with MIDI (javax.sound.midi)
 *
 *   java MidiAufnahme [file]
 *
 * Records what is played on the keys in the window or on an instrument with a
 * MIDI interface at the serial port, plays it and saves it as a MIDI file.
 * What is played can also go to an instrument at the serial port.
 *
 * Without an instrument: an emulator can connect the output of the serial port
 * with its input (vAmiga: loopback cable). The program notices that; the keys
 * in the window then go out and come back in like those of an instrument.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.util.*;
import javax.sound.midi.*;

public class MidiAufnahme extends Frame implements ActionListener, ItemListener, Runnable {
    static final int LOWEST = 36, KEYS = 49, WHITE = 29, KEY_WIDTH = 14, KEY_HEIGHT = 70, BLACK_WIDTH = 9, BLACK_HEIGHT = 42;
    static final boolean[] BLACK = { false, true, false, true, false, false, true, false, true, false, true, false };
    static final String[] NAMES = { "C", "Cis", "D", "Dis", "E", "F", "Fis", "G", "Gis", "A", "Ais", "H" };
    static final String[] SOUNDS = { "Klavier", "Cembalo", "Vibraphon", "Orgel", "Akkordeon", "Gitarre", "Streicher", "Trompete", "Saxophon", "Fl\u00f6te" };
    static final int[] PROGRAMS = { 0, 6, 11, 19, 21, 24, 48, 56, 65, 73 };
    static final int RESOLUTION = 480;

    final Button record = new Button("Aufnehmen"), stop = new Button("Halt"), play = new Button("Abspielen");
    final Button save = new Button("Speichern..."), load = new Button("Laden...");
    final Choice sound = new Choice();
    final Checkbox metronome = new Checkbox("Metronom", false), synth = new Checkbox("Synthesizer", true);
    final Checkbox input = new Checkbox("MIDI-Eingang", false), output = new Checkbox("MIDI-Ausgang", false);
    final Label state = new Label("Einen Moment ..."), message = new Label("");
    final Keyboard keyboard = new Keyboard();

    Sequencer sequencer;
    Receiver toSynth, toRecord, toPort;
    Transmitter playSynth, playPort;
    MidiDevice in, out;
    /** The output comes back in */
    volatile boolean loop, probing;
    Track recorded;
    boolean playing;

    // ----- the keys -----

    class Keyboard extends Canvas implements MouseListener, MouseMotionListener {
        final byte[] sounding = new byte[128];
        final boolean[] shown = new boolean[KEYS];
        boolean asked;
        int pressed = -1;

        Keyboard() {
            addMouseListener(this);
            addMouseMotionListener(this);
        }

        public Dimension getPreferredSize() { return new Dimension(WHITE * KEY_WIDTH + 1, KEY_HEIGHT + 1); }

        int x(int key) {
            int x = key / 12 * 7 * KEY_WIDTH;
            for (int i = 0; i < key % 12; i++) if (!BLACK[i]) x += KEY_WIDTH;
            return BLACK[key % 12] ? x - BLACK_WIDTH / 2 : x;
        }

        int keyAt(int px, int py) {
            if (px < 0 || py < 0 || py > KEY_HEIGHT) return -1;
            for (int k = 0; k < KEYS && py <= BLACK_HEIGHT; k++)
                if (BLACK[k % 12] && px >= x(k) && px <= x(k) + BLACK_WIDTH) return k;
            for (int k = 0; k < KEYS; k++) if (!BLACK[k % 12] && px >= x(k) && px < x(k) + KEY_WIDTH) return k;
            return -1;
        }

        void show(MidiMessage m) {
            if (!(m instanceof ShortMessage)) return;
            ShortMessage s = (ShortMessage) m;
            if (s.getChannel() == 9) return;
            if (s.getCommand() == ShortMessage.NOTE_ON && s.getData2() > 0) change(s.getData1(), true);
            else if (s.getCommand() == ShortMessage.NOTE_ON || s.getCommand() == ShortMessage.NOTE_OFF) change(s.getData1(), false);
        }

        void change(int note, boolean on) {
            synchronized (this) {
                sounding[note] = (byte) (on ? 1 : 0);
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

        void press(int key) {
            if (key == pressed || sequencer == null) return;
            if (pressed >= 0) perform(ShortMessage.NOTE_OFF, LOWEST + pressed, 0);
            pressed = key;
            if (key >= 0) perform(ShortMessage.NOTE_ON, LOWEST + key, 90);
        }

        public void mousePressed(MouseEvent e) { press(keyAt(e.getX(), e.getY())); }
        public void mouseDragged(MouseEvent e) { if (pressed >= 0) press(keyAt(e.getX(), e.getY())); }
        public void mouseReleased(MouseEvent e) { press(-1); }
        public void mouseClicked(MouseEvent e) { }
        public void mouseEntered(MouseEvent e) { }
        public void mouseExited(MouseEvent e) { }
        public void mouseMoved(MouseEvent e) { }
    }

    // ----- the window -----

    MidiAufnahme() {
        super("MIDI-Aufnahme");
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                if (sequencer != null) {
                    sequencer.close();
                    closePort();
                }
                System.exit(0);
            }
        });
        Panel buttons = new Panel();
        Button[] all = { record, stop, play, save, load };
        for (int i = 0; i < all.length; i++) {
            buttons.add(all[i]);
            all[i].addActionListener(this);
            all[i].setEnabled(false);
        }
        for (int i = 0; i < SOUNDS.length; i++) sound.add(SOUNDS[i]);
        Panel options = new Panel();
        options.add(sound);
        options.add(metronome);
        Panel ways = new Panel();
        ways.add(synth);
        ways.add(input);
        ways.add(output);
        ItemSelectable[] choices = { sound, synth, input, output };
        for (int i = 0; i < choices.length; i++) {
            choices[i].addItemListener(this);
            ((Component) choices[i]).setEnabled(false);
        }
        Panel rows = new Panel(new GridLayout(3, 1));
        rows.add(buttons);
        rows.add(options);
        rows.add(ways);
        Panel keys = new Panel();
        keys.add(keyboard);
        Panel labels = new Panel(new GridLayout(2, 1));
        labels.add(state);
        labels.add(message);
        add(rows, BorderLayout.NORTH);
        add(keys, BorderLayout.CENTER);
        add(labels, BorderLayout.SOUTH);
        pack();
    }

    static ShortMessage message(int command, int channel, int a, int b) {
        ShortMessage m = new ShortMessage();
        try {
            m.setMessage(command, channel, a, b);
        } catch (InvalidMidiDataException e) {
            throw new IllegalArgumentException(e.getMessage());
        }
        return m;
    }

    /** Something played in this window */
    void perform(int command, int a, int b) {
        MidiMessage m = message(command, 0, a, b);
        Receiver port = toPort;
        if (port != null) port.send(m, -1);
        // Else it will come back in
        if (port != null && loop && in != null) return;
        keyboard.show(m);
        if (sequencer.isRecording()) toRecord.send(m, -1);
        else if (synth.getState()) toSynth.send(m, -1);
    }

    /** Shows the notes that are played back */
    class Shown implements Receiver {
        public void send(MidiMessage m, long when) { keyboard.show(m); }
        public void close() { }
    }

    /** What comes in at the serial port. (The sequencer gets it, too, and records it) */
    class Incoming implements Receiver {
        public void send(MidiMessage m, long when) {
            // clock and "I am still here"
            if (m.getStatus() >= 0xf8) return;
            if (probing && m.getStatus() == 0xbf) {
                loop = true;
                return;
            }
            message.setText("Eingang: " + describe(m));
            if (sequencer.isRunning() && !sequencer.isRecording()) return;
            keyboard.show(m);
            if (!sequencer.isRecording() && synth.getState()) toSynth.send(m, -1);
        }

        public void close() { }
    }

    static String describe(MidiMessage m) {
        if (!(m instanceof ShortMessage) || m.getStatus() >= 0xf0) return m.getLength() + " Bytes Systemnachricht";
        ShortMessage s = (ShortMessage) m;
        String end = ", Kanal " + (s.getChannel() + 1);
        int a = s.getData1(), b = s.getData2();
        switch (s.getCommand()) {
            case ShortMessage.NOTE_ON:
                if (b > 0) return "Note " + NAMES[a % 12] + (a / 12 - 1) + ", St\u00e4rke " + b + end;
                // fall through
            case ShortMessage.NOTE_OFF: return "Note " + NAMES[a % 12] + (a / 12 - 1) + " zu Ende" + end;
            case ShortMessage.PROGRAM_CHANGE: return "Instrument " + (a + 1) + end;
            case ShortMessage.CONTROL_CHANGE: return "Regler " + a + " auf " + b + end;
            case ShortMessage.PITCH_BEND: return "Tonh\u00f6he " + ((b << 7 | a) - 8192) + end;
            default: return "Druck " + a + end;
        }
    }

    // ----- what the user does -----

    public void actionPerformed(ActionEvent e) {
        Object o = e.getSource();
        try {
            if (o == record) record();
            else if (o == stop) halt();
            else if (o == play) play();
            else if (o == save) save();
            else if (o == load) {
                FileDialog d = new FileDialog(this, "MIDI-Datei");
                d.setVisible(true);
                if (d.getFile() != null) load(new File(d.getDirectory(), d.getFile()));
            }
        } catch (InvalidMidiDataException x) {
            message.setText("Keine MIDI-Datei: " + x.getMessage());
        } catch (IOException x) {
            message.setText("Fehler: " + x.getMessage());
        } catch (IllegalStateException x) {
            message.setText("Fehler: " + x.getMessage());
        }
        showState();
    }

    public void itemStateChanged(ItemEvent e) {
        Object o = e.getSource();
        if (o == sound) perform(ShortMessage.PROGRAM_CHANGE, PROGRAMS[sound.getSelectedIndex()], 0);
        else if (o == synth) {
            halt();
            playSynth.setReceiver(synth.getState() ? toSynth : null);
        }
        else {
            halt();
            openPort();
        }
        showState();
    }

    void record() throws InvalidMidiDataException {
        halt();
        Sequence s = new Sequence(Sequence.PPQ, RESOLUTION);
        recorded = s.createTrack();
        // The instrument belongs to it
        recorded.add(new MidiEvent(message(ShortMessage.PROGRAM_CHANGE, 0, PROGRAMS[sound.getSelectedIndex()], 0), 0));
        if (metronome.getState()) {
            // Two minutes, four beats each
            Track beats = s.createTrack();
            for (int i = 0; i < 240; i++) {
                int note = i % 4 == 0 ? 76 : 77;
                beats.add(new MidiEvent(message(ShortMessage.NOTE_ON, 9, note, 80), i * RESOLUTION));
                beats.add(new MidiEvent(message(ShortMessage.NOTE_OFF, 9, note, 0), i * RESOLUTION + 100));
            }
        }
        sequencer.setSequence(s);
        // The metronome is not for the serial port: it might come back
        playPort.setReceiver(null);
        sequencer.recordEnable(recorded, -1);
        message.setText("");
        sequencer.startRecording();
        playing = true;
    }

    void halt() {
        sequencer.stop();
        if (playing && recorded != null) keepOnlyRecorded();
        playing = false;
        playPort.setReceiver(toPort);
        keyboard.clear();
    }

    /** After a recording: without the metronome */
    void keepOnlyRecorded() {
        try {
            Sequence s = new Sequence(Sequence.PPQ, RESOLUTION);
            Track t = s.createTrack();
            for (int i = 0; i < recorded.size(); i++) t.add(recorded.get(i));
            recorded = null;
            sequencer.setSequence(s);
        } catch (InvalidMidiDataException e) {
            message.setText("Fehler: " + e.getMessage());
        }
    }

    void play() {
        halt();
        if (sequencer.getSequence() == null) return;
        sequencer.setTickPosition(0);
        sequencer.start();
        playing = true;
    }

    void save() throws IOException {
        halt();
        FileDialog d = new FileDialog(this, "Speichern", FileDialog.SAVE);
        d.setFile("Aufnahme.mid");
        d.setVisible(true);
        if (d.getFile() == null) return;
        File f = new File(d.getDirectory(), d.getFile());
        Sequence s = sequencer.getSequence();
        MidiSystem.write(s, s.getTracks().length == 1 ? 0 : 1, f);
        message.setText(f.getName() + " gespeichert, " + f.length() + " Bytes");
    }

    void load(File f) throws InvalidMidiDataException, IOException {
        halt();
        sequencer.setSequence(MidiSystem.getSequence(f));
        message.setText(f.getName());
    }

    // ----- the serial port -----

    static MidiDevice port(boolean input) throws MidiUnavailableException {
        MidiDevice.Info[] all = MidiSystem.getMidiDeviceInfo();
        for (int i = 0; i < all.length; i++) {
            MidiDevice d = MidiSystem.getMidiDevice(all[i]);
            if (d instanceof Sequencer || d instanceof Synthesizer) continue;
            if ((input ? d.getMaxTransmitters() : d.getMaxReceivers()) != 0) return d;
        }
        throw new MidiUnavailableException("kein MIDI-Anschluss gefunden");
    }

    void closePort() {
        playPort.setReceiver(null);
        toPort = null;
        if (out != null) out.close();
        if (in != null) in.close();
        in = out = null;
        loop = false;
    }

    /** As the two check boxes say */
    void openPort() {
        closePort();
        String text = "";
        try {
            if (input.getState()) {
                in = port(true);
                in.open();
                in.getTransmitter().setReceiver(new Incoming());
                in.getTransmitter().setReceiver(toRecord);
                text = "Eingang offen, warte auf Noten";
            }
            if (output.getState()) {
                out = port(false);
                out.open();
                toPort = out.getReceiver();
                text = "Ausgang offen";
            }
            if (in != null && out != null) {
                // A controller without a meaning: does it come back?
                probing = true;
                toPort.send(message(ShortMessage.CONTROL_CHANGE, 15, 119, 0), -1);
                for (int i = 0; i < 10 && !loop; i++) Thread.sleep(50);
                probing = false;
                text = loop ? "Ein- und Ausgang sind verbunden: die Tasten gehen \u00fcber den Anschluss" : "Ein- und Ausgang offen";
            }
            if (toPort != null) {
                toPort.send(message(ShortMessage.PROGRAM_CHANGE, 0, PROGRAMS[sound.getSelectedIndex()], 0), -1);
                playPort.setReceiver(toPort);
            }
        } catch (MidiUnavailableException e) {
            text = "MIDI-Anschluss: " + e.getMessage();
            closePort();
            input.setState(false);
            output.setState(false);
        } catch (InterruptedException e) {
        }
        message.setText(text);
    }

    // ----- time -----

    void showState() {
        if (sequencer == null) return;
        boolean runs = sequencer.isRunning(), records = sequencer.isRecording();
        Sequence s = sequencer.getSequence();
        int events = 0;
        if (s != null) for (int i = 0; i < s.getTracks().length; i++) events += Math.max(0, s.getTracks()[i].size() - 1);
        if (records) events = recorded == null ? 0 : recorded.size() - 1;
        String text = (records ? "Aufnahme " : runs ? "Wiedergabe " : "Halt ") + time(sequencer.getMicrosecondPosition())
            + (records || s == null ? "" : " / " + time(s.getMicrosecondLength())) + ", " + events + " Ereignisse";
        if (!text.equals(state.getText())) state.setText(text);
        set(record, !runs);
        set(stop, runs);
        set(play, !runs && events > 0);
        set(save, !runs && events > 0);
        set(load, !runs);
    }

    static void set(Component c, boolean on) {
        if (c.isEnabled() != on) c.setEnabled(on);
    }

    static String time(long micros) {
        int s = (int) (micros / 1000000);
        return s / 60 + ":" + s / 10 % 6 + s % 10;
    }

    public void run() {
        try {
            Synthesizer z = MidiSystem.getSynthesizer();
            z.open();
            toSynth = z.getReceiver();
            Sequencer s = MidiSystem.getSequencer(false);
            s.open();
            playSynth = s.getTransmitter();
            playSynth.setReceiver(toSynth);
            playPort = s.getTransmitter();
            s.getTransmitter().setReceiver(new Shown());
            toRecord = s.getReceiver();
            sequencer = s;
        } catch (MidiUnavailableException e) {
            state.setText("Kein Ton: " + e.getMessage());
            return;
        }
        Component[] c = { sound, synth, input, output };
        for (int i = 0; i < c.length; i++) c[i].setEnabled(true);
        if (first != null)
            try {
                load(first);
            } catch (Exception e) {
                message.setText("Fehler: " + e.getMessage());
            }
        for (;;) {
            showState();
            try {
                Thread.sleep(500);
            } catch (InterruptedException e) {
                return;
            }
        }
    }

    static File first;

    public static void main(String[] args) {
        if (args.length > 0) first = new File(args[0]);
        MidiAufnahme m = new MidiAufnahme();
        m.setVisible(true);
        new Thread(m, "Zeit").start();
    }
}

/*
 * Tests javax.sound.midi: the sequencer, the synthesizer and their timing.
 *
 *   MidiTest check       (ok/FAILED for each line; it plays quietly)
 *   MidiTest tones       plays what ci/soundcheck.py --midi expects in a recording
 *   MidiTest time <file> ...   how long things take
 *   MidiTest read <file> ...   what is in files, prints the same as the JDK
 *   MidiTest order       what a sequencer sends, prints the same as the JDK
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.*;
import java.util.*;
import javax.sound.midi.*;

public class MidiTest {
    static int failed;

    static void check(String what, boolean ok) {
        if (!ok) failed++;
        System.out.println((ok ? "ok      " : "FAILED  ") + what);
    }

    static void near(String what, long value, long expected, long tolerance) {
        check(what + ": " + value + ", expected " + expected, Math.abs(value - expected) <= tolerance);
    }

    static void add(Track t, long tick, int status, int a, int b) throws Exception {
        ShortMessage m = new ShortMessage();
        m.setMessage(status, a, b);
        t.add(new MidiEvent(m, tick));
    }

    static void meta(Track t, long tick, int type, int[] data) throws Exception {
        byte[] d = new byte[data.length];
        for (int i = 0; i < d.length; i++) d[i] = (byte) data[i];
        MetaMessage m = new MetaMessage();
        m.setMessage(type, d, d.length);
        t.add(new MidiEvent(m, tick));
    }

    /** Two tracks with a second of notes each, half a second for a quarter, then twice as fast */
    static Sequence song() throws Exception {
        Sequence s = new Sequence(Sequence.PPQ, 100);
        Track a = s.createTrack(), b = s.createTrack();
        meta(a, 0, 0x51, new int[] { 0x07, 0xa1, 0x20 });
        meta(a, 200, 0x51, new int[] { 0x03, 0xd0, 0x90 });
        meta(a, 200, 1, new int[] { 'x' });
        add(a, 0, 0xc0, 79, 0);
        add(a, 0, 0xb0, 7, 30);
        add(b, 0, 0xc1, 16, 0);
        add(b, 0, 0xb1, 7, 30);
        for (int i = 0; i < 8; i++) {
            add(a, i * 50, 0x90, 60 + i, 90);
            add(a, i * 50 + 40, 0x80, 60 + i, 0);
            add(b, i * 50, 0x91, 48 + i, 90);
            add(b, i * 50 + 40, 0x91, 48 + i, 0);
        }
        add(b, 300, 0xb1, 11, 100);
        return s;
    }

    static String hex(MidiMessage m) {
        byte[] b = m.getMessage();
        StringBuffer s = new StringBuffer();
        for (int i = 0; i < b.length; i++) s.append(Integer.toHexString(b[i] & 255 | 256).substring(1));
        return s.toString();
    }

    /** Collects what comes */
    static class Log implements Receiver, MetaEventListener, ControllerEventListener {
        final Vector lines = new Vector();
        long start = System.currentTimeMillis();
        void add(String s) { lines.add(s); times.add(new Long(System.currentTimeMillis() - start)); }
        final Vector times = new Vector();
        public void send(MidiMessage m, long time) { add(hex(m)); }
        public void close() { }
        public void meta(MetaMessage m) { add("meta " + hex(m)); }
        public void controlChange(ShortMessage m) { add("controller " + hex(m)); }
        long time(String s) {
            int i = lines.indexOf(s);
            return i < 0 ? -99999 : ((Long) times.get(i)).longValue();
        }
    }

    static void waitFor(Sequencer s, int most) throws Exception {
        for (int i = 0; i < most / 20 && s.isRunning(); i++) Thread.sleep(20);
        // (the listeners are told right afterwards)
        Thread.sleep(100);
    }

    static void order() throws Exception {
        Sequencer s = MidiSystem.getSequencer(false);
        Log log = new Log();
        s.getTransmitter().setReceiver(log);
        s.addMetaEventListener(log);
        System.out.println(toString(s.addControllerEventListener(log, new int[] { 7, 11 })));
        s.open();
        s.setSequence(song());
        System.out.println(s.getTickLength() + " " + s.getMicrosecondLength() + " " + s.getTickPosition() + " " + s.isRunning());
        s.start();
        waitFor(s, 10000);
        System.out.println(s.isRunning() + " " + s.getTickPosition() + " " + s.getMicrosecondPosition());
        String[] l = (String[]) log.lines.toArray(new String[0]);
        // The order of messages at the same time is not the same in all JDKs,
        // and some send more at the beginning and the end
        Arrays.sort(l);
        for (int i = 0; i < l.length; i++)
            if (!l[i].startsWith("e") && !(l[i].startsWith("b") && !l[i].endsWith("1e") && !l[i].endsWith("64")) && (i == 0 || !l[i].equals(l[i - 1])))
                System.out.println(l[i]);
        System.out.println(toString(s.removeControllerEventListener(log, new int[] { 7 })));
        s.setTickPosition(150);
        System.out.println(s.getTickPosition() + " " + s.getMicrosecondPosition());
        s.setMicrosecondPosition(1250000);
        System.out.println(s.getTickPosition());
        s.setTrackMute(1, true);
        s.setTrackSolo(0, true);
        System.out.println(s.getTrackMute(1) + " " + s.getTrackMute(0) + " " + s.getTrackSolo(0) + " " + s.getTrackMute(7));
        s.setLoopStartPoint(100);
        s.setLoopEndPoint(200);
        s.setLoopCount(3);
        System.out.println(s.getLoopStartPoint() + " " + s.getLoopEndPoint() + " " + s.getLoopCount());
        try {
            s.setLoopStartPoint(300);
        } catch (IllegalArgumentException e) {
            System.out.println("IllegalArgumentException");
        }
        s.close();
        System.out.println(s.isOpen());
        try {
            s.start();
        } catch (IllegalStateException e) {
            System.out.println("IllegalStateException");
        }
        System.out.println("DONE");
    }

    static String toString(int[] a) {
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < a.length; i++) b.append(a[i]).append(' ');
        return b.toString();
    }

    static void read(String[] args) throws Exception {
        for (int i = 1; i < args.length; i++) {
            Sequence s = MidiSystem.getSequence(new File(args[i]));
            MidiFileFormat f = MidiSystem.getMidiFileFormat(new File(args[i]));
            System.out.println(args[i] + ": type " + f.getType() + ", " + f.getByteLength() + " bytes, " + s.getDivisionType() + " " + s.getResolution() + ", " + s.getTickLength() + " ticks, " + s.getMicrosecondLength() / 1000 + " ms");
            Track[] t = s.getTracks();
            for (int j = 0; j < t.length; j++) {
                int sum = 0;
                for (int k = 0; k < t[j].size(); k++) {
                    MidiEvent e = t[j].get(k);
                    byte[] b = e.getMessage().getMessage();
                    sum = sum * 31 + (int) e.getTick();
                    for (int n = 0; n < b.length; n++) sum = sum * 31 + b[n];
                }
                System.out.println("  " + t[j].size() + " events, " + t[j].ticks() + " ticks, " + Integer.toHexString(sum));
            }
            // written and read again
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            int n = MidiSystem.write(s, 1, out);
            Sequence again = MidiSystem.getSequence(new ByteArrayInputStream(out.toByteArray()));
            boolean same = again.getTracks().length == t.length && again.getTickLength() == s.getTickLength();
            for (int j = 0; same && j < t.length; j++) same = again.getTracks()[j].size() == t[j].size();
            System.out.println("  written: " + (n == out.size() && same));
        }
        System.out.println("DONE");
    }

    static int notes(Synthesizer s) {
        VoiceStatus[] v = s.getVoiceStatus();
        int n = 0;
        for (int i = 0; i < v.length; i++) if (v[i].active) n++;
        return n;
    }

    static void check() throws Exception {
        MidiDevice.Info[] info = MidiSystem.getMidiDeviceInfo();
        for (int i = 0; i < info.length; i++) System.out.println(info[i] + ", " + info[i].getVendor() + ", " + info[i].getDescription());
        Synthesizer synth = MidiSystem.getSynthesizer();
        synth.open();
        check("open", synth.isOpen());
        Instrument[] all = synth.getAvailableInstruments();
        check("instruments", all.length == 128 && all[0].getName().equals("Acoustic Grand Piano") && all[127].getName().equals("Gunshot"));
        MidiChannel[] c = synth.getChannels();
        c[3].programChange(19);
        c[3].controlChange(7, 40);
        c[3].setPitchBend(9000);
        check("channel", c[3].getProgram() == 19 && c[3].getController(7) == 40 && c[3].getPitchBend() == 9000 && c[2].getProgram() == 0 && c[2].getPitchBend() == 8192);
        c[3].noteOn(60, 100);
        c[3].noteOn(64, 100);
        c[3].noteOn(200, 100);
        VoiceStatus[] v = synth.getVoiceStatus();
        check("voices: " + notes(synth) + " of " + v.length, notes(synth) == 2 && v[0].note == 60 && v[0].channel == 3 && v[0].program == 19);
        c[3].setMute(true);
        check("mute", c[3].getMute() && c[3].getController(7) == 40);
        c[3].setMute(false);
        Thread.sleep(300);
        c[3].noteOff(60);
        c[3].noteOff(64);
        check("notes off", notes(synth) == 0);
        long p = synth.getMicrosecondPosition();
        c[3].noteOn(67, 100);
        Thread.sleep(500);
        near("clock in ms", (synth.getMicrosecondPosition() - p) / 1000, 500, 150);
        c[3].allSoundOff();
        check("sound off", notes(synth) == 0);
        synth.close();
        check("closed", !synth.isOpen() && synth.getVoiceStatus().length == 0);

        Sequencer s = MidiSystem.getSequencer();
        Log log = new Log();
        s.addMetaEventListener(log);
        s.addControllerEventListener(log, new int[] { 11 });
        s.getTransmitter().setReceiver(log);
        s.open();
        s.setSequence(song());
        s.start();
        check("running", s.isRunning());
        // The sounds are made first
        while (s.isRunning() && s.getTickPosition() == 0) Thread.sleep(5);
        log.start = System.currentTimeMillis() - s.getMicrosecondPosition() / 1000;
        Thread.sleep(500);
        near("tick after 0.5 s", s.getTickPosition(), (System.currentTimeMillis() - log.start) / 5, 14);
        near("ms after 0.5 s", s.getMicrosecondPosition() / 1000, System.currentTimeMillis() - log.start, 60);
        waitFor(s, 5000);
        check("the end", !s.isRunning() && s.getTickPosition() == 390);
        near("time of the second tempo", log.time("meta ff510303d090"), 1000, 120);
        near("time of a note", log.time("90405a"), 1000, 120);
        near("time of a controller", log.time("controller b10b64"), 1250, 120);
        near("time of the end", log.time("meta ff2f00"), 1475, 120);
        check("text", log.lines.contains("meta ff010178"));
        // 32 for notes, 5 others, and for the listeners 4 and one
        check("all messages: " + log.lines.size(), log.lines.size() == 42);

        // Stop, and go on at the same place
        s.setTickPosition(0);
        s.start();
        while (s.getTickPosition() < 60) Thread.sleep(5);
        s.stop();
        long tick = s.getTickPosition();
        check("stopped at " + tick, !s.isRunning() && tick >= 60 && tick < 90);
        Thread.sleep(200);
        check("still there", s.getTickPosition() == tick);
        s.start();
        Thread.sleep(200);
        check("goes on: " + s.getTickPosition(), s.getTickPosition() > tick && s.getTickPosition() < tick + 60);
        s.setTickPosition(300);
        Thread.sleep(100);
        check("elsewhere: " + s.getTickPosition() + ", " + s.getTempoInBPM(), s.getTickPosition() >= 300 && s.getTempoInBPM() > 239 && s.getTempoInBPM() < 241);
        waitFor(s, 5000);

        // Half as fast
        s.setTickPosition(0);
        s.setTempoFactor(0.5f);
        long before = System.currentTimeMillis();
        s.start();
        waitFor(s, 9000);
        near("half as fast", System.currentTimeMillis() - before, 3500, 450);
        s.setTempoFactor(1);

        // A loop: 50 ticks, 4 times in all
        s.setLoopStartPoint(0);
        s.setLoopEndPoint(50);
        s.setLoopCount(3);
        s.setSequence(song());
        s.setLoopEndPoint(50);
        log.lines.clear();
        log.times.clear();
        log.start = before = System.currentTimeMillis();
        s.start();
        waitFor(s, 9000);
        near("time of a loop", System.currentTimeMillis() - before, 750 + 1475 + 400, 400);
        int first = 0;
        for (int i = 0; i < log.lines.size(); i++) if (log.lines.get(i).equals("903c5a")) first++;
        check("first note " + first + " times", first == 4);
        s.setLoopCount(0);

        // Another synthesizer in the place of the own one, and mute
        synth = MidiSystem.getSynthesizer();
        synth.open();
        s.getTransmitter().setReceiver(synth.getReceiver());
        s.setTrackMute(1, true);
        s.setTickPosition(0);
        s.start();
        while (s.isRunning() && s.getTickPosition() < 110) Thread.sleep(5);
        check("instrument of track 1", synth.getChannels()[0].getProgram() == 79);
        v = synth.getVoiceStatus();
        int channel0 = 0, channel1 = 0;
        for (int i = 0; i < v.length; i++) if (v[i].active) {
            if (v[i].channel == 0) channel0++;
            else channel1++;
        }
        check("a muted track: " + channel0 + ", " + channel1, channel1 == 0);
        s.close();
        check("closed", !s.isOpen() && synth.isOpen());
        synth.close();

        Receiver r = MidiSystem.getReceiver();
        ShortMessage m = new ShortMessage();
        m.setMessage(0x90, 60, 40);
        r.send(m, -1);
        Thread.sleep(200);
        r.close();
        System.out.println(failed == 0 ? "ALL OK" : failed + " FAILED");
        System.out.println("DONE");
    }

    /** Sounds with half a second of silence between them */
    static void tones() throws Exception {
        Sequence s = new Sequence(Sequence.PPQ, 100);
        Track t = s.createTrack();
        meta(t, 0, 0x51, new int[] { 0x0f, 0x42, 0x40 });     // 1 s for a quarter
        // a tuba, which has no vibrato; the pan: middle, left, right
        for (int i = 0; i < 3; i++) {
            add(t, 0, 0xc0 | i, 58, 0);
            add(t, 0, 0xb0 | i, 7, 127);
            add(t, 0, 0xb0 | i, 10, new int[] { 64, 0, 127 }[i]);
        }
        int[][] notes = { { 0, 69 }, { 1, 81 }, { 2, 74 }, { 0, 60 }, { 0, 57 } };
        for (int i = 0; i < notes.length; i++) {
            add(t, 50 + i * 150, 0x90 | notes[i][0], notes[i][1], 120);
            add(t, 150 + i * 150, 0x80 | notes[i][0], notes[i][1], 0);
        }
        // sixteen short notes in time: 1/8 s each
        for (int i = 0; i < 16; i++) {
            add(t, 800 + i * 25, 0x99, 37, 120);
            add(t, 805 + i * 25, 0x89, 37, 0);
        }
        meta(t, 1300, 0x2f, new int[0]);
        // ci/sound-test.sh looks once a second whether the program before it has
        // ended, and divides the recording there
        Thread.sleep(3000);
        Sequencer q = MidiSystem.getSequencer();
        q.open();
        q.setSequence(s);
        q.start();
        while (q.isRunning()) Thread.sleep(50);
        q.close();
        System.out.println("DONE");
    }

    static void time(String[] args) throws Exception {
        long t = System.currentTimeMillis();
        Synthesizer synth = MidiSystem.getSynthesizer();
        synth.open();
        System.out.println("open " + (System.currentTimeMillis() - t) + " ms, " + synth.getMaxPolyphony() + " voices");
        Sequencer s = MidiSystem.getSequencer();
        s.open();
        s.getTransmitter().setReceiver(synth.getReceiver());
        for (int i = 1; i < args.length; i++) {
            t = System.currentTimeMillis();
            Sequence q = MidiSystem.getSequence(new File(args[i]));
            long read = System.currentTimeMillis();
            s.setSequence(q);
            int events = 0;
            Track[] tracks = q.getTracks();
            for (int j = 0; j < tracks.length; j++) events += tracks[j].size();
            long set = System.currentTimeMillis();
            long busy = count(1000);
            long idle = System.currentTimeMillis();
            s.start();
            while (s.getTickPosition() == 0) Thread.sleep(10);
            long playing = System.currentTimeMillis();
            // How much is left for the program, compared to the time before
            StringBuffer left = new StringBuffer();
            int most = 0;
            long from = 0, began = 0;
            for (int j = 0; j < 6; j++) {
                left.append(' ').append(count(1000) * 100 / busy).append('%');
                most = Math.max(most, notes(synth));
                if (j == 0) {
                    from = s.getMicrosecondPosition() / 1000;
                    began = System.currentTimeMillis();
                }
            }
            near("clock", s.getMicrosecondPosition() / 1000 - from, System.currentTimeMillis() - began, 400);
            s.stop();
            s.setTickPosition(0);
            // Now all sounds are there
            long again = System.currentTimeMillis();
            s.start();
            while (s.getTickPosition() == 0) Thread.sleep(10);
            again = System.currentTimeMillis() - again;
            s.stop();
            System.out.println(args[i] + ": " + events + " events, read " + (read - t) + " ms, set " + (set - read) + " ms, sounds "
                    + (playing - idle) + " ms (" + again + "), left" + left + ", voices " + most);
        }
        s.close();
        synth.close();
        System.out.println("DONE");
    }

    /** Counts for some milliseconds, for the speed of the rest */
    static long count(int ms) {
        long end = System.currentTimeMillis() + ms, n = 0;
        while (System.currentTimeMillis() < end) {
            for (int i = 0; i < 200; i++) n += i & 1;
        }
        return n;
    }

    public static void main(String[] args) throws Exception {
        String what = args.length == 0 ? "check" : args[0];
        if (what.equals("order")) order();
        else if (what.equals("read")) read(args);
        else if (what.equals("tones")) tones();
        else if (what.equals("time")) time(args);
        else check();
    }
}

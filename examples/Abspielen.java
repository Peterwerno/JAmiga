/*
 * Abspielen.java - JAmiga example: plays sound files (javax.sound.sampled)
 * and MIDI files (javax.sound.midi)
 *
 *   java Abspielen <file or drawer> ...
 *
 * Reads WAV, AU, AIFF and 8SVX. The files are played piece by piece, so they
 * may be longer than the memory. The instruments of MIDI files are
 * calculated before a piece begins. Ctrl-C ends it.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.*;
import java.util.Arrays;
import javax.sound.midi.*;
import javax.sound.sampled.*;

public class Abspielen {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Abspielen");
    public static void main(String[] args) {
        if (args.length == 0) System.out.println(T.get("usage"));
        for (int i = 0; i < args.length; i++) {
            File f = new File(args[i]);
            if (f.isDirectory()) {
                String[] names = f.list();
                Arrays.sort(names);
                for (int j = 0; j < names.length; j++) {
                    File inside = new File(f, names[j]);
                    if (inside.isFile()) play(inside, false);
                }
            }
            else play(f, true);
        }
    }

    static void play(File file, boolean asked) {
        try {
            String name = file.getName().toLowerCase();
            if (name.endsWith(".mid") || name.endsWith(".midi") || name.endsWith(".rmi")) {
                playMidi(file);
                return;
            }
            AudioInputStream in = AudioSystem.getAudioInputStream(file);
            try {
                play(file.getName(), in);
            } finally {
                in.close();
            }
        } catch (UnsupportedAudioFileException e) {
            if (asked) System.out.println(T.get("unknown", file));
        } catch (LineUnavailableException e) {
            System.out.println(T.get("noSound", e.getMessage()));
        } catch (MidiUnavailableException e) {
            System.out.println(T.get("noSound", e.getMessage()));
        } catch (InvalidMidiDataException e) {
            System.out.println(T.get("notMidi", file));
        } catch (IOException e) {
            System.out.println(T.get("error", e));
        }
    }

    static void play(String name, AudioInputStream in) throws IOException, LineUnavailableException {
        AudioFormat f = in.getFormat();
        System.out.println(name + ": " + f.getEncoding() + ", " + Math.round(f.getSampleRate()) + " Hz, "
                + f.getSampleSizeInBits() + T.get("bits") + (f.getChannels() == 1 ? T.get("mono") : T.get("channels", "" + f.getChannels()))
                + (in.getFrameLength() > 0 ? ", " + time((int) (in.getFrameLength() / f.getSampleRate() * 10)) : ""));
        SourceDataLine line = (SourceDataLine) AudioSystem.getLine(new DataLine.Info(SourceDataLine.class, f));
        // Room for a second and a half: reading from a disk is not always fast
        int second = (int) f.getSampleRate() * f.getFrameSize();
        line.open(f, second * 3 / 2);
        line.start();
        byte[] buffer = new byte[second / 4 / f.getFrameSize() * f.getFrameSize()];
        int n;
        while ((n = in.read(buffer, 0, buffer.length)) > 0) line.write(buffer, 0, n);
        line.drain();
        line.close();
    }

    static void playMidi(File file) throws IOException, InvalidMidiDataException, MidiUnavailableException {
        Sequence s = MidiSystem.getSequence(file);
        System.out.println(T.get("midi", file.getName(), "" + s.getTracks().length, time((int) (s.getMicrosecondLength() / 100000))));
        Sequencer q = MidiSystem.getSequencer();
        q.open();
        try {
            q.setSequence(s);
            q.start();
            while (q.isRunning()) Thread.sleep(200);
            // What still sounds after the last note
            Thread.sleep(1000);
        } catch (InterruptedException e) {
        } finally {
            q.close();
        }
    }

    /** Tenths of a second */
    static String time(int t) {
        return t < 600 ? t / 10 + T.get("point") + t % 10 + " s" : t / 600 + ":" + (t / 100 % 6) + t / 10 % 10 + " min";
    }
}

/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * What only the version with Java 17 has to do itself: the usual devices of
 * MidiSystem and AudioSystem, AudioClip, and the synthesizer of OpenJDK.
 * Plays (for ci/java17-sound-test.sh), and has to end by itself.
 */
import java.applet.Applet;
import java.applet.AudioClip;
import java.io.ByteArrayInputStream;
import java.io.File;
import javax.sound.midi.*;
import javax.sound.sampled.*;

public class SoundTest17 {
    static int failed;

    static void check(String what, boolean ok) {
        System.out.println((ok ? "ok      " : "FAILED  ") + what);
        if (!ok) failed++;
    }

    static String name(MidiDevice d) {
        return d.getDeviceInfo().getName();
    }

    @SuppressWarnings({"deprecation", "removal"})
    static void serialPort() throws Exception {
        System.setProperty("javax.sound.midi.Receiver", "#Serial MIDI Out");
        Receiver receiver = MidiSystem.getReceiver();
        MidiDevice device = ((MidiDeviceReceiver) receiver).getMidiDevice();
        check("by property: " + name(device), name(device).equals("Serial MIDI Out"));
        check("its receivers: " + device.getReceivers().size(), device.getReceivers().size() == 1 && device.getTransmitters().isEmpty());
        receiver.close();
        device.close();
        Transmitter transmitter = MidiSystem.getTransmitter();
        device = ((MidiDeviceTransmitter) transmitter).getMidiDevice();
        check("transmitter of " + name(device), device.isOpen() && device.getTransmitters().size() == 1);
        transmitter.close();
        check("closed with it", !device.isOpen());
    }

    public static void main(String[] args) throws Exception {
        for (Mixer.Info info : AudioSystem.getMixerInfo()) System.out.println("mixer: " + info.getName());
        check("one mixer", AudioSystem.getMixerInfo().length == 1);
        // (closed by try, which Java 1.4 did not know)
        try (Clip clip = AudioSystem.getClip()) {
            clip.open(new AudioFormat(8000, 8, 1, true, true), new byte[800], 0, 800);
            clip.start();
            clip.drain();
            check("clip", clip.getFramePosition() == 800);
        }

        // Receiver: the synthesizer and not the serial port, open until it is closed
        Receiver receiver = MidiSystem.getReceiver();
        MidiDevice device = ((MidiDeviceReceiver) receiver).getMidiDevice();
        check("receiver of " + name(device), device instanceof Synthesizer && device.isOpen());
        receiver.send(new ShortMessage(ShortMessage.NOTE_ON, 0, 60, 100), -1);
        Thread.sleep(300);
        receiver.close();
        check("closed with it", !device.isOpen());
        // (the serial port of a Pegasos in QEMU does not have the speed of MIDI)
        try {
            serialPort();
        }
        catch (MidiUnavailableException e) {
            System.out.println("not checked: " + e.getMessage());
        }
        System.clearProperty("javax.sound.midi.Receiver");

        // Sequencer without a synthesizer, with one of another maker, and with its own
        Sequencer sequencer = MidiSystem.getSequencer(false);
        check("not connected", sequencer.getTransmitters().isEmpty());
        Sequence sequence = new Sequence(Sequence.PPQ, 100);
        Track track = sequence.createTrack();
        track.add(new MidiEvent(new ShortMessage(ShortMessage.NOTE_ON, 0, 64, 100), 0));
        track.add(new MidiEvent(new ShortMessage(ShortMessage.NOTE_OFF, 0, 64, 0), 80));
        sequencer = MidiSystem.getSequencer();
        sequencer.open();
        sequencer.setSequence(sequence);
        sequencer.start();
        check("sequencer runs", sequencer.isRunning());
        while (sequencer.isRunning()) Thread.sleep(20);
        sequencer.close();
        for (MidiDevice.Info info : MidiSystem.getMidiDeviceInfo())
            if (info.getName().equals("Gervill")) check("Gervill", MidiSystem.getMidiDevice(info) instanceof Synthesizer);

        // AudioClip: sounds and music
        File wav = new File("clip17.wav"), mid = new File("clip17.mid");
        AudioSystem.write(new AudioInputStream(new ByteArrayInputStream(new byte[4000]), new AudioFormat(8000, 8, 1, false, true), 4000),
            AudioFileFormat.Type.WAVE, wav);
        MidiSystem.write(sequence, 1, mid);
        try {
            AudioSystem.getAudioInputStream(mid);
            check("music is no sound", false);
        } catch (UnsupportedAudioFileException e) {
            check("music is no sound", true);
        }
        for (File file : new File[] { wav, mid }) {
            AudioClip clip = Applet.newAudioClip(file.toURI().toURL());
            clip.play();
            Thread.sleep(300);
            clip.stop();
            clip.loop();
            Thread.sleep(300);
            clip.stop();
            // (the program must end after this one, too)
            clip.play();
            file.delete();
        }
        check("AudioClip", true);
        System.out.println(failed == 0 ? "DONE" : failed + " FAILED");
    }
}

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.util.List;
import java.util.zip.CRC32;
import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiEvent;
import javax.sound.midi.MidiSystem;
import javax.sound.midi.Sequence;
import javax.sound.midi.ShortMessage;
import javax.sound.midi.Track;
import javax.sound.sampled.AudioFileFormat;
import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;

/** javax.sound without playing: files and formats. ci/SoundTest.java plays */
public class AudioTest {
    static String sum(byte[] data) {
        CRC32 crc = new CRC32();
        crc.update(data);
        return data.length + " bytes, " + Long.toHexString(crc.getValue());
    }

    public static void main(String[] args) throws Exception {
        AudioFormat cd = new AudioFormat(44100, 16, 2, true, false);
        byte[] data = new byte[8820 * 4];
        for (int i = 0; i < data.length / 4; i++) {
            int left = i * 41 % 20000 - 10000, right = i * 17 % 9000 - 4500;
            data[4 * i] = (byte) left;
            data[4 * i + 1] = (byte) (left >> 8);
            data[4 * i + 2] = (byte) right;
            data[4 * i + 3] = (byte) (right >> 8);
        }
        for (AudioFileFormat.Type type : List.of(AudioFileFormat.Type.WAVE, AudioFileFormat.Type.AU, AudioFileFormat.Type.AIFF)) {
            File file = new File("audiotest." + type.getExtension());
            AudioSystem.write(new AudioInputStream(new ByteArrayInputStream(data), cd, data.length / 4), type, file);
            System.out.println(type + ": " + AudioSystem.getAudioFileFormat(file));
            try (AudioInputStream in = AudioSystem.getAudioInputStream(file)) {
                System.out.println("  " + in.getFormat() + " " + in.getFrameLength() + " frames, " + sum(in.readAllBytes()));
            }
            file.delete();
        }
        List<AudioFormat> formats = List.of(new AudioFormat(44100, 16, 2, true, true), new AudioFormat(44100, 8, 2, true, false),
            new AudioFormat(AudioFormat.Encoding.ULAW, 44100, 8, 2, 2, 44100, false));
        for (AudioFormat to : formats) {
            AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(data), cd, data.length / 4);
            System.out.println("to " + to + ": " + sum(AudioSystem.getAudioInputStream(to, in).readAllBytes()));
        }
        try {
            AudioSystem.getAudioInputStream(new ByteArrayInputStream(new byte[200]));
        } catch (Exception e) {
            System.out.println(e.getClass().getName());
        }

        Sequence sequence = new Sequence(Sequence.PPQ, 96);
        Track track = sequence.createTrack();
        track.add(new MidiEvent(new MetaMessage(0x51, new byte[] { 7, (byte) 0xa1, 0x20 }, 3), 0));
        for (int i = 0; i < 40; i++) {
            track.add(new MidiEvent(new ShortMessage(ShortMessage.NOTE_ON, i % 3, 40 + i, 100), i * 48));
            track.add(new MidiEvent(new ShortMessage(ShortMessage.NOTE_OFF, i % 3, 40 + i, 0), i * 48 + 200));
        }
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        MidiSystem.write(sequence, 1, out);
        System.out.println("MIDI: " + sum(out.toByteArray()));
        sequence = MidiSystem.getSequence(new ByteArrayInputStream(out.toByteArray()));
        System.out.println(sequence.getResolution() + " " + sequence.getTickLength() + " " + sequence.getMicrosecondLength());
        StringBuilder text = new StringBuilder();
        for (Track t : sequence.getTracks())
            for (int i = 0; i < t.size(); i++)
                text.append(t.get(i).getTick()).append(t.get(i).getMessage().getStatus()).append(' ');
        System.out.println(sequence.getTracks().length + " tracks, " + sum(text.toString().getBytes()));
    }
}

/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Iterator;

import javax.sound.midi.MetaMessage;
import javax.sound.midi.MidiEvent;
import javax.sound.midi.MidiFileFormat;
import javax.sound.midi.MidiMessage;
import javax.sound.midi.MidiSystem;
import javax.sound.midi.Sequence;
import javax.sound.midi.ShortMessage;
import javax.sound.midi.Track;
import javax.sound.sampled.AudioFileFormat;
import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.LineUnavailableException;
import javax.sound.sampled.TargetDataLine;
import javax.sound.sampled.AudioInputStream;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.BooleanControl;
import javax.sound.sampled.Clip;
import javax.sound.sampled.DataLine;
import javax.sound.sampled.EnumControl;
import javax.sound.sampled.FloatControl;
import javax.sound.sampled.Line;
import javax.sound.sampled.LineEvent;
import javax.sound.sampled.LineListener;
import javax.sound.sampled.SourceDataLine;

/**
 * Tests javax.sound. "files": formats, files and conversions, must print the
 * same as with the JDK. "amiga": files that only JAmiga reads. "play": plays,
 * prints "ok" or "FAILED" for each part (in an emulator, or for the ears);
 * "tones": sounds for ci/soundcheck.py, which looks at a recording.
 */
public class SoundTest
{
  static final AudioFormat.Encoding SIGNED = AudioFormat.Encoding.PCM_SIGNED;

  public static void main(String[] args) throws Exception
  {
    String what = args.length == 0 ? "play" : args[0];
    if (what.equals("files"))
      files();
    else if (what.equals("amiga"))
      amiga();
    else if (what.equals("tones"))
      tones();
    else if (what.equals("record"))
      record();
    else
      play();
  }

  static String hex(byte[] b)
  {
    StringBuffer s = new StringBuffer();
    for (int i = 0; i < b.length; i++)
      {
        s.append(Integer.toHexString(b[i] & 255 | 256).substring(1));
        if (i % 4 == 3)
          s.append(' ');
      }
    return s.toString();
  }

  // ----- record -----

  /**
   * Records from the parallel port, with or without a sampler: is there one
   * sample after the other for the whole time? Prints how loud and how high
   * it is, for a sampler with a tone
   */
  static void record() throws Exception
  {
    if (AudioSystem.getMixer(null).getTargetLineInfo().length == 0)
      {
        System.out.println("no port for a sampler");
        System.out.println("DONE");
        return;
      }
    AudioFormat[] f = { new AudioFormat(8000, 8, 1, true, true), new AudioFormat(8000, 16, 1, true, false),
                        new AudioFormat(8000, 8, 2, false, true), new AudioFormat(6000, 16, 1, true, true),
                        new AudioFormat(16000, 8, 1, true, true) };
    for (int i = 0; i < f.length; i++)
      {
        int rate = (int) f[i].getSampleRate();
        int size = f[i].getFrameSize();
        TargetDataLine line = AudioSystem.getTargetDataLine(f[i]);
        line.open(f[i], rate * size);
        check("buffer", line.getBufferSize(), rate * size, rate * size);
        byte[] b = new byte[rate * size];
        // (an A500 loads and compiles for a moment)
        line.start();
        line.read(b, 0, rate / 5 * size);
        line.stop();
        line.flush();
        int before = line.getFramePosition();
        long time = System.currentTimeMillis();
        line.start();
        int n = line.read(b, 0, b.length);
        time = System.currentTimeMillis() - time;
        check(f[i] + ": bytes", n, b.length, b.length);
        check("time in ms", time, 960, 1080);
        check("position", line.getFramePosition() - before, rate, 5 * rate / 2);
        line.stop();
        // What is left, and then nothing any more
        int left = line.available();
        byte[] rest = new byte[2 * rate * size];
        check("the rest", line.read(rest, 0, rest.length), left, left + left / 50 + 8 * size);
        check("after stop()", line.read(rest, 0, size), 0, 0);
        line.close();
        check("after close()", line.read(rest, 0, size), 0, 0);
        int high = f[i].isBigEndian() ? 0 : size / f[i].getChannels() - 1;
        int sign = f[i].getEncoding().equals(AudioFormat.Encoding.PCM_UNSIGNED) ? 128 : 0;
        int most = 0;
        int first = -1;
        int last = -1;
        int waves = -1;
        for (int k = size + high; k < n; k += size)
          {
            int v = (byte) (b[k] ^ sign);
            most = Math.max(most, Math.abs(v));
            if (v >= 0 && (byte) (b[k - size] ^ sign) < 0)
              {
                if (first < 0)
                  first = k / size;
                last = k / size;
                waves++;
              }
          }
        System.out.println("        up to " + most + (waves > 0 ? ", " + waves * rate / (last - first) + " Hz" : ""));
      }
    // One at a time
    TargetDataLine one = AudioSystem.getTargetDataLine(f[0]);
    one.open(f[0]);
    boolean refused = false;
    try
      {
        AudioSystem.getTargetDataLine(f[0]).open(f[0]);
      }
    catch (LineUnavailableException e)
      {
        refused = true;
      }
    check("only one at a time", refused);
    // A thread that waits comes back when the line is closed
    final TargetDataLine line = one;
    final int[] result = { -1 };
    Thread t = new Thread()
      {
        public void run()
        {
          result[0] = line.read(new byte[80000], 0, 80000);
        }
      };
    one.start();
    t.start();
    Thread.sleep(500);
    one.close();
    t.join(3000);
    check("close() ends read()", result[0], 1, 20000);
    // Into a file
    File file = new File("aufnahme-test.wav");
    final TargetDataLine again = AudioSystem.getTargetDataLine(f[1]);
    again.open(f[1]);
    new Thread()
      {
        public void run()
        {
          try
            {
              while (again.getFramePosition() < 12000)
                Thread.sleep(50);
            }
          catch (InterruptedException e)
            {
            }
          again.stop();
        }
      }.start();
    again.start();
    AudioSystem.write(new AudioInputStream(again), AudioFileFormat.Type.WAVE, file);
    again.close();
    AudioInputStream in = AudioSystem.getAudioInputStream(file);
    check("a file with " + in.getFormat(), in.getFrameLength(), 11000, 30000);
    in.close();
    file.delete();
    System.out.println(failed == 0 ? "DONE" : failed + " FAILED");
  }

  // ----- files -----

  static byte[] data(int size)
  {
    byte[] data = new byte[size];
    for (int i = 0; i < size; i++)
      data[i] = (byte) (i * 37 + 5);
    return data;
  }

  static byte[] readAll(InputStream in) throws IOException
  {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    byte[] b = new byte[60];
    int n;
    while ((n = in.read(b)) > 0)
      out.write(b, 0, n);
    return out.toByteArray();
  }

  static void files() throws Exception
  {
    AudioFormat cd = new AudioFormat(44100, 16, 2, true, false);
    AudioFormat[] f = {
      cd, new AudioFormat(8000, 8, 1, true, false), new AudioFormat(8000, 8, 1, false, false),
      new AudioFormat(22050, 16, 1, true, true), new AudioFormat(AudioFormat.Encoding.ULAW, 8000, 8, 1, 1, 8000, true),
      new AudioFormat(AudioFormat.Encoding.ALAW, 8000, 8, 1, 1, 8000, true), new AudioFormat(8000, 24, 1, true, true),
      new AudioFormat(11025, 32, 2, true, true)
    };
    System.out.println("--- names");
    for (int i = 0; i < f.length; i++)
      System.out.println(f[i]);
    System.out.println(new AudioFormat(SIGNED, -1, -1, -1, -1, -1, true));
    System.out.println(new AudioFormat(SIGNED, 8000, 24, 3, 9, 4000, true));
    System.out.println(new AudioFormat.Encoding("ULAW").equals(AudioFormat.Encoding.ULAW));
    System.out.println(LineEvent.Type.START + " " + LineEvent.Type.STOP + " " + LineEvent.Type.OPEN + " " + LineEvent.Type.CLOSE);
    System.out.println(FloatControl.Type.MASTER_GAIN + "," + FloatControl.Type.VOLUME + "," + FloatControl.Type.PAN + ","
                       + FloatControl.Type.BALANCE + "," + FloatControl.Type.SAMPLE_RATE + "," + FloatControl.Type.AUX_SEND + ","
                       + FloatControl.Type.AUX_RETURN + "," + FloatControl.Type.REVERB_SEND + "," + FloatControl.Type.REVERB_RETURN
                       + "," + BooleanControl.Type.MUTE + "," + BooleanControl.Type.APPLY_REVERB + "," + EnumControl.Type.REVERB);
    DataLine.Info info = new DataLine.Info(Clip.class, cd);
    System.out.println(info);
    System.out.println(new DataLine.Info(SourceDataLine.class, cd, 4096));
    System.out.println(new DataLine.Info(Clip.class, new AudioFormat[] { cd, cd }, 1, 4096));
    System.out.println(new Line.Info(Clip.class) + " " + new Line.Info(DataLine.class).matches(info) + " "
                       + info.matches(new Line.Info(DataLine.class)) + " " + info.isFormatSupported(cd));
    AudioFormat any = new AudioFormat(SIGNED, -1, 16, 2, 4, -1, false);
    System.out.println(cd.matches(any) + " " + any.matches(cd) + " " + cd.matches(f[3]) + " " + f[1].matches(f[2]));

    AudioFileFormat.Type[] types = { AudioFileFormat.Type.WAVE, AudioFileFormat.Type.AU, AudioFileFormat.Type.AIFF,
                                     AudioFileFormat.Type.AIFC, AudioFileFormat.Type.SND };
    for (int i = 0; i < types.length; i++)
      System.out.print(types[i] + "/" + types[i].getExtension() + " ");
    System.out.println();

    for (int i = 0; i < f.length; i++)
      {
        System.out.println("--- write " + f[i]);
        for (int j = 0; j < types.length; j++)
          try
            {
              byte[] data = data(48);
              // (the JDK rounds 32 bits to a float)
              if (i == 7)
                for (int k = 2; k < 48; k += 4)
                  data[k] = data[k + 1] = 0;
              ByteArrayOutputStream out = new ByteArrayOutputStream();
              int n = AudioSystem.write(new AudioInputStream(new ByteArrayInputStream(data), f[i], 48 / f[i].getFrameSize()),
                                        types[j], out);
              byte[] file = out.toByteArray();
              System.out.println(types[j] + " " + n + " " + hex(file));
              InputStream in = new ByteArrayInputStream(file);
              System.out.println("  " + AudioSystem.getAudioFileFormat(in));
              AudioInputStream ais = AudioSystem.getAudioInputStream(in);
              System.out.println("  " + ais.getFormat() + " " + ais.getFrameLength() + " " + ais.available() + " " + hex(readAll(ais)));
              File disk = new File("soundtest.tmp");
              n = AudioSystem.write(new AudioInputStream(new ByteArrayInputStream(data), f[i], 48 / f[i].getFrameSize()),
                                    types[j], disk);
              System.out.println("  " + n + " " + disk.length() + " " + AudioSystem.getAudioFileFormat(disk));
              ais = AudioSystem.getAudioInputStream(disk.toURL());
              System.out.println("  " + hex(readAll(ais)));
              ais.close();
              disk.delete();
            }
          catch (IllegalArgumentException e)
            {
              System.out.println(types[j] + " " + e);
            }
      }

    System.out.println("--- convert");
    for (int i = 0; i < f.length; i++)
      for (int j = 0; j < 4; j++)
        {
          // The same size, or the usual unpacking: here all do the same.
          // (To 16 bits without a sign the JDK leaves the data as they are)
          int bits = i == 4 || i == 5 ? 16 : f[i].getSampleSizeInBits();
          int channels = f[i].getChannels();
          if (bits != 16 && bits != 8 || bits == 8 && j > 1 || bits == 16 && (j & 1) != 0)
            continue;
          AudioFormat to = new AudioFormat(f[i].getSampleRate(), bits, channels, (j & 1) == 0, j > 1);
          if (! AudioSystem.isConversionSupported(to, f[i]))
            continue;
          AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(data(256)), f[i], 256 / f[i].getFrameSize());
          in = AudioSystem.getAudioInputStream(to, in);
          System.out.println(f[i] + " -> " + to + ": " + in.getFrameLength() + " " + hex(readAll(in)));
        }
    AudioFormat.Encoding[] laws = { AudioFormat.Encoding.ULAW, AudioFormat.Encoding.ALAW };
    for (int i = 0; i < 2; i++)
      {
        // (the JDK rounds other values in a different way, and the loudest ones wrap around)
        byte[] data = data(512);
        for (int k = 0; k < 512; k += 2)
          {
            data[k] = (byte) (data[k] * 3 / 4);
            data[k + 1] = 0;
          }
        AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(data), f[3], 256);
        in = AudioSystem.getAudioInputStream(laws[i], in);
        System.out.println(in.getFormat() + " " + hex(readAll(in)));
        in = new AudioInputStream(new ByteArrayInputStream(data(256)), f[4 + i], 256);
        in = AudioSystem.getAudioInputStream(SIGNED, in);
        System.out.println(in.getFormat() + " " + in.getFrameLength());
      }

    System.out.println("--- streams and errors");
    AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(data(24)), cd, 3);
    System.out.println(in.read(new byte[7]) + " " + in.available() + " " + in.skip(5) + " " + in.read(new byte[40]) + " "
                       + in.read(new byte[4]) + " " + in.getFrameLength());
    try
      {
        in.read();
      }
    catch (IOException e)
      {
        System.out.println(e);
      }
    try
      {
        AudioSystem.getAudioInputStream(new ByteArrayInputStream(data(300)));
      }
    catch (Exception e)
      {
        System.out.println(e);
      }
    try
      {
        AudioSystem.getAudioFileFormat(new ByteArrayInputStream(data(300)));
      }
    catch (Exception e)
      {
        System.out.println(e);
      }

    System.out.println("--- MIDI");
    Sequence sequence = new Sequence(Sequence.PPQ, 96);
    Track track = sequence.createTrack();
    MetaMessage tempo = new MetaMessage();
    tempo.setMessage(0x51, new byte[] { 7, (byte) 0xa1, 0x20 }, 3);
    track.add(new MidiEvent(tempo, 0));
    for (int i = 0; i < 8; i++)
      {
        ShortMessage on = new ShortMessage();
        on.setMessage(ShortMessage.NOTE_ON, i % 3, 60 + i, 100);
        track.add(new MidiEvent(on, i * 96));
        ShortMessage off = new ShortMessage();
        off.setMessage(ShortMessage.NOTE_OFF, i % 3, 60 + i, 0);
        track.add(new MidiEvent(off, i * 96 + 200));
      }
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    MidiSystem.write(sequence, 0, out);
    byte[] file = out.toByteArray();
    System.out.println(file.length + " " + sequence.getTickLength() + " " + sequence.getMicrosecondLength());
    MidiFileFormat format = MidiSystem.getMidiFileFormat(new ByteArrayInputStream(file));
    System.out.println(format.getType() + " " + format.getResolution() + " " + format.getDivisionType());
    sequence = MidiSystem.getSequence(new ByteArrayInputStream(file));
    track = sequence.getTracks()[0];
    System.out.println(sequence.getTracks().length + " " + sequence.getResolution() + " " + track.size() + " " + track.ticks());
    for (int i = 0; i < track.size(); i++)
      {
        MidiMessage m = track.get(i).getMessage();
        System.out.println(track.get(i).getTick() + ": " + hex(m.getMessage()));
      }
    System.out.println(new Sequence(Sequence.PPQ, 96).createTrack().size());
    // Running status, two tempos, and frames instead of quarter notes
    String[] midi = {
      "4d546864000000060000000100604d54726b00000028" + "00ff510307a120" + "00c005" + "1007" + "00904064" + "605064" + "204000"
        + "005000" + "60ff51030f4240" + "60804000" + "00ff2f00",
      "4d5468640000000600000001e7284d54726b0000000c" + "00904064" + "81484000" + "00ff2f00"
    };
    for (int j = 0; j < midi.length; j++)
      {
        sequence = MidiSystem.getSequence(new ByteArrayInputStream(bytes(midi[j])));
        System.out.println(sequence.getDivisionType() + " " + sequence.getResolution() + " " + sequence.getMicrosecondLength());
        track = sequence.getTracks()[0];
        for (int i = 0; i < track.size(); i++)
          System.out.println(track.get(i).getTick() + ": " + hex(track.get(i).getMessage().getMessage()));
        out = new ByteArrayOutputStream();
        MidiSystem.write(sequence, 0, out);
        System.out.println(hex(out.toByteArray()).substring(0, 36) + " " + sequence.getTickLength());
      }
    System.out.println("DONE");
  }

  // ----- what only JAmiga has -----

  static byte[] bytes(String hex)
  {
    byte[] b = new byte[hex.length() / 2];
    for (int i = 0; i < b.length; i++)
      b[i] = (byte) Integer.parseInt(hex.substring(2 * i, 2 * i + 2), 16);
    return b;
  }

  static void show(String name, String hex)
  {
    try
      {
        InputStream in = new ByteArrayInputStream(bytes(hex));
        AudioFileFormat f = AudioSystem.getAudioFileFormat(in);
        System.out.println(name + ": " + f);
        System.out.println("  " + hex(readAll(AudioSystem.getAudioInputStream(in))));
      }
    catch (Exception e)
      {
        System.out.println(name + ": " + e);
      }
  }

  static void amiga() throws Exception
  {
    String vhdr = "5648445200000014000000080000000000000020208d";
    show("8SVX", "464f524d00000034" + "38535658" + vhdr + "0100" + "00010000" + "424f445900000008" + "0102030405fffefd");
    show("8SVX instrument", "464f524d0000003a" + "38535658" + vhdr + "0200" + "00010000" + "424f44590000000c" + "0102030405fffefd01020304");
    show("8SVX packed", "464f524d00000030" + "38535658" + vhdr + "0101" + "00010000" + "424f445900000004" + "00109f0a");
    show("8SVX stereo", "464f524d00000040" + "38535658" + vhdr + "0100" + "00010000" + "4348414e0000000400000006" + "424f445900000008" + "0102030411121314");
    show("8SVX other packing", "464f524d00000030" + "38535658" + vhdr + "0107" + "00010000" + "424f445900000004" + "00109f0a");
    show("WAV extensible", "52494646000000005741564568696869020000000102" + "666d7420280000" + "00feff010022560000"
         + "44ac00000200100016001000000000000100000000001000800000aa00389b71" + "6461746104000000" + "01020304");
    show("WAV ADPCM", "52494646000000005741564" + "5666d74201000000002000100225600002256000001000400" + "6461746104000000" + "01020304");
    show("WAV without format", "524946460000000057415645" + "6461746104000000" + "01020304");
    show("AIFF-C sowt", "464f524d0000003841494643" + "434f4d4d0000001800010000000200" + "10400dac44000000000000736f77740000"
         + "53534e440000000c0000000000000000" + "01020304");
    // Every format into every other one: back again it must be nearly the same
    AudioFormat start = new AudioFormat(8000, 16, 2, true, true);
    int[] sizes = { 8, 16, 24, 32 };
    int wrong = 0;
    byte[] first = data(400);
    for (int s = 0; s < 6; s++)
      for (int kind = 0; kind < 4; kind++)
        {
          AudioFormat f = s < 4 ? new AudioFormat(8000, sizes[s], 2, (kind & 1) == 0, kind > 1)
            : new AudioFormat(s == 4 ? AudioFormat.Encoding.ULAW : AudioFormat.Encoding.ALAW, 8000, 8, 2, 2, 8000, false);
          AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(first), start, 100);
          byte[] back = readAll(AudioSystem.getAudioInputStream(start, AudioSystem.getAudioInputStream(f, in)));
          int limit = s == 0 ? 255 : s < 4 ? 0 : 1100;
          for (int i = 0; i < 400; i += 2)
            if (Math.abs((first[i] << 8 | first[i + 1] & 255) - (back[i] << 8 | back[i + 1] & 255)) > limit)
              wrong++;
          if (back.length != 400)
            wrong++;
        }
    System.out.println("there and back: " + wrong + " wrong");
    // Other rates and mono: a ramp stays a ramp
    byte[] ramp = new byte[2000];
    for (int i = 0; i < 1000; i++)
      {
        ramp[2 * i] = (byte) (i * 32 >> 8);
        ramp[2 * i + 1] = (byte) (i * 32);
      }
    float[] rates = { 4000, 8000, 11025, 22050, 44100, 48000 };
    AudioFormat from = new AudioFormat(22050, 16, 1, true, true);
    for (int r = 0; r < rates.length; r++)
      {
        AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(ramp), from, 1000);
        in = AudioSystem.getAudioInputStream(new AudioFormat(rates[r], 16, 2, true, true), in);
        byte[] b = readAll(in);
        int most = 0;
        for (int i = 0; i + 3 < b.length; i += 4)
          {
            int value = b[i + 2] << 8 | b[i + 3] & 255;
            most = Math.max(most, Math.abs(value - Math.min(999 * 32, (int) (i / 4 * 22050.0 / rates[r] * 32))));
          }
        System.out.println((int) rates[r] + " Hz: " + in.getFrameLength() + " frames, " + b.length + " bytes, "
                           + (most <= 3 ? "a ramp" : "wrong by " + most));
      }
    // Without a length only a file can be written
    AudioInputStream in = new AudioInputStream(new ByteArrayInputStream(data(30)), start, -1);
    File disk = new File("soundtest.tmp");
    System.out.println(AudioSystem.write(in, AudioFileFormat.Type.WAVE, disk) + " " + AudioSystem.getAudioFileFormat(disk));
    disk.delete();
    try
      {
        System.out.println(MidiSystem.getSequencer().getDeviceInfo());
      }
    catch (javax.sound.midi.MidiUnavailableException e)
      {
        System.out.println(e);
      }
    System.out.println("DONE");
  }

  // ----- play -----

  static int failed;

  static void check(String what, boolean ok)
  {
    System.out.println((ok ? "ok      " : "FAILED  ") + what);
    if (! ok)
      failed++;
  }

  /** value: about the expected one? */
  static void check(String what, long value, long from, long to)
  {
    check(what + " (" + value + ")", value >= from && value <= to);
  }

  static AudioFormat format(int rate, int channels)
  {
    return new AudioFormat(rate, 8, channels, true, true);
  }

  private static byte[] sine;

  /**
   * A tone for each side, 0: silence. Without floating point: that is slow, and
   * wrong in AROS on a 68000.
   */
  static byte[] tone(int rate, int left, int right, int ms)
  {
    if (sine == null)
      {
        sine = new byte[256];
        int x = 100 << 8;
        int y = 0;
        for (int i = 0; i < 256; i++)
          {
            sine[i] = (byte) (y >> 8);
            // 1608 / 65536 is 2 * pi / 256
            y += x * 1608 >> 16;
            x -= y * 1608 >> 16;
          }
      }
    int frames = rate * ms / 1000;
    int channels = right < 0 ? 1 : 2;
    byte[] data = new byte[frames * channels];
    for (int side = 0; side < channels; side++)
      {
        // 24 bits are a whole wave
        int step = (int) (((long) (side == 0 ? left : right) << 24) / rate);
        int angle = 0;
        for (int i = side; i < data.length; i += channels)
          {
            data[i] = sine[angle >> 16 & 255];
            angle += step;
          }
      }
    return data;
  }

  static Clip clip(int rate, int left, int right, int ms) throws Exception
  {
    Clip clip = AudioSystem.getClip();
    byte[] data = tone(rate, left, right, ms);
    clip.open(format(rate, right < 0 ? 1 : 2), data, 0, data.length);
    return clip;
  }

  static SourceDataLine stream(int rate, int channels, int buffer) throws Exception
  {
    AudioFormat f = format(rate, channels);
    SourceDataLine line = (SourceDataLine) AudioSystem.getLine(new DataLine.Info(SourceDataLine.class, f));
    line.open(f, buffer);
    return line;
  }

  static void set(Line line, FloatControl.Type type, float value)
  {
    ((FloatControl) line.getControl(type)).setValue(value);
  }

  static final class Events implements LineListener
  {
    final ArrayList list = new ArrayList();
    long stopped;

    public synchronized void update(LineEvent e)
    {
      list.add(e.getType().toString());
      if (e.getType() == LineEvent.Type.STOP)
        stopped = System.currentTimeMillis();
      notifyAll();
    }

    synchronized boolean await(String type, int ms) throws InterruptedException
    {
      long end = System.currentTimeMillis() + ms;
      while (! list.contains(type) && System.currentTimeMillis() < end)
        wait(100);
      return list.contains(type);
    }
  }

  /** Does something with a line a little later */
  static Thread later(final Line line, final String what, final int ms)
  {
    Thread t = new Thread()
    {
      public void run()
      {
        try
          {
            sleep(ms);
          }
        catch (InterruptedException e)
          {
          }
        if (what.equals("stop"))
          ((DataLine) line).stop();
        else if (what.equals("flush"))
          ((DataLine) line).flush();
        else
          line.close();
      }
    };
    t.start();
    return t;
  }

  static void play() throws Exception
  {
    long t;

    // A clip from start to end
    Clip c = clip(8000, 440, -1, 1000);
    Events events = new Events();
    c.addLineListener(events);
    check("length", c.getFrameLength() == 8000 && c.getMicrosecondLength() == 1000000);
    check("not running", ! c.isRunning() && ! c.isActive() && c.isOpen());
    t = System.currentTimeMillis();
    c.start();
    check("running", c.isRunning() && c.isActive());
    Thread.sleep(500);
    // (a slow Amiga has needed more than these 500 ms. And the first sound
    // after a start of AmigaOS 4.1 comes late, by 115 ms once: AHI begins)
    long expected = (System.currentTimeMillis() - t) * 8;
    int position = c.getFramePosition();
    check("position after " + expected / 8 + " ms", position, expected - 2400, expected + 500);
    check("end event", events.await("Stop", 3000));
    check("time to the end", events.stopped - t, 850, 1500);
    check("at the end", ! c.isRunning() && ! c.isActive());
    check("position at the end", c.getFramePosition(), 8000, 8000);

    // Stop, position, loop
    c.setFramePosition(2000);
    check("setFramePosition", c.getFramePosition(), 2000, 2000);
    c.start();
    Thread.sleep(250);
    c.stop();
    position = c.getFramePosition();
    check("position after stop", position, 3500, 6500);
    Thread.sleep(200);
    check("stays there", c.getFramePosition(), position, position);
    c.setLoopPoints(0, 1999);
    c.setFramePosition(0);
    t = System.currentTimeMillis();
    c.loop(3);
    c.drain();
    // 4 * 2000 frames and the rest
    check("drain() after loop(3)", System.currentTimeMillis() - t, 1600, 2400);
    check("position counts all rounds", c.getFramePosition(), 14000, 14000);
    c.setLoopPoints(0, -1);
    c.loop(Clip.LOOP_CONTINUOUSLY);
    Thread.sleep(1300);
    check("loops for ever", c.isRunning());
    c.loop(0);
    Thread.sleep(1300);
    check("loop(0) ends it", ! c.isRunning());
    events.list.clear();
    c.close();
    check("close", ! c.isOpen() && events.list.toString().equals("[Close]"));
    c.start();
    c.close();

    // More sounds than channels
    Clip[] many = new Clip[10];
    Events[] ends = new Events[many.length];
    for (int i = 0; i < many.length; i++)
      {
        many[i] = clip(8000, 300 + 100 * i, i % 3 == 0 ? 500 : -1, 600);
        ends[i] = new Events();
        many[i].addLineListener(ends[i]);
      }
    t = System.currentTimeMillis();
    for (int i = 0; i < many.length; i++)
      many[i].start();
    boolean all = true;
    long last = 0;
    for (int i = 0; i < many.length; i++)
      {
        all &= ends[i].await("Stop", 3000);
        last = Math.max(last, ends[i].stopped);
        many[i].close();
      }
    check("ten sounds at once end", all);
    check("time for that", last - t, 500, 1400);

    // The controls
    c = clip(22050, 440, 660, 100);
    FloatControl gain = (FloatControl) c.getControl(FloatControl.Type.MASTER_GAIN);
    gain.setValue(-10);
    check("gain", gain.getValue() == -10 && c.isControlSupported(FloatControl.Type.PAN)
          && ! c.isControlSupported(FloatControl.Type.REVERB_SEND));
    try
      {
        gain.setValue(20);
        check("too much gain", false);
      }
    catch (IllegalArgumentException e)
      {
        check("too much gain", true);
      }
    ((BooleanControl) c.getControl(BooleanControl.Type.MUTE)).setValue(true);
    c.start();
    c.drain();
    c.close();

    // A stream
    SourceDataLine s = stream(11025, 2, 4096);
    check("buffer", s.getBufferSize() >= 4096 && s.available() == s.getBufferSize());
    byte[] data = tone(11025, 440, 550, 2000);
    s.start();
    t = System.currentTimeMillis();
    check("write", s.write(data, 0, data.length) == data.length);
    s.drain();
    check("time for 2 s", System.currentTimeMillis() - t, 1900, 2700);
    check("stream position", s.getFramePosition(), 22050, 22050);
    check("empty", ! s.isActive() && s.available() == s.getBufferSize());
    s.stop();
    s.flush();
    // Before start() only the buffer is filled
    Thread other = later(s, "stop", 300);
    int n = s.write(data, 0, data.length);
    check("stop() ends write()", n, 1, data.length - 1);
    other.join();
    s.flush();
    check("flush() empties it", s.available() == s.getBufferSize());
    s.start();
    other = later(s, "close", 300);
    n = s.write(data, 0, data.length);
    check("close() ends write()", n, 1, data.length - 1);
    other.join();
    check("closed", ! s.isOpen() && s.write(data, 0, 100) == 0);
    // A short sound, less than the buffer
    s = stream(8000, 1, 8000);
    s.start();
    data = tone(8000, 700, -1, 60);
    s.write(data, 0, data.length);
    t = System.currentTimeMillis();
    s.drain();
    check("a short stream ends", System.currentTimeMillis() - t, 0, 700);
    s.close();

    // All formats, played without a sound, only for the time
    AudioFormat[] f = {
      new AudioFormat(44100, 16, 2, true, false), new AudioFormat(48000, 24, 2, true, true),
      new AudioFormat(AudioFormat.Encoding.ULAW, 8000, 8, 1, 1, 8000, true), new AudioFormat(11025, 8, 1, false, false)
    };
    for (int i = 0; i < f.length; i++)
      {
        c = AudioSystem.getClip();
        data = new byte[(int) f[i].getSampleRate() / 2 * f[i].getFrameSize()];
        c.open(f[i], data, 0, data.length);
        t = System.currentTimeMillis();
        c.start();
        c.drain();
        t = System.currentTimeMillis() - t;
        // (toString() is not part of the time: Java 17 loads many classes for it)
        check(f[i].toString(), t, 450, 1000);
        c.close();
      }

    // Clips that nobody closes: the memory comes back
    data = new byte[300000];
    for (int i = 0; i < 40; i++)
      {
        c = AudioSystem.getClip();
        c.open(format(8000, 1), data, 0, data.length);
      }
    check("40 forgotten clips", true);
    // The usual way of small programs: the clip closes itself at the end
    final Clip self = clip(8000, 880, -1, 200);
    events = new Events();
    self.addLineListener(events);
    self.addLineListener(new LineListener()
    {
      public void update(LineEvent e)
      {
        if (e.getType() == LineEvent.Type.STOP)
          self.close();
      }
    });
    self.start();
    check("closes itself", events.await("Close", 2000));
    // The program ends while this one plays
    clip(8000, 220, -1, 1000).loop(Clip.LOOP_CONTINUOUSLY);
    System.out.println(failed == 0 ? "DONE" : failed + " FAILED");
  }

  // ----- tones for ci/soundcheck.py -----

  static void one(Clip c) throws Exception
  {
    System.out.println(c.getFormat());
    c.start();
    c.drain();
    c.close();
    Thread.sleep(300);
  }

  static void tones() throws Exception
  {
    // (time for ci/sound-test.sh to see where the recording begins)
    Thread.sleep(2000);
    Clip c;
    one(clip(11025, 440, -1, 1000));
    one(clip(22050, 500, 800, 1000));
    // CD quality: the hardware gets every second frame
    AudioFormat cd = new AudioFormat(44100, 16, 2, true, false);
    byte[] small = tone(44100, 1000, 700, 1000);
    byte[] data = new byte[small.length * 2];
    for (int i = 0; i < small.length; i++)
      data[2 * i + 1] = small[i];
    c = AudioSystem.getClip();
    c.open(cd, data, 0, data.length);
    one(c);
    // Quieter, and on one side
    c = clip(11025, 600, -1, 1000);
    set(c, FloatControl.Type.MASTER_GAIN, -12);
    one(c);
    c = clip(11025, 650, -1, 1000);
    set(c, FloatControl.Type.PAN, 1);
    one(c);
    // Without a gap: loops and a stream, while the program works
    c = clip(8000, 400, -1, 250);
    c.loop(7);
    c.drain();
    c.close();
    Thread.sleep(300);
    SourceDataLine s = stream(16000, 1, 8000);
    s.start();
    data = tone(16000, 900, -1, 1000);
    for (int i = 0; i < 40; i++)
      {
        s.write(data, i % 10 * 1600, 1600);
        if (i % 5 == 4)
          System.gc();
      }
    s.drain();
    s.close();
    Thread.sleep(300);
    // Six at once: four are heard, all of them end in time. Several times,
    // because the newer sounds take channels that were stopped just before
    Clip[] six = new Clip[6];
    for (int i = 0; i < 6; i++)
      six[i] = clip(8000, 500 + 200 * i, -1, 1000);
    for (int round = 0; round < 8; round++)
      {
        for (int i = 0; i < 6; i++)
          {
            six[i].setFramePosition(0);
            six[i].start();
          }
        for (int i = 0; i < 6; i++)
          six[i].drain();
        Thread.sleep(300 + 7 * round);
      }
    for (int i = 0; i < 6; i++)
      six[i].close();
    System.out.println("DONE");
  }
}

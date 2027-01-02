/*
 * ZweiTest.java - two programs that want the same things at the same time
 *
 *   java ZweiTest A drawer [step] ...   and at the same time
 *   java ZweiTest B drawer [step] ...
 *
 * The drawer must be empty. Before each step the programs wait for each other. Each
 * step may say that something is in use, but must end.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.Toolkit;
import java.awt.datatransfer.*;
import java.io.*;
import java.net.*;
import java.nio.channels.*;
import java.util.prefs.Preferences;
import javax.sound.midi.*;
import javax.sound.sampled.*;

public class ZweiTest implements Runnable {
    static final int LIMIT = 300;
    static final String[] ALL = { "clip", "serial", "record", "sound", "prefs", "file", "lock", "rename", "port", "memory" };
    static String me, other, step = "";
    static File dir;
    static volatile long begun;

    /** Ends the program when a step stands still */
    public void run() {
        for (;;) {
            try { Thread.sleep(1000); } catch (InterruptedException e) { }
            if (begun != 0 && System.currentTimeMillis() - begun > LIMIT * 1000L) {
                System.out.println(me + " HANG " + step);
                System.out.flush();
                Runtime.getRuntime().halt(20);
            }
        }
    }

    static void meet(String name) throws Exception {
        new FileOutputStream(new File(dir, me + name)).close();
        File f = new File(dir, other + name);
        while (!f.exists()) Thread.sleep(100);
    }

    static String clip() throws Exception {
        Clipboard c = Toolkit.getDefaultToolkit().getSystemClipboard();
        int mine = 0, his = 0, busy = 0;
        for (int i = 0; i < 40; i++)
            try {
                StringSelection s = new StringSelection(me + " " + i);
                c.setContents(s, s);
                String t = (String) c.getContents(null).getTransferData(DataFlavor.stringFlavor);
                if (t.startsWith(me)) mine++;
                else if (t.startsWith(other)) his++;
            } catch (Exception e) { busy++; }
        return "own " + mine + ", other " + his + ", errors " + busy;
    }

    static String serial() throws Exception {
        MidiDevice.Info[] all = MidiSystem.getMidiDeviceInfo();
        StringBuffer b = new StringBuffer();
        for (int i = 0; i < all.length; i++) {
            MidiDevice d = MidiSystem.getMidiDevice(all[i]);
            if (d instanceof Sequencer || d instanceof Synthesizer) continue;
            b.append(all[i].getName()).append(": ");
            try {
                d.open();
                Thread.sleep(3000);
                d.close();
                b.append("open; ");
            } catch (MidiUnavailableException e) { b.append(e.getMessage()).append("; "); }
            meet("serial" + i);
        }
        return b.toString();
    }

    static String record() throws Exception {
        AudioFormat f = new AudioFormat(8000, 8, 1, true, false);
        DataLine.Info info = new DataLine.Info(TargetDataLine.class, f);
        if (!AudioSystem.isLineSupported(info)) return "no port";
        TargetDataLine l = (TargetDataLine) AudioSystem.getLine(info);
        try { l.open(f); } catch (LineUnavailableException e) { return e.getMessage(); }
        l.start();
        int n = l.read(new byte[8000], 0, 8000);
        Thread.sleep(3000);
        l.stop();
        l.close();
        return n + " bytes";
    }

    static String sound() throws Exception {
        AudioFormat f = new AudioFormat(11025, 8, 2, true, false);
        SourceDataLine[] l = new SourceDataLine[3];
        byte[] data = new byte[22050];
        for (int i = 0; i < data.length; i++) data[i] = (byte) (i / 2 % 25 * 2);
        long t = System.currentTimeMillis();
        for (int i = 0; i < 3; i++) {
            l[i] = (SourceDataLine) AudioSystem.getLine(new DataLine.Info(SourceDataLine.class, f));
            l[i].open(f);
            l[i].start();
        }
        for (int k = 0; k < 4; k++) for (int i = 0; i < 3; i++) l[i].write(data, 0, data.length);
        for (int i = 0; i < 3; i++) { l[i].drain(); l[i].close(); }
        return "4 s of sound in " + (System.currentTimeMillis() - t) + " ms";
    }

    static String prefs() throws Exception {
        Preferences p = Preferences.userRoot().node("zweitest");
        int errors = 0;
        long first = 0, longest = 0;
        String last = "";
        for (int i = 0; i < 20; i++) {
            p.put(me + i, "x" + i);
            long t = System.currentTimeMillis();
            try { p.flush(); } catch (java.util.prefs.BackingStoreException e) { errors++; last = " " + e; }
            t = System.currentTimeMillis() - t;
            if (i == 0) first = t;
            else if (t > longest) longest = t;
        }
        meet("prefs2");
        p.sync();
        int mine = 0, his = 0;
        for (int i = 0; i < 20; i++) {
            if (p.get(me + i, null) != null) mine++;
            if (p.get(other + i, null) != null) his++;
        }
        meet("prefs3");
        return "own " + mine + ", other " + his + ", errors " + errors + last + ", flush: first " + first + ", longest " + longest + " ms";
    }

    static String file() throws Exception {
        File f = new File(dir, "common");
        try {
            OutputStream o = new FileOutputStream(f);
            o.write(me.getBytes());
            Thread.sleep(3000);
            o.close();
            return "written";
        } catch (IOException e) { return e.toString(); }
    }

    static String lock() throws Exception {
        RandomAccessFile f;
        try { f = new RandomAccessFile(new File(dir, "lockfile"), "rw"); } catch (IOException e) { return e.toString(); }
        long t = System.currentTimeMillis();
        String s;
        try {
            FileLock l = f.getChannel().lock();
            s = "locked after " + (System.currentTimeMillis() - t) + " ms";
            Thread.sleep(3000);
            l.release();
        } catch (IOException e) { s = e.toString(); }
        f.close();
        return s;
    }

    static String rename() throws Exception {
        File f = new File(dir, "ren"), g = new File(dir, "ren2");
        if (me.equals("A")) { OutputStream o = new FileOutputStream(f); o.write(1); o.close(); }
        meet("rename1");
        if (me.equals("A")) {
            InputStream i = new FileInputStream(f);
            meet("rename2");
            meet("rename3");
            i.close();
            return "read";
        }
        meet("rename2");
        String s = "rename " + f.renameTo(g) + ", delete " + (f.delete() || g.delete());
        meet("rename3");
        return s;
    }

    static String port() throws Exception {
        try {
            ServerSocket s = new ServerSocket(8099);
            Thread.sleep(3000);
            s.close();
            return "port open";
        } catch (IOException e) { return e.toString(); }
    }

    static String memory() throws Exception {
        byte[][] all = new byte[4000][];
        int n = 0;
        try { for (; n < 4000; n++) all[n] = new byte[1 << 18]; } catch (OutOfMemoryError e) { }
        Thread.sleep(2000);
        all = null;
        System.gc();
        return n / 4 + " MB";
    }

    public static void main(String[] args) throws Exception {
        me = args[0];
        other = me.equals("A") ? "B" : me.equals("B") ? "A" : me;	// (S: alone)
        dir = new File(args[1]);
        Thread w = new Thread(new ZweiTest());
        w.setDaemon(true);
        w.start();
        String[] steps = ALL;
        if (args.length > 2) { steps = new String[args.length - 2]; System.arraycopy(args, 2, steps, 0, steps.length); }
        for (int i = 0; i < steps.length; i++) {
            step = steps[i];
            begun = 0;
            meet(step);
            begun = System.currentTimeMillis();
            String s;
            try { s = (String) ZweiTest.class.getDeclaredMethod(step, new Class[0]).invoke(null, new Object[0]); }
            catch (java.lang.reflect.InvocationTargetException e) { s = "ERROR " + e.getTargetException(); }
            System.out.println(me + " " + step + ": " + s + " (" + (System.currentTimeMillis() - begun) + " ms)");
        }
        begun = System.currentTimeMillis();
        System.out.println(me + " DONE");
        System.exit(0);
    }
}

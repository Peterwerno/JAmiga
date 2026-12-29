/*
 * NetBeansHolen.java - fetches the installer of NetBeans IDE 3.5.1 from
 * archive.org and takes NetBeans out of it, all on the Amiga. NetBeans is
 * not part of JAmiga, see NetBeans.txt. unpack.py does the second half on
 * a PC or Mac; both must give the same files.
 *
 *   java -cp nb.jar NetBeansHolen <default drawer> [<drawer>] [ALL] [FROM <installer>]
 *
 * -Dnetbeans.url=<address>  fetches the installer from another place.
 *
 * Java 1.4 source level.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.ByteArrayInputStream;
import java.io.EOFException;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.zip.Inflater;
import java.util.zip.InflaterInputStream;

public class NetBeansHolen {
    /**
     * With http, which saves the Amiga the decryption of 30 MB: the SHA-1
     * below tells whether it is the right file, whoever sent it.
     */
    static final String ADDRESS =
        "http://archive.org/download/tucows_290197_NetBeans_IDE/NetBeansIDE-release351-win32.exe";
    static final int SIZE = 30522863;
    static final String SHA1 = "aba0b184dec6968ae7bceea4bf14711d1f117a2c";

    // The installer is a program with a ZIP archive behind it. It is always
    // the same file (SHA1), so these are known:
    static final int ZIP_START = 256559;
    static final int ZIP_DIRECTORY = ZIP_START + 30056236;
    static final int ZIP_ENTRIES = 2003;

    /** In the drawer until everything is unpacked */
    static final String PART = "Installer.part";
    /** Written last: with this file NetBeans is complete */
    static final String LAST = "lib/ext/boot.jar";

    /** What JAmiga needs of modules/, as in unpack.py */
    static final HashSet MODULES = new HashSet(Arrays.asList(new String[] {
        "clazz", "core-ide", "core-ui", "editor", "form", "html", "image", "java", "projects", "properties",
        "text", "utilities", "autoload/classfile", "autoload/core-compiler", "autoload/core-deprecated",
        "autoload/core-execution", "autoload/core-output", "autoload/core-settings", "autoload/java-api",
        "autoload/java-src-model", "autoload/javahelp-api", "autoload/openide-compiler",
        "autoload/openide-debugger", "autoload/openide-deprecated", "autoload/openide-execution",
        "autoload/openide-io", "autoload/openidex", "autoload/terminalemulator", "eager/properties-syntax" }));
    static final String[] NOT_NEEDED = {
        "beans/", "docs/", "sources/", "tomcat406/", "modules/docs/", "modules/bin/" };

    /** Ends the program with a message */
    static class Stop extends Exception {
        Stop(String german, String english) {
            super(german + "\n" + english);
        }
    }

    public static void main(String[] args) {
        try {
            run(args);
        } catch (Stop e) {
            System.out.println(e.getMessage());
            System.exit(10);
        } catch (IOException e) {
            System.out.println("Fehler / Error: " + e);
            System.out.println("Ist das Laufwerk voll? Es braucht 65 MB, sp\u00e4ter 30 MB.");
            System.out.println("Is the drive full? It takes 65 MB, afterwards 30 MB.");
            System.exit(10);
        }
    }

    static void run(String[] args) throws IOException, Stop {
        String drawer = null, from = null;
        boolean all = false;
        for (int i = 1; i < args.length; i++) {
            if (args[i].equalsIgnoreCase("ALL")) all = true;
            else if (args[i].equalsIgnoreCase("FROM") && i + 1 < args.length) from = args[++i];
            else if (drawer == null && !args[i].equals("?")) drawer = args[i];
            else drawer = "?";
        }
        if (args.length == 0 || "?".equals(drawer))
            throw new Stop("Aufruf: Execute NetBeansHolen [<Schublade>] [ALL] [FROM <Datei>]",
                "Usage: Execute NetBeansHolen [<drawer>] [ALL] [FROM <file>]");
        if (drawer == null) drawer = args[0];

        File top = new File(drawer);
        File part = new File(top, PART);
        String[] there = top.list();
        if (there != null && there.length > 0 && !part.exists()) {
            if (new File(top, LAST).exists())
                throw new Stop("NetBeans ist schon in " + drawer + ". Zum Starten: Execute NetBeans",
                    "NetBeans is in " + drawer + " already. To start it: Execute NetBeans");
            throw new Stop("Die Schublade " + drawer + " ist nicht leer.", "The drawer " + drawer + " is not empty.");
        }
        System.out.println("NetBeans 3.5.1 -> " + drawer);
        if (!top.isDirectory() && !top.mkdirs())
            throw new Stop("Die Schublade " + drawer + " l\u00e4sst sich nicht anlegen.",
                "The drawer " + drawer + " cannot be made.");
        checkNames(top);

        File installer = part;
        if (from != null) {
            installer = new File(from);
            if (!installer.isFile()) throw new Stop(from + " fehlt.", from + " is missing.");
            // Marks the drawer as not complete
            new FileOutputStream(part, true).close();
        } else {
            download(part);
        }
        check(installer, from == null);
        int files = unpack(installer, top, all);
        if (!part.delete())
            System.out.println("Bitte l\u00f6schen / Please delete: " + part.getPath());
        System.out.println(files + " Dateien / files: " + drawer);
        System.out.println("Fertig. NetBeans starten mit: Execute NetBeans" + (drawer.equals(args[0]) ? "" : " " + drawer));
        System.out.println("Done. Start NetBeans with the same command.");
    }

    /** The normal FFS cuts names after 30 letters, NetBeans cannot start then */
    static void checkNames(File top) throws IOException, Stop {
        String name = "JAmiga-tests-long-file-names-on-this-drive.tmp";
        File f = new File(top, name);
        boolean good = false;
        try {
            new FileOutputStream(f).close();
            String[] names = top.list();
            for (int i = 0; names != null && i < names.length; i++) good |= names[i].equals(name);
        } catch (IOException e) {
            // Some file systems refuse them. Is it that, or can nothing be written?
            File small = new File(top, "test.tmp");
            new FileOutputStream(small).close();
            small.delete();
        }
        // With a cut name this finds the file, too
        f.delete();
        if (good) return;
        if (!new File(top, PART).exists()) top.delete();    // only if it is empty
        throw new Stop("Dieses Laufwerk kann keine Dateinamen mit mehr als 30 Buchstaben.\n"
            + "NetBeans braucht sie. Bitte ein Laufwerk mit SFS, PFS3 oder FFS mit langen\n"
            + "Namen nehmen, zum Beispiel\n"
            + "Execute NetBeansHolen DH1:NetBeans",
            "This drive has no file names with more than 30 letters. NetBeans\n"
            + "needs them. Please take a drive with SFS, PFS3 or FFS with long names, for\n"
            + "example\n"
            + "Execute NetBeansHolen DH1:NetBeans");
    }

    // --- 1. fetch ---

    static void download(File part) throws IOException, Stop {
        String address = System.getProperty("netbeans.url", ADDRESS);
        IOException error = null;
        // An interrupted download goes on where it stopped, here and with the
        // next start of the program
        for (int failures = 0; failures < 5;) {
            long have = part.length();
            if (have == SIZE) return;
            if (have > SIZE) {
                part.delete();
                have = 0;
            }
            if (error != null) {
                System.out.println("Neuer Versuch / Trying again: " + error);
                try {
                    Thread.sleep(3000);
                } catch (InterruptedException e) {
                    // then at once
                }
            }
            InputStream in;
            boolean append;
            HttpURLConnection c = (HttpURLConnection) new URL(address).openConnection();
            try {
                if (have > 0) c.setRequestProperty("Range", "bytes=" + have + "-");
                System.out.println("Verbinde / Connecting: " + new URL(address).getHost());
                int code = c.getResponseCode();
                append = code == 206;
                if (code != 200 && code != 206)
                    throw new IOException(code + " " + c.getResponseMessage() + ", " + c.getURL());
                String range = c.getHeaderField("Content-Range");
                if (append && (range == null || !range.startsWith("bytes " + have + "-")))
                    throw new IOException("Content-Range: " + range);
                String type = c.getContentType();
                if (type != null && type.startsWith("text/"))
                    throw new IOException(type + ", " + c.getURL());
                in = c.getInputStream();
            } catch (IOException e) {
                c.disconnect();
                error = e;
                failures++;
                continue;
            }
            // Errors of the drive end the program, those of the network do not
            OutputStream out = new FileOutputStream(part, append);
            long done = append ? have : 0, start = done;
            Progress progress = new Progress("Holen / Download", SIZE, done);
            error = null;
            try {
                byte[] buffer = new byte[32768];
                while (done <= SIZE) {
                    int n;
                    try {
                        n = in.read(buffer);
                        if (n < 0) {
                            if (done < SIZE) error = new EOFException(done + " Bytes");
                            break;
                        }
                    } catch (IOException e) {
                        error = e;
                        break;
                    }
                    out.write(buffer, 0, n);
                    done += n;
                    progress.show(done);
                }
            } finally {
                out.close();
                c.disconnect();
            }
            failures = done > start ? 1 : failures + 1;
        }
        if (part.length() == 0) {
            part.delete();
            part.getParentFile().delete();      // only if it is empty
        }
        throw new Stop("Das Herunterladen ging nicht: " + error + "\nL\u00e4uft der TCP/IP-Stack? "
            + "Derselbe Befehl macht sp\u00e4ter dort weiter,\nwo er aufgeh\u00f6rt hat.",
            "The download failed. Is the TCP/IP stack running? The same command goes on later\n"
            + "where it has stopped.");
    }

    // --- 2. check ---

    static void check(File installer, boolean fetched) throws IOException, Stop {
        boolean good = installer.length() == SIZE;
        if (good) {
            Sha1 digest = new Sha1();
            InputStream in = new FileInputStream(installer);
            byte[] buffer = new byte[32768];
            Progress progress = new Progress("Pr\u00fcfen / Check", SIZE, 0);
            long done = 0;
            // Whole blocks of 64 bytes, only the last piece may be shorter
            for (int n = 1; n > 0;) {
                int length = 0;
                while (length < buffer.length && (n = in.read(buffer, length, buffer.length - length)) > 0) length += n;
                digest.update(buffer, length);
                progress.show(done += length);
            }
            in.close();
            good = hex(digest.end(), 0).equals(SHA1);
        }
        if (good) return;
        // Going on with it would never help
        if (fetched) installer.delete();
        throw new Stop("Das ist nicht das Installationsprogramm von NetBeans 3.5.1\n(30522863 Bytes)."
            + (fetched ? " Es ist gel\u00f6scht, bitte noch einmal versuchen." : ""),
            "This is not the installer of NetBeans 3.5.1 (30522863 bytes)."
            + (fetched ? " It is deleted, please try again." : ""));
    }

    static String hex(byte[] b, int at) {
        int length = at == 0 && b.length == 20 ? 20 : 16;
        StringBuffer s = new StringBuffer(40);
        for (int i = at; i < at + length; i++) {
            s.append(Character.forDigit(b[i] >> 4 & 15, 16));
            s.append(Character.forDigit(b[i] & 15, 16));
        }
        return s.toString();
    }

    /**
     * SHA-1 of a file. java.security.MessageDigest of JAmiga takes every
     * byte alone, that would be minutes for 30 MB.
     */
    static class Sha1 {
        private final int[] h = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 };
        private final int[] w = new int[80];
        private long all;
        /** What is left of the last piece */
        private final byte[] rest = new byte[128];
        private int left;

        /** The length must be a multiple of 64, except for the last piece */
        void update(byte[] b, int length) {
            all += length;
            int at = 0;
            for (; at + 64 <= length; at += 64) block(b, at);
            left = length - at;
            System.arraycopy(b, at, rest, 0, left);
        }

        byte[] end() {
            int length = left < 56 ? 64 : 128;
            for (int i = left; i < length; i++) rest[i] = 0;
            rest[left] = (byte) 0x80;
            for (int i = 1; i <= 8; i++) rest[length - i] = (byte) (all * 8 >> 8 * (i - 1));
            for (int at = 0; at < length; at += 64) block(rest, at);
            byte[] sum = new byte[20];
            for (int i = 0; i < 20; i++) sum[i] = (byte) (h[i >> 2] >> 24 - 8 * (i & 3));
            return sum;
        }

        private void block(byte[] x, int at) {
            int[] w = this.w;
            for (int i = 0; i < 16; i++, at += 4)
                w[i] = x[at] << 24 | (x[at + 1] & 255) << 16 | (x[at + 2] & 255) << 8 | x[at + 3] & 255;
            for (int i = 16; i < 80; i++) {
                int t = w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16];
                w[i] = t << 1 | t >>> 31;
            }
            int a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], t;
            for (int i = 0; i < 20; i++) {
                t = (a << 5 | a >>> 27) + (d ^ b & (c ^ d)) + e + w[i] + 0x5a827999;
                e = d; d = c; c = b << 30 | b >>> 2; b = a; a = t;
            }
            for (int i = 20; i < 40; i++) {
                t = (a << 5 | a >>> 27) + (b ^ c ^ d) + e + w[i] + 0x6ed9eba1;
                e = d; d = c; c = b << 30 | b >>> 2; b = a; a = t;
            }
            for (int i = 40; i < 60; i++) {
                t = (a << 5 | a >>> 27) + (b & c | d & (b | c)) + e + w[i] + 0x8f1bbcdc;
                e = d; d = c; c = b << 30 | b >>> 2; b = a; a = t;
            }
            for (int i = 60; i < 80; i++) {
                t = (a << 5 | a >>> 27) + (b ^ c ^ d) + e + w[i] + 0xca62c1d6;
                e = d; d = c; c = b << 30 | b >>> 2; b = a; a = t;
            }
            h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
        }
    }

    // --- 3. unpack ---

    /** A file of NetBeans: where its content is in the installer */
    static class Item {
        String name;
        int size;
        Entry entry;
    }

    /** An entry of the ZIP archive */
    static class Entry {
        int offset, size;
    }

    static int unpack(File installer, File top, boolean all) throws IOException, Stop {
        RandomAccessFile file = new RandomAccessFile(installer, "r");
        try {
            HashMap contents = new HashMap(3000);   // MD5 -> Entry
            Entry index = directory(file, contents);
            if (index == null) throw new IOException("index");
            byte[] b = new byte[index.size];
            readFully(open(file, index), b, b.length);
            // The rest is compressed once more
            List items = items(inflate(b, 12), contents, all);
            long bytes = 0;
            for (int i = 0; i < items.size(); i++) bytes += ((Item) items.get(i)).size;
            Progress progress = new Progress("Auspacken / Unpack", bytes, 0);
            long done = 0;
            byte[] buffer = new byte[32768];
            for (int i = 0; i < items.size(); i++) {
                Item item = (Item) items.get(i);
                write(file, item, new File(top, item.name), buffer);
                progress.show(done += item.size);
            }
            return items.size();
        } finally {
            file.close();
        }
    }

    /** Reads the directory of the ZIP archive; returns the entry of the list of files */
    static Entry directory(RandomAccessFile file, HashMap contents) throws IOException {
        byte[] b = new byte[(int) (file.length() - ZIP_DIRECTORY)];
        file.seek(ZIP_DIRECTORY);
        file.readFully(b);
        Entry index = null;
        for (int at = 0, i = 0; i < ZIP_ENTRIES; i++) {
            int length = b[at + 28] & 255 | (b[at + 29] & 255) << 8;
            int more = (b[at + 30] & 255 | (b[at + 31] & 255) << 8) + (b[at + 32] & 255 | (b[at + 33] & 255) << 8);
            // <32 digits>/index and <32 digits>/md5/<MD5 of a file>
            boolean isIndex = length == 38 && b[at + 46 + 32] == '/' && b[at + 46 + 33] == 'i';
            if (isIndex || length == 69 && b[at + 46 + 36] == '/') {
                String name = new String(b, at + 46, length, "ISO-8859-1");
                Entry e = new Entry();
                e.size = little(b, at + 24);
                e.offset = ZIP_START + little(b, at + 42);
                if (name.endsWith("/index")) index = e;
                else if (name.startsWith("/md5/", 32)) contents.put(name.substring(37), e);
            }
            at += 46 + length + more;
        }
        return index;
    }

    static int little(byte[] b, int at) {
        return b[at] & 255 | (b[at + 1] & 255) << 8 | (b[at + 2] & 255) << 16 | (b[at + 3] & 255) << 24;
    }

    /** The content of an entry */
    static InputStream open(final RandomAccessFile file, Entry e) throws IOException {
        byte[] head = new byte[30];
        file.seek(e.offset);
        file.readFully(head);
        if (little(head, 0) != 0x04034b50) throw new IOException("ZIP: " + e.offset);
        file.seek(e.offset + 30 + (head[26] & 255 | (head[27] & 255) << 8) + (head[28] & 255 | (head[29] & 255) << 8));
        return new InflaterInputStream(new InputStream() {
            public int read() throws IOException {
                return file.read();
            }

            public int read(byte[] b, int offset, int length) throws IOException {
                return file.read(b, offset, length);
            }
        }, new Inflater(true), 16384);
    }

    static byte[] inflate(byte[] b, int offset) throws IOException {
        InputStream in = new InflaterInputStream(new ByteArrayInputStream(b, offset, b.length - offset));
        byte[] all = new byte[100000];
        int length = 0, n;
        while ((n = in.read(all, length, all.length - length)) > 0) length += n;
        byte[] exact = new byte[length];
        System.arraycopy(all, 0, exact, 0, length);
        return exact;
    }

    static void readFully(InputStream in, byte[] b, int length) throws IOException {
        for (int done = 0, n; done < length; done += n) {
            n = in.read(b, done, length - done);
            if (n < 0) throw new EOFException();
        }
    }

    /** The files to write. In the list: MD5 of the content, length and text of the name, ..., size */
    static List items(byte[] list, HashMap contents, boolean all) throws IOException {
        ArrayList found = new ArrayList();
        HashSet folders = new HashSet();
        for (int at = 0; at < list.length - 18;) {
            Entry e = (Entry) contents.get(hex(list, at));
            int length = (list[at + 16] & 255) << 8 | list[at + 17] & 255;
            if (e == null || length == 0 || length >= 250 || !isText(list, at + 18, length)) {
                at++;
                continue;
            }
            Item item = new Item();
            item.entry = e;
            item.name = new String(list, at + 18, length, "ISO-8859-1");
            at += 18 + length;
            item.size = (list[at + 8] & 255) << 24 | (list[at + 9] & 255) << 16 | (list[at + 10] & 255) << 8 | list[at + 11] & 255;
            found.add(item);
            for (int i = item.name.indexOf('/'); i >= 0; i = item.name.indexOf('/', i + 1))
                folders.add(item.name.substring(0, i));
        }
        ArrayList items = new ArrayList();
        Item last = null;
        for (int i = 0; i < found.size(); i++) {
            Item item = (Item) found.get(i);
            if (folders.contains(item.name) || !all && !isWanted(item.name)) continue;
            if (item.name.startsWith("/") || item.name.indexOf(':') >= 0 || ("/" + item.name + "/").indexOf("/../") >= 0)
                throw new IOException(item.name);
            if (item.name.equals(LAST)) last = item;
            else items.add(item);
        }
        if (last == null) throw new IOException(LAST);
        items.add(last);
        return items;
    }

    static boolean isText(byte[] b, int at, int length) {
        if (at + length + 12 > b.length) return false;
        for (int i = at; i < at + length; i++) if (b[i] < ' ' || b[i] > '~') return false;
        return true;
    }

    static boolean isWanted(String name) {
        for (int i = 0; i < NOT_NEEDED.length; i++) if (name.startsWith(NOT_NEEDED[i])) return false;
        if (name.startsWith("bin/")) return name.equals("bin/ide.cfg");
        if (!name.startsWith("modules/") || name.startsWith("modules/ext/") || name.startsWith("modules/autoload/ext/")
                || !name.endsWith(".jar"))
            return true;
        return MODULES.contains(name.substring(8, name.length() - 4));
    }

    static void write(RandomAccessFile file, Item item, File to, byte[] buffer) throws IOException {
        File folder = to.getParentFile();
        if (!folder.isDirectory() && !folder.mkdirs()) throw new IOException(folder.getPath());
        InputStream in = open(file, item.entry);
        // Most files are compressed twice, those that got no smaller are not
        if (item.entry.size != item.size) in = new InflaterInputStream(in, new Inflater(), 16384);
        OutputStream out = new FileOutputStream(to);
        int done = 0;
        try {
            int n;
            while ((n = in.read(buffer)) > 0) {
                out.write(buffer, 0, n);
                done += n;
            }
        } finally {
            out.close();
        }
        if (done != item.size) throw new IOException(item.name + ": " + done + " / " + item.size);
    }

    /** A line for each tenth */
    static class Progress {
        private final String what;
        private final long all, first, start = System.currentTimeMillis();
        private int shown;

        Progress(String what, long all, long first) {
            this.what = what;
            this.all = all;
            this.first = first;
            shown = (int) (first * 10 / all);
        }

        void show(long done) {
            int now = (int) (done * 10 / all);
            if (now <= shown) return;
            shown = now;
            long time = Math.max(1, System.currentTimeMillis() - start);
            System.out.println(what + ": " + now * 10 + " %, " + (done - first) / time + " KB/s");
        }
    }
}

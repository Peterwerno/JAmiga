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
            read(file, index, b);
            // The rest is compressed once more
            List items = items(inflate(b, 12), contents, all);
            long bytes = 0;
            int packed = 0, largest = 0;
            for (int i = 0; i < items.size(); i++) {
                Item item = (Item) items.get(i);
                bytes += item.size;
                packed = Math.max(packed, item.entry.size);
                largest = Math.max(largest, item.size);
            }
            // The same arrays for all files: no work for the garbage collection
            Inflate inflate = new Inflate(new byte[packed], new byte[largest]);
            Progress progress = new Progress("Auspacken / Unpack", bytes, 0);
            long done = 0;
            for (int i = 0; i < items.size(); i++) {
                Item item = (Item) items.get(i);
                write(file, item, new File(top, item.name), inflate);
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

    /**
     * Reads the content of an entry. The files are compressed already, so
     * the ZIP archive holds nearly all of them in stored blocks: these only
     * need to be read. The others go through the Inflater.
     */
    static void read(final RandomAccessFile file, Entry e, byte[] to) throws IOException {
        byte[] head = new byte[30];
        file.seek(e.offset);
        file.readFully(head);
        if (little(head, 0) != 0x04034b50) throw new IOException("ZIP: " + e.offset);
        int start = e.offset + 30 + (head[26] & 255 | (head[27] & 255) << 8) + (head[28] & 255 | (head[29] & 255) << 8);
        file.seek(start);
        for (int done = 0;;) {
            // A byte with the kind of the block, its length, the same inverted
            file.readFully(head, 0, 5);
            int length = head[1] & 255 | (head[2] & 255) << 8;
            if ((head[0] & 6) != 0 || (length ^ 0xffff) != (head[3] & 255 | (head[4] & 255) << 8)
                    || length > e.size - done)
                break;
            file.readFully(to, done, length);
            done += length;
            if ((head[0] & 1) == 0) continue;
            if (done == e.size) return;
            break;
        }
        file.seek(start);
        InputStream in = new InflaterInputStream(new InputStream() {
            public int read() throws IOException {
                return file.read();
            }

            public int read(byte[] b, int offset, int length) throws IOException {
                return file.read(b, offset, length);
            }
        }, new Inflater(true), 16384);
        for (int done = 0, n; done < e.size; done += n) {
            n = in.read(to, done, e.size - done);
            if (n < 0) throw new EOFException();
        }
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

    static void write(RandomAccessFile file, Item item, File to, Inflate inflate) throws IOException {
        File folder = to.getParentFile();
        if (!folder.isDirectory() && !folder.mkdirs()) throw new IOException(folder.getPath());
        read(file, item.entry, inflate.in);
        byte[] content = inflate.in;
        // Files that got no smaller are not compressed
        if (item.entry.size != item.size) {
            if (inflate.run(item.entry.size) != item.size) throw new IOException(item.name);
            content = inflate.out;
        }
        OutputStream out = new FileOutputStream(to);
        try {
            for (int done = 0, n; done < item.size; done += n) {
                n = Math.min(65536, item.size - done);
                out.write(content, done, n);
            }
        } finally {
            out.close();
        }
    }

    /**
     * Unpacks a whole file in memory (RFC 1950 and 1951), several times
     * faster on an Amiga than java.util.zip.Inflater, which takes it in
     * pieces and calls methods for each code. The checksum at the end is
     * not looked at: the installer had the right SHA-1.
     */
    static class Inflate {
        static final int FAST = 9;
        final byte[] in, out;
        private int at, bits, count, done;
        /** By the next FAST bits: symbol << 4 | length of its code, 0: a longer one */
        private final int[] literalFast = new int[1 << FAST], distanceFast = new int[1 << FAST];
        /** How many codes of each length, and their symbols in order */
        private final int[] literalCount = new int[16], distanceCount = new int[16];
        private final int[] literals = new int[288], distances = new int[288];
        private final int[] lengths = new int[320], next = new int[16];

        private static final int[] LENGTH = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59,
            67, 83, 99, 115, 131, 163, 195, 227, 258 };
        private static final int[] LENGTH_BITS = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3,
            4, 4, 4, 4, 5, 5, 5, 5, 0 };
        private static final int[] DISTANCE = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385,
            513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
        private static final int[] ORDER = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };

        Inflate(byte[] in, byte[] out) {
            this.in = in;
            this.out = out;
        }

        /** Unpacks what is in the array in; returns the length in out */
        int run(int length) throws IOException {
            if (length < 6 || (in[0] & 15) != 8 || ((in[0] & 255) << 8 | in[1] & 255) % 31 != 0 || (in[1] & 32) != 0)
                throw new IOException("zlib");
            at = 2;
            bits = count = done = 0;
            try {
                boolean last;
                do {
                    last = get(1) == 1;
                    int kind = get(2);
                    if (kind == 0) stored();
                    else if (kind == 3) throw new IOException("zlib");
                    else {
                        if (kind == 1) fixedCodes(); else readCodes();
                        while (!codes()) {
                            // goes on
                        }
                    }
                } while (!last);
            } catch (ArrayIndexOutOfBoundsException e) {
                throw new IOException("zlib: " + e);
            }
            return done;
        }

        private int get(int n) {
            while (count < n) {
                bits |= (in[at++] & 255) << count;
                count += 8;
            }
            int value = bits & (1 << n) - 1;
            bits >>>= n;
            count -= n;
            return value;
        }

        private void stored() {
            get(count & 7);
            int length = get(16);
            get(16);
            at -= count >> 3;
            bits = count = 0;
            System.arraycopy(in, at, out, done, length);
            at += length;
            done += length;
        }

        private void fixedCodes() {
            for (int i = 0; i < 288; i++) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            table(0, 288, literalFast, literalCount, literals);
            for (int i = 0; i < 30; i++) lengths[i] = 5;
            table(0, 30, distanceFast, distanceCount, distances);
        }

        private void readCodes() {
            int literal = get(5) + 257, distance = get(5) + 1, n = get(4) + 4;
            for (int i = 0; i < 19; i++) lengths[ORDER[i]] = i < n ? get(3) : 0;
            table(0, 19, literalFast, literalCount, literals);
            for (int i = 0; i < literal + distance;) {
                int symbol = symbol(literalFast, literalCount, literals);
                if (symbol < 16) {
                    lengths[i++] = symbol;
                    continue;
                }
                int value = symbol == 16 ? lengths[i - 1] : 0;
                int times = symbol == 16 ? 3 + get(2) : symbol == 17 ? 3 + get(3) : 11 + get(7);
                while (times-- > 0) lengths[i++] = value;
            }
            table(literal, distance, distanceFast, distanceCount, distances);
            table(0, literal, literalFast, literalCount, literals);
        }

        /** Makes the tables for the codes with lengths[from ...] */
        private void table(int from, int n, int[] fast, int[] counts, int[] symbols) {
            for (int i = 0; i < 16; i++) counts[i] = 0;
            for (int i = 0; i < n; i++) counts[lengths[from + i]]++;
            counts[0] = 0;
            next[1] = 0;
            for (int i = 1; i < 15; i++) next[i + 1] = next[i] + counts[i];
            for (int i = 0; i < n; i++) if (lengths[from + i] != 0) symbols[next[lengths[from + i]]++] = i;
            for (int i = 0; i < 1 << FAST; i++) fast[i] = 0;
            int code = 0, index = 0;
            for (int length = 1; length <= FAST; length++) {
                for (int i = counts[length]; i > 0; i--, code++, index++) {
                    // The bits of a code come in the other direction
                    int turned = 0;
                    for (int j = 0; j < length; j++) turned |= (code >> j & 1) << length - 1 - j;
                    int entry = symbols[index] << 4 | length;
                    for (; turned < 1 << FAST; turned += 1 << length) fast[turned] = entry;
                }
                code <<= 1;
            }
        }

        private int symbol(int[] fast, int[] counts, int[] symbols) {
            while (count < 15) {
                // A few zeros after the end do no harm
                bits |= (at < in.length ? in[at] & 255 : 0) << count;
                at++;
                count += 8;
            }
            int entry = fast[bits & (1 << FAST) - 1];
            if (entry == 0) entry = slow(bits, counts, symbols);
            bits >>>= entry & 15;
            count -= entry & 15;
            return entry >> 4;
        }

        /** Codes with more than FAST bits */
        private static int slow(int bits, int[] counts, int[] symbols) {
            int code = 0, first = 0, index = 0;
            for (int length = 1; length < 16; length++) {
                code |= bits & 1;
                bits >>>= 1;
                int n = counts[length];
                if (code - n < first) return symbols[index + code - first] << 4 | length;
                index += n;
                first = first + n << 1;
                code <<= 1;
            }
            throw new ArrayIndexOutOfBoundsException("code");
        }

        /**
         * The inner loop, for up to 32 KB of the output, so that it is called
         * often enough to be translated early. Returns true at the end of the
         * block.
         */
        private boolean codes() {
            final byte[] in = this.in, out = this.out;
            final int[] literalFast = this.literalFast, distanceFast = this.distanceFast;
            int at = this.at, bits = this.bits, count = this.count, done = this.done;
            int stop = done + 32768;
            boolean end = false;
            while (done < stop) {
                while (count < 15) {
                    bits |= (at < in.length ? in[at] & 255 : 0) << count;
                    at++;
                    count += 8;
                }
                int entry = literalFast[bits & (1 << FAST) - 1];
                if (entry == 0) entry = slow(bits, literalCount, literals);
                bits >>>= entry & 15;
                count -= entry & 15;
                int symbol = entry >> 4;
                if (symbol < 256) {
                    out[done++] = (byte) symbol;
                    continue;
                }
                if (symbol == 256) {
                    end = true;
                    break;
                }
                int length = LENGTH[symbol - 257], more = LENGTH_BITS[symbol - 257];
                // Up to 5 bits and a code of 15
                while (count < 20) {
                    bits |= (at < in.length ? in[at] & 255 : 0) << count;
                    at++;
                    count += 8;
                }
                length += bits & (1 << more) - 1;
                bits >>>= more;
                count -= more;
                entry = distanceFast[bits & (1 << FAST) - 1];
                if (entry == 0) entry = slow(bits, distanceCount, distances);
                bits >>>= entry & 15;
                count -= entry & 15;
                symbol = entry >> 4;
                int distance = DISTANCE[symbol];
                if (symbol > 3) {
                    more = (symbol >> 1) - 1;
                    while (count < more) {
                        bits |= (at < in.length ? in[at] & 255 : 0) << count;
                        at++;
                        count += 8;
                    }
                    distance += bits & (1 << more) - 1;
                    bits >>>= more;
                    count -= more;
                }
                int from = done - distance;
                if (length > 15 && distance >= length) {
                    System.arraycopy(out, from, out, done, length);
                    done += length;
                } else {
                    for (int to = done + length; done < to;) out[done++] = out[from++];
                }
            }
            this.at = at;
            this.bits = bits;
            this.count = count;
            this.done = done;
            return end;
        }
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

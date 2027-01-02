// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).

import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.HexFormat;
import java.util.List;
import java.util.zip.Inflater;

/**
 * Fetches NetBeans 29 into the drawer where start.jar is. The ZIP file of
 * Apache has 492 MB. parts.txt (tools/netbeans29.py) says which pieces of it
 * a Java project needs, these are 54 MB, and the server sends single pieces.
 *   java -cp start.jar Holen [FROM netbeans-29-bin.zip]
 */
public class Holen {
    static final String ADDRESS = System.getProperty("netbeans.url",
        "https://archive.apache.org/dist/netbeans/netbeans/29/netbeans-29-bin.zip");
    /** How many pieces are done */
    static final String STATE = "Holen.state";
    static final int TRIES = 5;

    record Entry(int start, int packed, int size, int method, String name) {
        File file(File home) { return new File(new File(home, "netbeans"), name); }
    }
    record Piece(long start, int length, String sha256, List<Entry> entries) {}

    /** An end with a message, German and English */
    static class Stop extends Exception {
        Stop(String german, String english) { super(german + "\n" + english); }
    }

    public static void main(String[] args) {
        try {
            if(args.length != 0 && !(args.length == 2 && args[0].equalsIgnoreCase("FROM")))
                throw new Stop("Aufruf: Execute NetBeansHolen [FROM <ZIP-Datei>]", "Usage: Execute NetBeansHolen [FROM <ZIP file>]");
            fetch(Start.home(), args.length == 0 ? null : new File(args[1]));
        }
        catch(Stop e) {
            System.out.println(e.getMessage());
            System.exit(10);
        }
        catch(IOException e) {
            System.out.println(e);
            System.out.println("Ist das Laufwerk voll? Es braucht 160 MB. Derselbe Befehl macht hier weiter.");
            System.out.println("Is the drive full? It takes 160 MB. The same command goes on from here.");
            System.exit(10);
        }
    }

    static void fetch(File home, File zip) throws IOException, Stop {
        List<Piece> pieces = new ArrayList<>();
        File state = new File(home, STATE);
        int done = 0;
        long all = 0, had = 0;

        boolean more = new File(home, "netbeans/platform").exists() && !state.exists();
        try(BufferedReader in = new BufferedReader(new InputStreamReader(Holen.class.getResourceAsStream("parts.txt"), StandardCharsets.US_ASCII))) {
            for(String line; (line = in.readLine()) != null; ) {
                String[] w = line.split(" ", 5);
                if(line.startsWith("=")) pieces.add(new Piece(Long.parseLong(w[0].substring(1)), Integer.parseInt(w[1]), w[2], new ArrayList<>()));
                else pieces.get(pieces.size() - 1).entries.add(new Entry(Integer.parseInt(w[0]), Integer.parseInt(w[1]), Integer.parseInt(w[2]), Integer.parseInt(w[3]), w[4]));
            }
        }
        if(more) {	// A newer JAmiga may want parts that the older one has not fetched
            pieces.removeIf(p -> p.entries.stream().allMatch(e -> e.file(home).exists()));
            if(pieces.isEmpty())
                throw new Stop("NetBeans ist schon da. Zum Starten: Execute Start", "NetBeans is here already. To start it: Execute Start");
        }
        checkNames(home);
        if(state.exists()) {
            try {
                done = Integer.parseInt(Files.readString(state.toPath()).trim());
            }
            catch(NumberFormatException e) {
                // (from the beginning)
            }
        }
        for(Piece p : pieces) all += p.length;
        for(int i = 0; i < done && i < pieces.size(); i++) had += pieces.get(i).length;
        System.out.println(zip == null ? "NetBeans 29 <- " + ADDRESS : "NetBeans 29 <- " + zip);
        for(; done < pieces.size(); done++) {
            if(!more) write(state, done + "\n");
            System.out.print("\r" + had * 10 / 1000000 / 10.0 + " / " + all * 10 / 1000000 / 10.0 + " MB  ");
            System.out.flush();
            Piece p = pieces.get(done);
            unpack(home, p, zip == null ? load(p) : read(zip, p), more);
            had += p.length;
        }
        if(!more) write(state, done + "\n");
        System.out.println("\rAnt und NetBeans lernen die Pfade des Amiga ... / learn the paths of the Amiga ...");
        Paths.change(new File(home, "netbeans"));
        for(int i = 0; state.exists() && !state.delete() && i < 20; i++) pause(250);
        if(more) {	// NetBeans looks for new modules when the date of this file changes
            File[] clusters = new File(home, "netbeans").listFiles();
            if(clusters != null) for(File c : clusters) new File(c, ".lastModified").setLastModified(System.currentTimeMillis());
        }
        System.out.println("Fertig. Zum Starten: Execute Start");
        System.out.println("Done. To start it: Execute Start");
    }

    private static void pause(int millis) {
        try {
            Thread.sleep(millis);
        }
        catch(InterruptedException e) {
            // (then it goes on at once)
        }
    }

    /** Tries again for a while: Ambient reads the files of a drawer whose window is open */
    private static void write(File file, String text) throws IOException {
        for(int i = 0; ; i++) {
            try {
                Files.writeString(file.toPath(), text);
                return;
            }
            catch(IOException e) {
                if(i >= 40) throw e;
                pause(250);
            }
        }
    }

    /** The normal FFS cuts names after 30 letters, NetBeans cannot start then */
    static void checkNames(File home) throws IOException, Stop {
        String name = "JAmiga-tests-long-file-names-on-this-drive.tmp";
        File file = new File(home, name);
        boolean good = false;

        try {
            new FileOutputStream(file).close();
            String[] names = home.list();
            if(names != null) for(String n : names) good |= n.equals(name);
        }
        catch(IOException e) {
            // Some file systems refuse them. Is it that, or can nothing be written?
            File small = new File(home, "test.tmp");
            new FileOutputStream(small).close();
            small.delete();
        }
        file.delete();	// (finds it with a cut name, too)
        if(!good) throw new Stop("Dieses Laufwerk kann keine Dateinamen mit mehr als 30 Buchstaben, und\nNetBeans braucht sie. Bitte die Schublade NetBeans-29 auf ein Laufwerk mit\nSFS, PFS3 oder FFS mit langen Namen legen, neben JAmiga-17.",
            "This drive has no file names with more than 30 letters, and NetBeans needs\nthem. Please put the drawer NetBeans-29 on a drive with SFS, PFS3 or FFS\nwith long names, beside JAmiga-17.");
    }

    static byte[] read(File zip, Piece p) throws IOException, Stop {
        byte[] data = new byte[p.length];

        if(!zip.isFile()) throw new Stop(zip + " fehlt.", zip + " is missing.");
        try(RandomAccessFile in = new RandomAccessFile(zip, "r")) {
            if(in.length() >= p.start + p.length) {
                in.seek(p.start);
                in.readFully(data);
            }
        }
        if(!good(data, p)) throw new Stop(zip + " ist nicht netbeans-29-bin.zip.", zip + " is not netbeans-29-bin.zip.");
        return data;
    }

    static boolean good(byte[] data, Piece p) {
        try {
            return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(data)).equals(p.sha256);
        }
        catch(java.security.NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }

    static byte[] load(Piece p) throws Stop {
        String problem = null;

        for(int i = 0; i < TRIES; i++) {
            try {
                if(i > 0) Thread.sleep(3000L * i);
                HttpURLConnection c = (HttpURLConnection)new URL(ADDRESS).openConnection();
                c.setConnectTimeout(60000);
                c.setReadTimeout(60000);
                c.setRequestProperty("Range", "bytes=" + p.start + "-" + (p.start + p.length - 1));
                int code = c.getResponseCode();
                if(code != 206) {
                    problem = ADDRESS + ": " + code;
                    c.disconnect();
                    continue;
                }
                byte[] data;
                try(InputStream in = c.getInputStream()) {
                    data = in.readNBytes(p.length);
                    in.read();	// (the end, so that the connection can be used again)
                }
                if(data.length == p.length && good(data, p)) return data;
                problem = data.length + " bytes, wrong contents";
            }
            catch(IOException e) {
                problem = e.toString();
            }
            catch(InterruptedException e) {
                break;
            }
        }
        throw new Stop("\n" + problem + "\nDas Herunterladen geht nicht. Derselbe Befehl macht hier weiter.",
            "The download does not work. The same command goes on from here.");
    }

    private static void write(File file, byte[] data, int start, int size) throws IOException {
        try(OutputStream to = new FileOutputStream(file)) {
            to.write(data, start, size);
        }
    }

    /** @param more only the files that are not there */
    static void unpack(File home, Piece p, byte[] data, boolean more) throws IOException, Stop {
        Inflater inflater = new Inflater(true);

        for(Entry e : p.entries) {
            File file = e.file(home);
            if(more && file.exists()) continue;
            byte[] out = data;
            int start = e.start;

            if(e.method != 0) {
                out = new byte[e.size];
                start = 0;
                inflater.reset();
                inflater.setInput(data, e.start, e.packed);
                try {
                    for(int n, at = 0; at < e.size; at += n) {
                        n = inflater.inflate(out, at, e.size - at);
                        if(n <= 0) throw new IOException(e.name + ": too short");
                    }
                }
                catch(java.util.zip.DataFormatException x) {
                    throw new IOException(e.name + ": " + x.getMessage());
                }
            }
            file.getParentFile().mkdirs();
            try {
                write(file, out, start, e.size);
            }
            catch(IOException x) {	// (once more, for the same reason)
                file.delete();
                pause(1000);
                try {
                    write(file, out, start, e.size);
                }
                catch(IOException y) {
                    file.delete();
                    throw y;
                }
            }
        }
        inflater.end();
    }
}

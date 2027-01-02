import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;

/**
 * Opens files again whose streams were forgotten, not closed (as jEdit does).
 * On the Amiga they are in use until the garbage collector has found them.
 */
public class LeakTest {
    static final File FILE = new File("leak.txt");

    static void write(String text) throws IOException {
        new FileOutputStream(FILE).write(text.getBytes(StandardCharsets.ISO_8859_1));
    }

    static String read() throws IOException {
        byte[] b = new byte[100];
        int n = new FileInputStream(FILE).read(b);
        return n < 0 ? "" : new String(b, 0, n, StandardCharsets.ISO_8859_1);
    }

    static void channel(String text) throws IOException {
        Files.newByteChannel(FILE.toPath(), StandardOpenOption.CREATE, StandardOpenOption.TRUNCATE_EXISTING, StandardOpenOption.WRITE)
            .write(java.nio.ByteBuffer.wrap(text.getBytes(StandardCharsets.ISO_8859_1)));
    }

    public static void main(String[] args) throws Exception {
        for(int i = 0; i < 3; i++) {
            write("stream " + i);
            System.out.println(read());
            System.out.println(read());
            channel("channel " + i);
            System.out.println(read());
        }
        // From several blocks of a disk to one (the FFS of AROS: xdfscan afterwards)
        write("long ".repeat(500));
        read();
        write("short");
        System.out.println(read());
        // Two that are used: what is left of the first is behind the end then
        write("longer than the next");
        FileInputStream first = new FileInputStream(FILE);
        System.out.println(first.read(new byte[10]));
        write("new");
        System.out.println(first.read() + " " + read());
        first.close();
        FILE.deleteOnExit();
    }
}

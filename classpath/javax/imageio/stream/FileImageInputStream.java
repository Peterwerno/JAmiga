/*
 * FileImageInputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.RandomAccessFile;

/** Reads a picture from a file */
public class FileImageInputStream extends ImageInputStreamImpl {
    private RandomAccessFile file;

    /**
     * A part of the file: programs read byte by byte, and each call of
     * AmigaDOS takes its time. Null when somebody else has the file, too.
     */
    private byte[] buffer;
    private long start;
    private int filled;

    public FileImageInputStream(File f) throws FileNotFoundException, IOException {
        if(f == null) throw new IllegalArgumentException("f == null!");
        file = new RandomAccessFile(f, "r");
        buffer = new byte[2048];
    }

    public FileImageInputStream(RandomAccessFile raf) {
        if(raf == null) throw new IllegalArgumentException("raf == null!");
        file = raf;
    }

    /** Fills the buffer from the present position on; false: end of the file */
    private boolean fill() throws IOException {
        filled = 0;
        start = streamPos;
        file.seek(start);
        int n = file.read(buffer, 0, buffer.length);
        if(n > 0) filled = n;
        return n > 0;
    }

    private int buffered() {
        long i = streamPos - start;
        return i >= 0 && i < filled ? (int)i : -1;
    }

    public int read() throws IOException {
        checkClosed();
        bitOffset = 0;
        int c;
        if(buffer == null) c = file.read();
        else {
            int i = buffered();
            if(i < 0 && fill()) i = 0;
            c = i < 0 ? -1 : buffer[i] & 255;
        }
        if(c >= 0) streamPos++;
        return c;
    }

    public int read(byte[] b, int off, int len) throws IOException {
        checkClosed();
        check(b.length, off, len);
        bitOffset = 0;
        if(len == 0) return 0;
        if(buffer == null) {
            int n = file.read(b, off, len);
            if(n > 0) streamPos += n;
            return n;
        }
        // As many as there are: programs expect that of a file
        int done = 0;
        while(done < len) {
            int i = buffered(), n;
            if(i < 0 && len - done < buffer.length) {
                if(!fill()) break;
                i = 0;
            }
            if(i >= 0) System.arraycopy(buffer, i, b, off + done, n = Math.min(len - done, filled - i));
            else {
                file.seek(streamPos);
                n = file.read(b, off + done, len - done);
                if(n <= 0) break;
            }
            done += n;
            streamPos += n;
        }
        return done > 0 ? done : -1;
    }

    /** -1 when it is not known */
    public long length() {
        try {
            checkClosed();
            return file.length();
        }
        catch(IOException e) {
            return -1;
        }
    }

    public void seek(long pos) throws IOException {
        super.seek(pos);
        if(buffer == null) {
            file.seek(pos);
            streamPos = file.getFilePointer();
        }
    }

    public void close() throws IOException {
        super.close();
        file.close();
        file = null;
        buffer = null;
    }
}

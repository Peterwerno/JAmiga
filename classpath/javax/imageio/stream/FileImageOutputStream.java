/*
 * FileImageOutputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.File;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.RandomAccessFile;

/** Writes a picture to a file; what is in the file already stays until something is written over it */
public class FileImageOutputStream extends ImageOutputStreamImpl {
    private RandomAccessFile file;

    public FileImageOutputStream(File f) throws FileNotFoundException, IOException {
        if(f == null) throw new IllegalArgumentException("f == null!");
        file = new RandomAccessFile(f, "rw");
    }

    public FileImageOutputStream(RandomAccessFile raf) {
        if(raf == null) throw new IllegalArgumentException("raf == null!");
        file = raf;
    }

    public int read() throws IOException {
        checkClosed();
        bitOffset = 0;
        int c = file.read();
        if(c >= 0) streamPos++;
        return c;
    }

    public int read(byte[] b, int off, int len) throws IOException {
        checkClosed();
        bitOffset = 0;
        int n = file.read(b, off, len);
        if(n > 0) streamPos += n;
        return n;
    }

    public void write(int b) throws IOException {
        flushBits();
        file.write(b);
        streamPos++;
    }

    public void write(byte[] b, int off, int len) throws IOException {
        flushBits();
        file.write(b, off, len);
        streamPos += len;
    }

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
        file.seek(pos);
        streamPos = file.getFilePointer();
    }

    public void close() throws IOException {
        super.close();
        file.close();
        file = null;
    }
}

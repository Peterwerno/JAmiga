/*
 * FileCacheImageOutputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.File;
import java.io.IOException;
import java.io.OutputStream;
import java.io.RandomAccessFile;

/** Keeps in a file what is written, until flush() or close() pass it on */
public class FileCacheImageOutputStream extends ImageOutputStreamImpl {
    private OutputStream stream;
    private File name;
    private RandomAccessFile cache;

    /** @param cacheDir (File) null: the usual drawer for temporary files */
    public FileCacheImageOutputStream(OutputStream stream, File cacheDir) throws IOException {
        if(stream == null) throw new IllegalArgumentException("stream == null!");
        if(cacheDir != null && !cacheDir.isDirectory()) throw new IllegalArgumentException("Not a directory!");
        this.stream = stream;
        name = File.createTempFile("imageio", ".tmp", cacheDir);
        cache = new RandomAccessFile(name, "rw");
    }

    public int read() throws IOException {
        checkClosed();
        bitOffset = 0;
        int c = cache.read();
        if(c >= 0) streamPos++;
        return c;
    }

    public int read(byte[] b, int off, int len) throws IOException {
        checkClosed();
        bitOffset = 0;
        int n = cache.read(b, off, len);
        if(n > 0) streamPos += n;
        return n;
    }

    public void write(int b) throws IOException {
        flushBits();
        cache.write(b);
        streamPos++;
    }

    public void write(byte[] b, int off, int len) throws IOException {
        flushBits();
        cache.write(b, off, len);
        streamPos += len;
    }

    public long length() {
        try {
            checkClosed();
            return cache.length();
        }
        catch(IOException e) {
            return -1;
        }
    }

    public void seek(long pos) throws IOException {
        super.seek(pos);
        cache.seek(pos);
        streamPos = cache.getFilePointer();
    }

    public boolean isCached() {
        return true;
    }

    public boolean isCachedFile() {
        return true;
    }

    public boolean isCachedMemory() {
        return false;
    }

    public void flushBefore(long pos) throws IOException {
        long from = flushedPos;
        super.flushBefore(pos);
        byte[] b = new byte[4096];
        cache.seek(from);
        while(from < pos) {
            int n = cache.read(b, 0, (int)Math.min(b.length, pos - from));
            if(n < 0) break;
            stream.write(b, 0, n);
            from += n;
        }
        stream.flush();
        cache.seek(streamPos);
    }

    /** The OutputStream gets the rest and stays open */
    public void close() throws IOException {
        long length = Math.max(length(), flushedPos);
        seek(length);
        flushBefore(length);
        super.close();
        cache.close();
        name.delete();
        cache = null;
        stream = null;
    }
}

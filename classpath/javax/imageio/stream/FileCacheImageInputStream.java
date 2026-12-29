/*
 * FileCacheImageInputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;

/** Reads from an InputStream and keeps in a file what came from it */
public class FileCacheImageInputStream extends ImageInputStreamImpl {
    private InputStream stream;
    private File name;
    private RandomAccessFile cache;
    private long length;
    private boolean end;

    /** @param cacheDir (File) null: the usual drawer for temporary files */
    public FileCacheImageInputStream(InputStream stream, File cacheDir) throws IOException {
        if(stream == null) throw new IllegalArgumentException("stream == null!");
        if(cacheDir != null && !cacheDir.isDirectory()) throw new IllegalArgumentException("Not a directory!");
        this.stream = stream;
        name = File.createTempFile("imageio", ".tmp", cacheDir);
        cache = new RandomAccessFile(name, "rw");
    }

    /** Reads until there are so many bytes */
    private void load(long wanted) throws IOException {
        if(length >= wanted || end) return;
        byte[] b = new byte[4096];
        cache.seek(length);
        while(length < wanted && !end) {
            int n = stream.read(b, 0, b.length);
            if(n < 0) end = true;
            else {
                cache.write(b, 0, n);
                length += n;
            }
        }
    }

    public int read() throws IOException {
        checkClosed();
        bitOffset = 0;
        load(streamPos + 1);
        if(streamPos >= length) return -1;
        cache.seek(streamPos++);
        return cache.read();
    }

    public int read(byte[] b, int off, int len) throws IOException {
        checkClosed();
        check(b.length, off, len);
        bitOffset = 0;
        if(len == 0) return 0;
        load(streamPos + len);
        if(streamPos >= length) return -1;
        cache.seek(streamPos);
        int n = cache.read(b, off, (int)Math.min(len, length - streamPos));
        if(n > 0) streamPos += n;
        return n;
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

    /** The InputStream stays open */
    public void close() throws IOException {
        super.close();
        cache.close();
        name.delete();
        cache = null;
        stream = null;
    }
}

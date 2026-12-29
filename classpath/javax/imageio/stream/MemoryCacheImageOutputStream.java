/*
 * MemoryCacheImageOutputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.IOException;
import java.io.OutputStream;

/** Keeps in memory what is written, until flush() or close() pass it on */
public class MemoryCacheImageOutputStream extends ImageOutputStreamImpl {
    private OutputStream stream;
    private Cache cache = new Cache();

    public MemoryCacheImageOutputStream(OutputStream stream) {
        if(stream == null) throw new IllegalArgumentException("stream == null!");
        this.stream = stream;
    }

    public int read() throws IOException {
        checkClosed();
        bitOffset = 0;
        int c = cache.read(streamPos);
        if(c >= 0) streamPos++;
        return c;
    }

    public int read(byte[] b, int off, int len) throws IOException {
        checkClosed();
        check(b.length, off, len);
        bitOffset = 0;
        if(len == 0) return 0;
        int n = cache.read(b, off, len, streamPos);
        if(n > 0) streamPos += n;
        return n;
    }

    public void write(int b) throws IOException {
        flushBits();
        cache.write(b, streamPos++);
    }

    public void write(byte[] b, int off, int len) throws IOException {
        flushBits();
        check(b.length, off, len);
        cache.write(b, off, len, streamPos);
        streamPos += len;
    }

    public long length() {
        return cache == null ? -1 : cache.length();
    }

    public boolean isCached() {
        return true;
    }

    public boolean isCachedFile() {
        return false;
    }

    public boolean isCachedMemory() {
        return true;
    }

    public void flushBefore(long pos) throws IOException {
        long from = flushedPos;
        super.flushBefore(pos);
        cache.copy(stream, from, Math.min(pos, cache.length()));
        cache.drop(pos);
        stream.flush();
    }

    /** The OutputStream gets the rest and stays open */
    public void close() throws IOException {
        long length = Math.max(cache == null ? 0 : cache.length(), flushedPos);
        seek(length);
        flushBefore(length);
        super.close();
        cache = null;
        stream = null;
    }
}

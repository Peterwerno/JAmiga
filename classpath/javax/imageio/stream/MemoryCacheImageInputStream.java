/*
 * MemoryCacheImageInputStream.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.IOException;
import java.io.InputStream;

/** Reads from an InputStream and keeps in memory what came from it */
public class MemoryCacheImageInputStream extends ImageInputStreamImpl {
    private InputStream stream;
    private Cache cache = new Cache();

    public MemoryCacheImageInputStream(InputStream stream) {
        if(stream == null) throw new IllegalArgumentException("stream == null!");
        this.stream = stream;
    }

    public int read() throws IOException {
        checkClosed();
        bitOffset = 0;
        if(cache.load(stream, streamPos + 1) <= streamPos) return -1;
        return cache.read(streamPos++);
    }

    public int read(byte[] b, int off, int len) throws IOException {
        checkClosed();
        check(b.length, off, len);
        bitOffset = 0;
        if(len == 0) return 0;
        cache.load(stream, streamPos + len);
        int n = cache.read(b, off, len, streamPos);
        if(n > 0) streamPos += n;
        return n;
    }

    public void flushBefore(long pos) throws IOException {
        super.flushBefore(pos);
        cache.drop(pos);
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

    /** The InputStream stays open */
    public void close() throws IOException {
        super.close();
        cache = null;
        stream = null;
    }
}

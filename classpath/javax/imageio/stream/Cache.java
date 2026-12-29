/*
 * Cache.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;

/** The bytes of a stream in memory, in blocks; those at the start can go */
class Cache {
    private static final int SIZE = 4096;

    private final ArrayList blocks = new ArrayList();
    /** The number of the first block that is still there */
    private long first;
    private long length;
    private boolean end;

    long length() {
        return length;
    }

    private byte[] block(long pos) {
        int i = (int)(pos / SIZE - first);
        while(blocks.size() <= i) blocks.add(new byte[SIZE]);
        return (byte[])blocks.get(i);
    }

    /** Reads until there are so many bytes; returns how many there are */
    long load(InputStream in, long wanted) throws IOException {
        while(length < wanted && !end) {
            int at = (int)(length % SIZE);
            int n = in.read(block(length), at, SIZE - at);
            if(n < 0) end = true;
            else length += n;
        }
        return length;
    }

    int read(long pos) {
        return pos < length ? block(pos)[(int)(pos % SIZE)] & 255 : -1;
    }

    /** Copies what is there, -1: nothing */
    int read(byte[] b, int off, int len, long pos) {
        if(pos >= length) return -1;
        len = (int)Math.min(len, length - pos);
        for(int n = len; n > 0;) {
            int at = (int)(pos % SIZE), k = Math.min(n, SIZE - at);
            System.arraycopy(block(pos), at, b, off, k);
            pos += k;
            off += k;
            n -= k;
        }
        return len;
    }

    void write(int b, long pos) {
        block(pos)[(int)(pos % SIZE)] = (byte)b;
        if(pos >= length) length = pos + 1;
    }

    void write(byte[] b, int off, int len, long pos) {
        while(len > 0) {
            int at = (int)(pos % SIZE), k = Math.min(len, SIZE - at);
            System.arraycopy(b, off, block(pos), at, k);
            pos += k;
            off += k;
            len -= k;
        }
        if(pos > length) length = pos;
    }

    void copy(OutputStream out, long pos, long end) throws IOException {
        while(pos < end) {
            int at = (int)(pos % SIZE), k = (int)Math.min(end - pos, SIZE - at);
            out.write(block(pos), at, k);
            pos += k;
        }
    }

    /** What is before this position is not needed any more */
    void drop(long pos) {
        while(first < pos / SIZE) {
            if(!blocks.isEmpty()) blocks.remove(0);
            first++;
        }
    }
}

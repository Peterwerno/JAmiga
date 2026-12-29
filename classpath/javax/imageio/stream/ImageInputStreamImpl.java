/*
 * ImageInputStreamImpl.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.DataInputStream;
import java.io.EOFException;
import java.io.IOException;
import java.nio.ByteOrder;
import java.util.ArrayList;
import javax.imageio.IIOException;

/** What all input streams for pictures have in common: numbers, bits and marks */
public abstract class ImageInputStreamImpl implements ImageInputStream {
    /** The marks: position and bit, one after the other */
    private final ArrayList marks = new ArrayList();
    private boolean closed;
    final byte[] number = new byte[8];

    protected ByteOrder byteOrder = ByteOrder.BIG_ENDIAN;
    protected long streamPos;
    protected int bitOffset;
    protected long flushedPos;

    public ImageInputStreamImpl() {}

    protected final void checkClosed() throws IOException {
        if(closed) throw new IOException("closed");
    }

    public void setByteOrder(ByteOrder order) {
        byteOrder = order;
    }

    public ByteOrder getByteOrder() {
        return byteOrder;
    }

    public abstract int read() throws IOException;

    public abstract int read(byte[] b, int off, int len) throws IOException;

    public int read(byte[] b) throws IOException {
        return read(b, 0, b.length);
    }

    public void readBytes(IIOByteBuffer buf, int len) throws IOException {
        if(len < 0) throw new IndexOutOfBoundsException("len < 0!");
        if(buf == null) throw new NullPointerException("buf == null!");
        byte[] data = new byte[len];
        len = read(data, 0, len);
        buf.setData(data);
        buf.setOffset(0);
        buf.setLength(len);
    }

    /* ----- numbers ----- */

    /** Reads n bytes into "number", the last byte of the number first */
    private void bytes(int n) throws IOException {
        readFully(number, 0, n);
        if(byteOrder != ByteOrder.LITTLE_ENDIAN) return;
        for(int i = 0, k = n - 1; i < k; i++, k--) {
            byte b = number[i];
            number[i] = number[k];
            number[k] = b;
        }
    }

    public boolean readBoolean() throws IOException {
        return readByte() != 0;
    }

    public byte readByte() throws IOException {
        int c = read();
        if(c < 0) throw new EOFException();
        return (byte)c;
    }

    public int readUnsignedByte() throws IOException {
        return readByte() & 255;
    }

    public short readShort() throws IOException {
        bytes(2);
        return (short)(number[0] << 8 | number[1] & 255);
    }

    public int readUnsignedShort() throws IOException {
        return readShort() & 0xFFFF;
    }

    public char readChar() throws IOException {
        return (char)readShort();
    }

    public int readInt() throws IOException {
        bytes(4);
        return integer(0);
    }

    private int integer(int i) {
        return number[i] << 24 | (number[i + 1] & 255) << 16 | (number[i + 2] & 255) << 8 | number[i + 3] & 255;
    }

    public long readUnsignedInt() throws IOException {
        return readInt() & 0xFFFFFFFFL;
    }

    public long readLong() throws IOException {
        bytes(8);
        return (long)integer(0) << 32 | integer(4) & 0xFFFFFFFFL;
    }

    public float readFloat() throws IOException {
        return Float.intBitsToFloat(readInt());
    }

    public double readDouble() throws IOException {
        return Double.longBitsToDouble(readLong());
    }

    public String readLine() throws IOException {
        StringBuffer s = new StringBuffer();
        int c;
        while((c = read()) >= 0) {
            if(c == '\n') return s.toString();
            if(c == '\r') {
                long pos = getStreamPosition();
                if(read() != '\n') seek(pos);
                return s.toString();
            }
            s.append((char)c);
        }
        return s.length() == 0 ? null : s.toString();
    }

    public String readUTF() throws IOException {
        bitOffset = 0;
        ByteOrder old = getByteOrder();
        setByteOrder(ByteOrder.BIG_ENDIAN);
        try {
            return DataInputStream.readUTF(this);
        }
        finally {
            setByteOrder(old);
        }
    }

    /* ----- arrays ----- */

    public void readFully(byte[] b, int off, int len) throws IOException {
        check(b.length, off, len);
        while(len > 0) {
            int n = read(b, off, len);
            if(n < 0) throw new EOFException();
            off += n;
            len -= n;
        }
    }

    public void readFully(byte[] b) throws IOException {
        readFully(b, 0, b.length);
    }

    static void check(int length, int off, int len) {
        if(off < 0 || len < 0 || off + len > length || off + len < 0)
            throw new IndexOutOfBoundsException("off < 0 || len < 0 || off + len > b.length!");
    }

    public void readFully(short[] s, int off, int len) throws IOException {
        check(s.length, off, len);
        while(len-- > 0) s[off++] = readShort();
    }

    public void readFully(char[] c, int off, int len) throws IOException {
        check(c.length, off, len);
        while(len-- > 0) c[off++] = readChar();
    }

    public void readFully(int[] i, int off, int len) throws IOException {
        check(i.length, off, len);
        while(len-- > 0) i[off++] = readInt();
    }

    public void readFully(long[] l, int off, int len) throws IOException {
        check(l.length, off, len);
        while(len-- > 0) l[off++] = readLong();
    }

    public void readFully(float[] f, int off, int len) throws IOException {
        check(f.length, off, len);
        while(len-- > 0) f[off++] = readFloat();
    }

    public void readFully(double[] d, int off, int len) throws IOException {
        check(d.length, off, len);
        while(len-- > 0) d[off++] = readDouble();
    }

    /* ----- bits ----- */

    public int getBitOffset() throws IOException {
        checkClosed();
        return bitOffset;
    }

    public void setBitOffset(int offset) throws IOException {
        checkClosed();
        if(offset < 0 || offset > 7) throw new IllegalArgumentException("bitOffset must be betwwen 0 and 7!");
        bitOffset = offset;
    }

    public int readBit() throws IOException {
        return (int)readBits(1);
    }

    public long readBits(int n) throws IOException {
        checkClosed();
        if(n < 0 || n > 64) throw new IllegalArgumentException();
        long value = 0;
        while(n > 0) {
            int offset = bitOffset, room = 8 - offset;
            int b = read();                 // sets bitOffset to 0
            if(b < 0) throw new EOFException();
            b &= (1 << room) - 1;
            if(n < room) {
                seek(getStreamPosition() - 1);
                bitOffset = offset + n;
                return value << n | b >> room - n;
            }
            value = value << room | b;
            n -= room;
        }
        return value;
    }

    /* ----- the position ----- */

    /** -1: not known */
    public long length() {
        return -1;
    }

    public int skipBytes(int n) throws IOException {
        seek(getStreamPosition() + n);
        return n;
    }

    public long skipBytes(long n) throws IOException {
        seek(getStreamPosition() + n);
        return n;
    }

    public long getStreamPosition() throws IOException {
        checkClosed();
        return streamPos;
    }

    public void seek(long pos) throws IOException {
        checkClosed();
        if(pos < flushedPos) throw new IndexOutOfBoundsException("pos < flushedPos!");
        streamPos = pos;
        bitOffset = 0;
    }

    public void mark() {
        try {
            marks.add(new Long(getStreamPosition()));
            marks.add(new Integer(getBitOffset()));
        }
        catch(IOException e) {}
    }

    /** Without a mark nothing happens */
    public void reset() throws IOException {
        int n = marks.size();
        if(n == 0) return;
        int bit = ((Integer)marks.remove(n - 1)).intValue();
        long pos = ((Long)marks.remove(n - 2)).longValue();
        if(pos < flushedPos) throw new IIOException("Previous marked position has been discarded!");
        seek(pos);
        setBitOffset(bit);
    }

    public void flushBefore(long pos) throws IOException {
        checkClosed();
        if(pos < flushedPos) throw new IndexOutOfBoundsException("pos < flushedPos!");
        if(pos > getStreamPosition()) throw new IndexOutOfBoundsException("pos > getStreamPosition()!");
        flushedPos = pos;
    }

    public void flush() throws IOException {
        flushBefore(getStreamPosition());
    }

    public long getFlushedPosition() {
        return flushedPos;
    }

    public boolean isCached() {
        return false;
    }

    public boolean isCachedMemory() {
        return false;
    }

    public boolean isCachedFile() {
        return false;
    }

    public void close() throws IOException {
        checkClosed();
        closed = true;
    }

    protected void finalize() throws Throwable {
        if(!closed) {
            try {
                close();
            }
            catch(IOException e) {}
        }
        super.finalize();
    }
}

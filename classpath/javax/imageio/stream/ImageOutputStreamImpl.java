/*
 * ImageOutputStreamImpl.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.stream;

import java.io.IOException;
import java.io.UTFDataFormatException;
import java.nio.ByteOrder;

/** What all output streams for pictures have in common: numbers and bits */
public abstract class ImageOutputStreamImpl extends ImageInputStreamImpl implements ImageOutputStream {
    public ImageOutputStreamImpl() {}

    public abstract void write(int b) throws IOException;

    public abstract void write(byte[] b, int off, int len) throws IOException;

    public void write(byte[] b) throws IOException {
        write(b, 0, b.length);
    }

    /* ----- numbers ----- */

    private void number(int value, int at) {
        number[at] = (byte)(value >> 24);
        number[at + 1] = (byte)(value >> 16);
        number[at + 2] = (byte)(value >> 8);
        number[at + 3] = (byte)value;
    }

    public void writeBoolean(boolean v) throws IOException {
        write(v ? 1 : 0);
    }

    public void writeByte(int v) throws IOException {
        write(v);
    }

    public void writeShort(int v) throws IOException {
        if(byteOrder == ByteOrder.LITTLE_ENDIAN) v = v >> 8 & 255 | v << 8;
        number[0] = (byte)(v >> 8);
        number[1] = (byte)v;
        write(number, 0, 2);
    }

    public void writeChar(int v) throws IOException {
        writeShort(v);
    }

    private static int turn(int v) {
        return v >>> 24 | v >> 8 & 0xFF00 | (v & 0xFF00) << 8 | v << 24;
    }

    public void writeInt(int v) throws IOException {
        number(byteOrder == ByteOrder.LITTLE_ENDIAN ? turn(v) : v, 0);
        write(number, 0, 4);
    }

    public void writeLong(long v) throws IOException {
        int high = (int)(v >> 32), low = (int)v;
        if(byteOrder == ByteOrder.LITTLE_ENDIAN) {
            number(turn(low), 0);
            number(turn(high), 4);
        }
        else {
            number(high, 0);
            number(low, 4);
        }
        write(number, 0, 8);
    }

    public void writeFloat(float v) throws IOException {
        writeInt(Float.floatToIntBits(v));
    }

    public void writeDouble(double v) throws IOException {
        writeLong(Double.doubleToLongBits(v));
    }

    /* ----- texts ----- */

    /** The lower 8 bits of each character */
    public void writeBytes(String s) throws IOException {
        byte[] b = new byte[s.length()];
        for(int i = 0; i < b.length; i++) b[i] = (byte)s.charAt(i);
        write(b, 0, b.length);
    }

    public void writeChars(String s) throws IOException {
        char[] c = s.toCharArray();
        writeChars(c, 0, c.length);
    }

    public void writeUTF(String s) throws IOException {
        int n = 0;
        char[] c = s.toCharArray();
        for(int i = 0; i < c.length; i++) n += c[i] >= 1 && c[i] <= 0x7F ? 1 : c[i] <= 0x7FF ? 2 : 3;
        if(n > 65535) throw new UTFDataFormatException("utflen > 65536!");
        byte[] b = new byte[n + 2];
        b[0] = (byte)(n >> 8);
        b[1] = (byte)n;
        n = 2;
        for(int i = 0; i < c.length; i++) {
            char k = c[i];
            if(k >= 1 && k <= 0x7F) b[n++] = (byte)k;
            else {
                if(k > 0x7FF) {
                    b[n++] = (byte)(0xE0 | k >> 12);
                    b[n++] = (byte)(0x80 | k >> 6 & 0x3F);
                }
                else b[n++] = (byte)(0xC0 | k >> 6);
                b[n++] = (byte)(0x80 | k & 0x3F);
            }
        }
        write(b, 0, n);
    }

    /* ----- arrays ----- */

    public void writeShorts(short[] s, int off, int len) throws IOException {
        check(s.length, off, len);
        while(len-- > 0) writeShort(s[off++]);
    }

    public void writeChars(char[] c, int off, int len) throws IOException {
        check(c.length, off, len);
        while(len-- > 0) writeShort(c[off++]);
    }

    public void writeInts(int[] i, int off, int len) throws IOException {
        check(i.length, off, len);
        while(len-- > 0) writeInt(i[off++]);
    }

    public void writeLongs(long[] l, int off, int len) throws IOException {
        check(l.length, off, len);
        while(len-- > 0) writeLong(l[off++]);
    }

    public void writeFloats(float[] f, int off, int len) throws IOException {
        check(f.length, off, len);
        while(len-- > 0) writeFloat(f[off++]);
    }

    public void writeDoubles(double[] d, int off, int len) throws IOException {
        check(d.length, off, len);
        while(len-- > 0) writeDouble(d[off++]);
    }

    /* ----- bits ----- */

    public void writeBit(int bit) throws IOException {
        writeBits(bit & 1, 1);
    }

    /** The other bits of the first and of the last byte stay as they are */
    public void writeBits(long bits, int n) throws IOException {
        checkClosed();
        if(n < 0 || n > 64) throw new IllegalArgumentException("Bad value for numBits!");
        while(n > 0) {
            int offset = bitOffset, room = 8 - offset, k = Math.min(room, n), old = 0;
            if(k < 8) {
                old = read();
                if(old < 0) old = 0;
                else seek(getStreamPosition() - 1);
            }
            bitOffset = 0;
            int mask = (1 << k) - 1 << room - k;
            n -= k;
            write(old & ~mask | (int)(bits >> n) << room - k & mask);
            if(k < room) {
                seek(getStreamPosition() - 1);
                bitOffset = offset + k;
            }
        }
    }

    /** Ends a byte of which only some bits were written: the others are 0 */
    protected final void flushBits() throws IOException {
        checkClosed();
        if(bitOffset == 0) return;
        int offset = bitOffset, b = read();
        if(b < 0) {
            b = 0;
            bitOffset = 0;
        }
        else {
            seek(getStreamPosition() - 1);
            b &= -1 << 8 - offset;
        }
        write(b);
    }
}

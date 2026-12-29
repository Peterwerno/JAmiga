/*
 * JPEGWriter.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.IndexColorModel;
import java.io.IOException;
import java.util.Locale;
import javax.imageio.ImageWriteParam;
import javax.imageio.metadata.IIOMetadataNode;
import javax.imageio.plugins.jpeg.JPEGHuffmanTable;
import javax.imageio.plugins.jpeg.JPEGImageWriteParam;
import javax.imageio.plugins.jpeg.JPEGQTable;
import javax.imageio.spi.ImageWriterSpi;
import org.w3c.dom.Node;

/**
 * Writes JPEG as the JDK does: the standard tables, the colours with half
 * the size. The cosine transformation is that of Arai, Agui and Nakajima
 * with whole numbers, its factors are part of the quantization.
 */
final class JPEGWriter extends Writer {
    JPEGWriter(ImageWriterSpi spi) {
        super(spi, Meta.JPEG, false);
    }

    public ImageWriteParam getDefaultWriteParam() {
        return new JPEGImageWriteParam(getLocale());
    }

    private static float quality(ImageWriteParam param) {
        if(param == null || !param.canWriteCompressed() || param.getCompressionMode() != ImageWriteParam.MODE_EXPLICIT) return .75F;
        return param.getCompressionQuality();
    }

    /** The table for a quality of 0 to 1, as the JDK (and the IJG's library) make it */
    private static int[] table(float quality, boolean chrominance) {
        float scale = quality < .01F ? 50 : quality < .5F ? .5F / quality : 2 - 2 * quality;
        int[] t = (chrominance ? JPEGQTable.K2Chrominance : JPEGQTable.K1Luminance).getTable();
        for(int i = 0; i < 64; i++) t[i] = limit((int)(t[i] * scale + .5F), 1, 255);
        return t;
    }

    Meta meta(int kind, IndexColorModel palette, ImageWriteParam param) {
        Meta m = new Meta(Meta.JPEG, false);
        boolean grey = kind == Reader.GREY;
        Meta.add(Meta.add(m.root, "JPEGvariety", null), "app0JFIF",
            "majorVersion=1|minorVersion=2|resUnits=0|Xdensity=1|Ydensity=1|thumbWidth=0|thumbHeight=0");
        IIOMetadataNode s = Meta.add(m.root, "markerSequence", null), n;
        float q = quality(param);
        n = Meta.add(s, "dqt", null);
        for(int i = 0; i < (grey ? 1 : 2); i++)
            Meta.add(n, "dqtable", "elementPrecision=0|qtableId=" + i).setUserObject(new JPEGQTable(table(q, i == 1)));
        n = Meta.add(s, "dht", null);
        // (first both for the mean values)
        for(int i = 0; i < (grey ? 2 : 4); i++) {
            int k = grey ? i : i >> 1 | (i & 1) << 1;
            Meta.add(n, "dhtable", "class=" + (k & 1) + "|htableId=" + (k >> 1)).setUserObject(huffman(k));
        }
        n = Meta.add(s, "sof", "process=0|samplePrecision=8|numLines=0|samplesPerLine=0|numFrameComponents=" + (grey ? 1 : 3));
        for(int i = 1; i <= (grey ? 1 : 3); i++) Meta.add(n, "componentSpec", "componentId=" + i +
            (i == 1 && !grey ? "|HsamplingFactor=2|VsamplingFactor=2" : "|HsamplingFactor=1|VsamplingFactor=1") + "|QtableSelector=" + (i == 1 ? 0 : 1));
        n = Meta.add(s, "sos", "numScanComponents=" + (grey ? 1 : 3) +
            "|startSpectralSelection=0|endSpectralSelection=63|approxHigh=0|approxLow=0");
        for(int i = 1; i <= (grey ? 1 : 3); i++) Meta.add(n, "scanComponentSpec", "componentSelector=" + i +
            (i == 1 ? "|dcHuffTable=0|acHuffTable=0" : "|dcHuffTable=1|acHuffTable=1"));
        return m;
    }

    /** 0: the first values of the brightness, 1: the others, 2 and 3: for the colours */
    private static JPEGHuffmanTable huffman(int i) {
        return i == 0 ? JPEGHuffmanTable.StdDCLuminance : i == 1 ? JPEGHuffmanTable.StdACLuminance :
               i == 2 ? JPEGHuffmanTable.StdDCChrominance : JPEGHuffmanTable.StdACChrominance;
    }

    IIOMetadataNode fixed(Meta m) {
        // Only the density, the comments and the markers of programs come from outside
        IIOMetadataNode r = new IIOMetadataNode("fixed");
        return r;
    }

    /* ----- markers ----- */

    private void put16(int i) throws IOException {
        put(i >> 8);
        put(i);
    }

    private void marker(int type, int length) throws IOException {
        put(255);
        put(type);
        put16(length + 2);
    }

    /** The code of each value, with its length above bit 16 */
    private static int[] codes(JPEGHuffmanTable t) {
        int[] codes = new int[256];
        short[] lengths = t.getLengths(), values = t.getValues();
        for(int i = 0, k = 0, code = 0; i < lengths.length; i++, code <<= 1)
            for(int n = 0; n < lengths[i]; n++) codes[values[k++]] = code++ | i + 1 << 16;
        return codes;
    }

    private void header(Pixels p, Meta m, int[][] tables) throws IOException {
        boolean grey = p.kind == Reader.GREY;
        put16(0xFFD8);
        IIOMetadataNode jfif = Meta.find(Meta.find(m.root, "JPEGvariety"), "app0JFIF");
        marker(0xE0, 14);
        put(PNGWriter.latin("JFIF\0\1\2"), 0, 7);
        put(limit(Meta.number(jfif, "resUnits", 0), 0, 2));
        put16(limit(Meta.number(jfif, "Xdensity", 1), 1, 65535));
        put16(limit(Meta.number(jfif, "Ydensity", 1), 1, 65535));
        put16(0);
        IIOMetadataNode s = Meta.find(m.root, "markerSequence");
        for(Node n = s == null ? null : s.getFirstChild(); n != null; n = n.getNextSibling()) {
            boolean comment = n.getNodeName().equals("com");
            int tag = Meta.number(n, "MarkerTag", 0);
            if(!comment && (!n.getNodeName().equals("unknown") || tag < 0xE1 || tag > 0xEF)) continue;
            Object o = ((IIOMetadataNode)n).getUserObject();
            byte[] b = o instanceof byte[] ? (byte[])o : comment ? PNGWriter.latin(Meta.attribute(n, "comment")) : null;
            if(b == null) continue;
            int length = Math.min(b.length, 65533);
            marker(comment ? 0xFE : tag, length);
            put(b, 0, length);
        }
        for(int i = 0; i < tables.length; i++) {
            marker(0xDB, 65);
            put(i);
            for(int k = 0; k < 64; k++) put(tables[i][JPEGReader.ZIGZAG[k]]);
        }
        int count = grey ? 1 : 3;
        marker(0xC0, 6 + 3 * count);
        put(8);
        put16(p.height);
        put16(p.width);
        put(count);
        for(int i = 1; i <= count; i++) {
            put(i);
            put(i == 1 && !grey ? 0x22 : 0x11);
            put(i == 1 ? 0 : 1);
        }
        for(int i = 0; i < (grey ? 2 : 4); i++) {
            JPEGHuffmanTable t = huffman(i);
            short[] lengths = t.getLengths(), values = t.getValues();
            marker(0xC4, 17 + values.length);
            put((i & 1) << 4 | i >> 1);
            for(int k = 0; k < 16; k++) put(k < lengths.length ? lengths[k] : 0);
            for(int k = 0; k < values.length; k++) put(values[k]);
        }
        marker(0xDA, 4 + 2 * count);
        put(count);
        for(int i = 1; i <= count; i++) {
            put(i);
            put(i == 1 ? 0 : 0x11);
        }
        put(0);
        put(63);
        put(0);
    }

    /* ----- the pixels ----- */

    private final int[] block = new int[64];
    private int bits, free;                     // the next bits, from the top; how many are free of 32

    void write(Pixels p, Meta m, ImageWriteParam param) throws IOException {
        int w = p.width, h = p.height;
        if(w > 65500 || h > 65500) throw new javax.imageio.IIOException("The picture is too large for JPEG");
        if(param != null && param.canWriteProgressive() && param.getProgressiveMode() == ImageWriteParam.MODE_DEFAULT)
            processWarningOccurred(0, "Progressive JPEG is not supported, writing a normal one");
        boolean grey = p.kind == Reader.GREY;
        float q = quality(param);
        int[][] tables = grey ? new int[][] { table(q, false) } : new int[][] { table(q, false), table(q, true) };
        header(p, m, tables);
        double[] f = { 1, 1.387039845, 1.306562965, 1.175875602, 1, .785694958, .541196100, .275899379 };
        int[][] factors = new int[tables.length][64];
        for(int i = 0; i < tables.length; i++) for(int k = 0; k < 64; k++)
            factors[i][k] = (int)(65536 / (8 * f[k >> 3] * f[k & 7] * tables[i][k]) + .5);
        int[][] codes = new int[grey ? 2 : 4][];
        for(int i = 0; i < codes.length; i++) codes[i] = codes(huffman(i));
        bits = 0;
        free = 32;
        int size = p.kind, unit = grey ? 8 : 16, wide = (w + unit - 1) / unit * unit, scan = wide * size;
        byte[] rows = new byte[scan * unit];
        int y1 = 0, last = 0, lastBlue = 0, lastRed = 0;
        int half = wide >> 1;
        int[] bright = grey ? null : new int[wide * 16], blue = grey ? null : new int[half * 8], red = grey ? null : new int[half * 8];
        for(; y1 < h && !aborted(); y1 += unit) {
            for(int y = 0; y < unit; y++) {
                int d = y * scan;
                if(y1 + y >= h) {
                    System.arraycopy(rows, d - scan, rows, d, scan);
                    continue;
                }
                p.row(y1 + y, rows, d);
                for(int x = w * size; x < scan; x++) rows[d + x] = rows[d + x - size];
            }
            if(grey) for(int x = 0; x < wide; x += 8) {
                int[] b = block;
                for(int y = 0, k = 0; y < 8; y++) for(int i = 0, s = y * scan + x; i < 8; i++) b[k++] = (rows[s++] & 255) - 128;
                last = encode(factors[0], last, codes[0], codes[1]);
            }
            else {
                colours(rows, size, wide, bright, blue, red);
                for(int x = 0; x < wide; x += 16) {
                    for(int i = 0; i < 4; i++) {
                        fetch(bright, (i >> 1) * 8 * wide + x + (i & 1) * 8, wide);
                        last = encode(factors[0], last, codes[0], codes[1]);
                    }
                    fetch(blue, x >> 1, half);
                    lastBlue = encode(factors[1], lastBlue, codes[2], codes[3]);
                    fetch(red, x >> 1, half);
                    lastRed = encode(factors[1], lastRed, codes[2], codes[3]);
                }
            }
            progress(Math.min(y1 + unit, h), h);
        }
        // The last bits, filled with ones
        if(free < 32) {
            int n = 32 - free;
            bits |= -1 >>> n;
            while(n > 0) {
                int b = bits >>> 24;
                put(b);
                if(b == 255) put(0);
                bits <<= 8;
                n -= 8;
            }
        }
        put16(0xFFD9);
    }

    private void fetch(int[] from, int s, int scan) {
        int[] b = block;
        for(int k = 0; k < 64; k += 8, s += scan) System.arraycopy(from, s, b, k, 8);
    }

    private static final int[] RED = new int[256], GREEN = new int[256], BLUE = new int[256];

    static {
        for(int i = 0; i < 256; i++) {
            RED[i] = 19595 * i;
            GREEN[i] = 38470 * i;
            BLUE[i] = 7471 * i + 32768 - (128 << 16);
        }
    }

    /** RGB to brightness, blue and red (the last two for four pixels at once), all minus 128 */
    private static void colours(byte[] rows, int size, int wide, int[] bright, int[] blue, int[] red) {
        int[] tr = RED, tg = GREEN, tb = BLUE;
        int scan = wide * size, c = 0;
        for(int y = 0; y < 16; y += 2) {
            int s = y * scan, d = y * wide;
            for(int x = 0; x < wide; x += 2, d += 2, c++) {
                int r = rows[s] & 255, g = rows[s + 1] & 255, b = rows[s + 2] & 255, t = s + scan;
                bright[d] = tr[r] + tg[g] + tb[b] >> 16;
                int r1 = rows[t] & 255, g1 = rows[t + 1] & 255, b1 = rows[t + 2] & 255;
                bright[d + wide] = tr[r1] + tg[g1] + tb[b1] >> 16;
                r += r1;
                g += g1;
                b += b1;
                s += size;
                t += size;
                r1 = rows[s] & 255;
                g1 = rows[s + 1] & 255;
                b1 = rows[s + 2] & 255;
                bright[d + 1] = tr[r1] + tg[g1] + tb[b1] >> 16;
                r += r1;
                g += g1;
                b += b1;
                r1 = rows[t] & 255;
                g1 = rows[t + 1] & 255;
                b1 = rows[t + 2] & 255;
                bright[d + wide + 1] = tr[r1] + tg[g1] + tb[b1] >> 16;
                r += r1;
                g += g1;
                b += b1;
                s += size;
                blue[c] = (b << 15) - 11059 * r - 21709 * g + 131072 >> 18;
                red[c] = (r << 15) - 27439 * g - 5329 * b + 131072 >> 18;
            }
        }
    }

    /** Eight values at a distance of step: AAN, the results are larger by 8 times the factors in write() */
    private static void transform(int[] b, int from, int next, int step) {
        int s1 = step, s2 = s1 + step, s3 = s2 + step, s4 = s3 + step, s5 = s4 + step, s6 = s5 + step, s7 = s6 + step;
        for(int n = 0; n < 8; n++, from += next) {
            int a = b[from], z = b[from + s7], t0 = a + z, t7 = a - z;
            a = b[from + s1]; z = b[from + s6];
            int t1 = a + z, t6 = a - z;
            a = b[from + s2]; z = b[from + s5];
            int t2 = a + z, t5 = a - z;
            a = b[from + s3]; z = b[from + s4];
            int t3 = a + z, t4 = a - z;
            int e0 = t0 + t3, e3 = t0 - t3, e1 = t1 + t2, e2 = t1 - t2;
            b[from] = e0 + e1;
            b[from + s4] = e0 - e1;
            z = (e2 + e3) * 181 >> 8;
            b[from + s2] = e3 + z;
            b[from + s6] = e3 - z;
            e0 = t4 + t5;
            e1 = t5 + t6;
            e2 = t6 + t7;
            int z5 = (e0 - e2) * 98, z2 = e0 * 139 + z5 >> 8, z4 = e2 * 334 + z5 >> 8, z3 = e1 * 181 >> 8;
            a = t7 + z3;
            z = t7 - z3;
            b[from + s5] = z + z2;
            b[from + s3] = z - z2;
            b[from + s1] = a + z4;
            b[from + s7] = a - z4;
        }
    }

    /** Writes the block; returns its mean value for the next one */
    private int encode(int[] factors, int last, int[] first, int[] rest) throws IOException {
        int[] b = block, order = JPEGReader.ZIGZAG;
        // More bits for the calculation
        for(int i = 0; i < 64; i++) b[i] <<= 2;
        transform(b, 0, 8, 1);
        transform(b, 0, 1, 8);
        int v = b[0] * factors[0] + 131072 >> 18, d = v - last, size;
        size = size(d);
        put(first[size], d, size);
        int zeros = 0;
        for(int k = 1; k < 64; k++) {
            int i = order[k], c = b[i] * factors[i] + 131072 >> 18;
            if(c == 0) {
                zeros++;
                continue;
            }
            while(zeros > 15) {
                put(rest[0xF0], 0, 0);
                zeros -= 16;
            }
            size = size(c);
            put(rest[zeros << 4 | size], c, size);
            zeros = 0;
        }
        if(zeros > 0) put(rest[0], 0, 0);
        return v;
    }

    /** The number of bits of the amount */
    private static int size(int v) {
        if(v < 0) v = -v;
        int n = 0;
        while(v > 0) {
            v >>= 1;
            n++;
        }
        return n;
    }

    /** A code and the bits of the value behind it: up to 16 + 11 */
    private void put(int code, int v, int size) throws IOException {
        int n = (code >> 16) + size;
        int all = (code & 0xFFFF) << size | (v < 0 ? v - 1 : v) & (1 << size) - 1;
        while(n > free) {
            // The part that fits
            bits |= all >>> n - free;
            n -= free;
            all &= (1 << n) - 1;
            free = 0;
            empty();
        }
        free -= n;
        bits |= all << free;
        if(free == 0) empty();
    }

    /** Writes the 32 bits */
    private void empty() throws IOException {
        int bits = this.bits;
        if(filled + 8 > buffer.length) {
            out.write(buffer, 0, filled);
            filled = 0;
        }
        byte[] b = buffer;
        int d = filled;
        for(int shift = 24; shift >= 0; shift -= 8) {
            byte c = (byte)(bits >> shift);
            b[d++] = c;
            if(c == -1) b[d++] = 0;
        }
        filled = d;
        this.bits = 0;
        free = 32;
    }
}

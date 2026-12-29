/*
 * BMPWriter.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.IndexColorModel;
import java.io.IOException;
import javax.imageio.ImageWriteParam;
import javax.imageio.plugins.bmp.BMPImageWriteParam;
import javax.imageio.spi.ImageWriterSpi;

/** Writes 1, 4 or 8 bits with a palette (or grey tones), and 24 bits; not packed */
final class BMPWriter extends Writer {
    BMPWriter(ImageWriterSpi spi) {
        super(spi, Meta.BMP, true);
    }

    public ImageWriteParam getDefaultWriteParam() {
        return new BMPImageWriteParam(getLocale());
    }

    private static int bits(int kind, IndexColorModel palette) {
        int n = kind == Reader.INDEX ? palette.getMapSize() : 256;
        return kind >= Reader.RGB ? 24 : n <= 2 ? 1 : n <= 16 ? 4 : 8;
    }

    Meta meta(int kind, IndexColorModel palette, ImageWriteParam param) {
        return BMPReader.meta(40, 0, 0, bits(kind, palette), 0, 0, 0, 0, 0, 0, palette);
    }

    private void put16(int i) throws IOException {
        put(i);
        put(i >> 8);
    }

    private void put32(int i) throws IOException {
        put16(i);
        put16(i >> 16);
    }

    void write(Pixels p, Meta m, ImageWriteParam param) throws IOException {
        int w = p.width, h = p.height, bits = bits(p.kind, p.palette), colours = bits > 8 ? 0 : 1 << bits;
        int scan = (w * bits + 31 >> 5) << 2, start = 54 + 4 * colours;
        boolean topDown = param instanceof BMPImageWriteParam && ((BMPImageWriteParam)param).isTopDown();
        put('B');
        put('M');
        put32(start + scan * h);
        put32(0);
        put32(start);
        put32(40);
        put32(w);
        put32(topDown ? -h : h);
        put16(1);
        put16(bits);
        put32(0);
        put32(scan * h);
        put32(0);
        put32(0);
        put32(colours);
        put32(colours);
        for(int i = 0; i < colours; i++) {
            int c = p.palette == null ? i * 0x10101 : i < p.palette.getMapSize() ? p.palette.getRGB(i) : 0;
            put32(c & 0xFFFFFF);
        }
        byte[] row = new byte[w * Math.max(1, p.kind)], b = new byte[scan];
        boolean alpha = p.kind == Reader.RGBA;
        for(int i = 0; i < h && !aborted(); i++) {
            p.row(topDown ? i : h - 1 - i, row, 0);
            if(bits == 24) for(int s = 0, d = 0, step = alpha ? 4 : 3; s < row.length; s += step, d += 3) {
                b[d] = row[s + 2];
                b[d + 1] = row[s + 1];
                b[d + 2] = row[s];
            }
            else if(bits == 8) System.arraycopy(row, 0, b, 0, w);
            else {
                int v = 0, shift = 8, d = 0;
                for(int x = 0; x < w; x++) {
                    shift -= bits;
                    v |= row[x] << shift;
                    if(shift > 0) continue;
                    b[d++] = (byte)v;
                    v = 0;
                    shift = 8;
                }
                if(shift < 8) b[d] = (byte)v;
            }
            put(b, 0, scan);
            if((i & 15) == 15) progress(i, h);
        }
    }
}

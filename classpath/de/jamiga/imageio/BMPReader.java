/*
 * BMPReader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.IndexColorModel;
import java.io.IOException;
import javax.imageio.IIOException;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.metadata.IIOMetadataNode;
import javax.imageio.spi.ImageReaderSpi;

/** Windows and OS/2 bitmaps with 1, 4, 8, 16, 24 and 32 bits, also with run lengths */
final class BMPReader extends Reader {
    private static final int RLE8 = 1, RLE4 = 2, BITFIELDS = 3;

    private int width, height, bits, compression, header, entry, colours;
    private boolean topDown;
    private int[] masks;
    private IndexColorModel palette;

    BMPReader(ImageReaderSpi spi) {
        super(spi);
    }

    void parse() throws IOException {
        palette = null;
        masks = null;
        if(!Formats.is(Formats.BMP, data, length)) throw new IIOException("Bad BMP signature");
        header = little32(14);
        boolean old = header == 12;     // OS/2 1.x
        if(!old && (header < 40 || header > 512)) throw new IIOException("Unknown kind of BMP");
        width = old ? little16(18) : little32(18);
        height = old ? little16(20) : little32(22);
        topDown = height < 0;
        if(topDown) height = -height;
        bits = little16(old ? 24 : 28);
        compression = old ? 0 : little32(30);
        entry = old ? 3 : 4;
        checkSize(width, height);
        if(bits <= 8) {
            if(bits != 1 && bits != 4 && bits != 8) throw new IIOException("Unknown number of bits: " + bits);
            int max = 1 << bits;
            colours = old ? 0 : little32(46);
            if(colours <= 0 || colours > max) colours = max;
            colours = Math.min(colours, (little32(10) - 14 - header) / entry);
            byte[] r = new byte[max], g = new byte[max], b = new byte[max];
            for(int i = 0, at = 14 + header; i < colours; i++, at += entry) {
                b[i] = (byte)get(at);
                g[i] = (byte)get(at + 1);
                r[i] = (byte)get(at + 2);
            }
            palette = new IndexColorModel(8, max, r, g, b);
        }
        else if(bits != 16 && bits != 24 && bits != 32) throw new IIOException("Unknown number of bits: " + bits);
        if(compression == BITFIELDS) masks = new int[] { little32(54), little32(58), little32(62) };
        else if(bits == 16) masks = new int[] { 0x7C00, 0x3E0, 0x1F };
        if(compression > BITFIELDS || compression == RLE8 && bits != 8 || compression == RLE4 && bits != 4 ||
           compression == BITFIELDS && bits != 16 && bits != 32) throw new IIOException("Unknown compression: " + compression);
    }

    int width(int index) {
        return width;
    }

    int height(int index) {
        return height;
    }

    int kind(int index) {
        return bits <= 8 ? INDEX : RGB;
    }

    IndexColorModel palette(int index) {
        return palette;
    }

    void decode(int index, Rows rows) throws IOException {
        int at = little32(10);
        if(compression == RLE8 || compression == RLE4) {
            runs(at, rows);
            return;
        }
        int scan = (width * bits + 31 >> 5) << 2;
        byte[] b = data, out = bits == 8 ? null : new byte[bits < 8 ? width : 3 * width];
        for(int i = 0; i < height && !aborted(); i++) {
            int y = topDown ? i : height - 1 - i, s = at + i * scan;
            if(!rows.wants(y)) continue;
            if(s < 0 || s + scan > length) {
                if(s < 0 || s + (width * bits + 7 >> 3) > length) throw new IIOException("Unexpected end of file");
            }
            if(bits == 8) {
                rows.row(y, b, s);
                continue;
            }
            if(bits < 8) for(int x = 0, shift = 8 - bits, mask = (1 << bits) - 1; x < width; x++) {
                out[x] = (byte)(b[s] >> shift & mask);
                if((shift -= bits) < 0) {
                    shift = 8 - bits;
                    s++;
                }
            }
            else if(masks == null) for(int d = 0, step = bits >> 3; d < out.length; d += 3, s += step) {
                out[d] = b[s + 2];
                out[d + 1] = b[s + 1];
                out[d + 2] = b[s];
            }
            else for(int k = 0; k < 3; k++) {
                int mask = masks[k], shift = 0, size = 0;
                while(mask != 0 && (mask & 1) == 0) {
                    mask >>>= 1;
                    shift++;
                }
                while(size < 32 && (mask >>> size & 1) != 0) size++;
                for(int x = 0, q = s, d = k; x < width; x++, d += 3, q += bits >> 3) {
                    int v = bits == 16 ? b[q] & 255 | (b[q + 1] & 255) << 8 : little32(q);
                    v = v >>> shift & mask;
                    // The upper bits again at the bottom, so that white stays white
                    if(size > 8) v >>>= size - 8;
                    else if(size > 0) {
                        v <<= 8 - size;
                        for(int n = size; n < 8; n <<= 1) v |= v >> n;
                    }
                    out[d] = (byte)v;
                }
            }
            rows.row(y, out, 0);
            if((i & 15) == 15) progress(i, height);
        }
    }

    private void runs(int at, Rows rows) throws IOException {
        byte[] row = new byte[width];
        int x = 0, i = 0;
        while(i < height && !aborted()) {
            int n = get(at), v = get(at + 1);
            at += 2;
            if(n > 0) {
                if(compression == RLE8) for(; n > 0 && x < width; n--) row[x++] = (byte)v;
                else for(int k = 0; k < n && x < width; k++) row[x++] = (byte)((k & 1) == 0 ? v >> 4 : v & 15);
            }
            else if(v == 0 || v == 1) {
                do {
                    rows.row(topDown ? i : height - 1 - i, row, 0);
                    if(x > 0) row = new byte[width];
                    x = 0;
                    i++;
                    // "End": the rest is empty
                } while(v == 1 && i < height);
            }
            else if(v == 2) {
                int right = x + get(at), up = get(at + 1);
                at += 2;
                for(; up > 0 && i < height; up--, i++) {
                    rows.row(topDown ? i : height - 1 - i, row, 0);
                    row = new byte[width];
                }
                x = right;
            }
            else if(compression == RLE8) {
                for(int k = 0; k < v; k++, x++) if(x < width) row[x] = (byte)get(at + k);
                at += v + 1 & ~1;
            }
            else {
                for(int k = 0; k < v; k++, x++) if(x < width) row[x] = (byte)((k & 1) == 0 ? get(at + (k >> 1)) >> 4 : get(at + (k >> 1)) & 15);
                at += (v + 1 >> 1) + 1 & ~1;
            }
        }
    }

    /* ----- metadata ----- */

    private static void object(IIOMetadataNode parent, String name, Object value) {
        IIOMetadataNode n = Meta.add(parent, name, null);
        n.setUserObject(value);
        n.setNodeValue(value.toString());
    }

    /** For the reader and the writer; the palette is that of the file */
    static Meta meta(int header, int width, int height, int bits, int compression, int size, int x, int y, int used, int important, IndexColorModel palette) {
        Meta m = new Meta(Meta.BMP, true);
        object(m.root, "BMPVersion", header == 12 ? "BMP v. 2.x" : header == 108 ? "BMP v. 4.x" : header == 124 ? "BMP v. 5.x" : "BMP v. 3.x");
        object(m.root, "Width", new Integer(width));
        object(m.root, "Height", new Integer(height));
        object(m.root, "BitsPerPixel", new Short((short)bits));
        object(m.root, "Compression", new Integer(compression));
        object(m.root, "ImageSize", new Integer(size));
        IIOMetadataNode n = Meta.add(m.root, "PixelsPerMeter", null);
        object(n, "X", new Integer(x));
        object(n, "Y", new Integer(y));
        object(m.root, "ColorsUsed", new Integer(used));
        object(m.root, "ColorsImportant", new Integer(important));
        if(palette == null) return m;
        n = Meta.add(m.root, "Palette", null);
        for(int i = 0; i < (used > 0 ? used : palette.getMapSize()); i++) {
            IIOMetadataNode e = Meta.add(n, "PaletteEntry", null);
            object(e, "Red", new Byte((byte)palette.getRed(i)));
            object(e, "Green", new Byte((byte)palette.getGreen(i)));
            object(e, "Blue", new Byte((byte)palette.getBlue(i)));
        }
        return m;
    }

    IIOMetadata metadata(int index) throws IOException {
        boolean old = header == 12;
        return meta(header, width, height, bits, compression, old ? 0 : little32(34), old ? 0 : little32(38), old ? 0 : little32(42),
                    bits <= 8 ? colours : 0, old ? 0 : little32(50), palette);
    }
}

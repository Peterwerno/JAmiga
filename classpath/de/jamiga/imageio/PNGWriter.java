/*
 * PNGWriter.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.IndexColorModel;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.Locale;
import java.util.zip.CRC32;
import java.util.zip.Deflater;
import java.util.zip.DeflaterOutputStream;
import javax.imageio.ImageWriteParam;
import javax.imageio.metadata.IIOMetadataNode;
import javax.imageio.spi.ImageWriterSpi;
import org.w3c.dom.Node;

/** Writes palettes, grey tones and colours with and without transparency, also interlaced */
final class PNGWriter extends Writer {
    PNGWriter(ImageWriterSpi spi) {
        super(spi, Meta.PNG, true);
    }

    private static final class Param extends ImageWriteParam {
        Param(Locale locale) {
            super(locale);
            canWriteProgressive = true;
        }
    }

    public ImageWriteParam getDefaultWriteParam() {
        return new Param(getLocale());
    }

    private static int depth(int kind, IndexColorModel palette) {
        int n = kind == Reader.INDEX ? palette.getMapSize() : 256;
        return n <= 2 ? 1 : n <= 4 ? 2 : n <= 16 ? 4 : 8;
    }

    Meta meta(int kind, IndexColorModel palette, ImageWriteParam param) {
        Meta m = new Meta(Meta.PNG, false);
        boolean interlaced = param != null && param.canWriteProgressive() && param.getProgressiveMode() == ImageWriteParam.MODE_DEFAULT;
        Meta.add(m.root, "IHDR", "width=0|height=0|bitDepth=" + depth(kind, palette) + "|colorType=" + (kind == Reader.INDEX ? "Palette" :
            kind == Reader.GREY ? "Grayscale" : kind == Reader.RGB ? "RGB" : "RGBAlpha") +
            "|compressionMethod=deflate|filterMethod=adaptive|interlaceMethod=" + (interlaced ? "adam7" : "none"));
        if(kind != Reader.INDEX) return m;
        IIOMetadataNode n = Meta.add(m.root, "PLTE", null), t = null;
        for(int i = 0; i < palette.getMapSize() && i < 256; i++) {
            Meta.add(n, "PLTEEntry", "index=" + i + "|red=" + palette.getRed(i) + "|green=" + palette.getGreen(i) + "|blue=" + palette.getBlue(i));
            if(!palette.hasAlpha()) continue;
            if(t == null) t = Meta.add(Meta.add(m.root, "tRNS", null), "tRNS_Palette", null);
            Meta.add(t, "tRNS_PaletteEntry", "index=" + i + "|alpha=" + palette.getAlpha(i));
        }
        return m;
    }

    IIOMetadataNode fixed(Meta m) {
        IIOMetadataNode r = new IIOMetadataNode("fixed"), n;
        String[] names = { "IHDR", "PLTE", "tRNS" };
        for(int i = 0; i < 3; i++) if((n = Meta.find(m.root, names[i])) != null) r.appendChild(n.cloneNode(true));
        return r;
    }

    /* ----- chunks ----- */

    private final CRC32 crc = new CRC32();

    private void put32(int i) throws IOException {
        put(i >> 24);
        put(i >> 16);
        put(i >> 8);
        put(i);
    }

    private void chunk(String name, byte[] b, int n) throws IOException {
        byte[] type = latin(name);
        crc.reset();
        crc.update(type);
        crc.update(b, 0, n);
        put32(n);
        put(type, 0, 4);
        put(b, 0, n);
        put32((int)crc.getValue());
    }

    static byte[] latin(String s) {
        byte[] b = new byte[s.length()];
        for(int i = 0; i < b.length; i++) b[i] = s.charAt(i) < 256 ? (byte)s.charAt(i) : (byte)'?';
        return b;
    }

    /** What is in a chunk with information */
    private static final class Data extends ByteArrayOutputStream {
        void two(int i) {
            write(i >> 8);
            write(i);
        }

        void four(int i) {
            two(i >> 16);
            two(i);
        }

        void put(byte[] b) {
            write(b, 0, b.length);
        }

        void text(String s) {
            put(latin(s));
        }

        /** A keyword and the 0 behind it */
        void key(String s) {
            text(s.length() > 79 ? s.substring(0, 79) : s);
            write(0);
        }

        void packed(byte[] b) throws IOException {
            DeflaterOutputStream z = new DeflaterOutputStream(this);
            z.write(b, 0, b.length);
            z.finish();
        }
    }

    private void chunk(String name, Data d) throws IOException {
        chunk(name, d.toByteArray(), d.size());
    }

    private static int number(Node n, String name) {
        return Meta.number(n, name, 0);
    }

    private static byte[] object(Node n) {
        Object o = n instanceof IIOMetadataNode ? ((IIOMetadataNode)n).getUserObject() : null;
        return o instanceof byte[] ? (byte[])o : null;
    }

    private static int place(String[] list, String s) {
        for(int i = 0; i < list.length; i++) if(s.equals(list[i])) return i;
        return 0;
    }

    /** All that the metadata says besides the pixels; first: what must be in front of the palette */
    private void information(Meta m, boolean first, int kind) throws IOException {
        for(Node n = m.root.getFirstChild(); n != null; n = n.getNextSibling()) {
            String name = n.getNodeName();
            boolean early = name.equals("cHRM") || name.equals("gAMA") || name.equals("iCCP") || name.equals("sBIT") || name.equals("sRGB");
            if(early != first || name.equals("IHDR") || name.equals("PLTE") || name.equals("tRNS")) continue;
            Data d = new Data();
            Node c = n.getFirstChild();
            if(name.equals("cHRM")) {
                String[] names = { "whitePointX", "whitePointY", "redX", "redY", "greenX", "greenY", "blueX", "blueY" };
                for(int i = 0; i < 8; i++) d.four(number(n, names[i]));
            }
            else if(name.equals("gAMA")) d.four(number(n, "value"));
            else if(name.equals("iCCP")) {
                if(object(n) == null) continue;
                d.key(Meta.attribute(n, "profileName"));
                d.write(0);
                d.put(object(n));
            }
            else if(name.equals("sRGB")) d.write(place(PNGReader.INTENTS, Meta.attribute(n, "renderingIntent")));
            else if(name.equals("sBIT") || name.equals("bKGD")) {
                String colour = kind == Reader.INDEX ? "Palette" : kind == Reader.GREY ? "Grayscale" :
                    kind == Reader.RGBA && name.equals("sBIT") ? "RGBAlpha" : "RGB";
                if(c == null || !c.getNodeName().equals(name + "_" + colour)) continue;
                String[] names = { "index", "gray", "red", "green", "blue", "alpha" };
                for(int i = 0; i < 6; i++) {
                    if(Meta.attribute(c, names[i]).length() == 0) continue;
                    if(name.equals("sBIT") || i == 0) d.write(number(c, names[i]));
                    else d.two(number(c, names[i]));
                }
            }
            else if(name.equals("hIST")) {
                if(kind != Reader.INDEX) continue;
                for(; c != null; c = c.getNextSibling()) d.two(number(c, "value"));
            }
            else if(name.equals("pHYs")) {
                d.four(number(n, "pixelsPerUnitXAxis"));
                d.four(number(n, "pixelsPerUnitYAxis"));
                d.write(Meta.attribute(n, "unitSpecifier").equals("meter") ? 1 : 0);
            }
            else if(name.equals("sPLT")) {
                boolean wide = number(n, "sampleDepth") == 16;
                d.key(Meta.attribute(n, "name"));
                d.write(wide ? 16 : 8);
                String[] names = { "red", "green", "blue", "alpha", "frequency" };
                for(; c != null; c = c.getNextSibling()) for(int i = 0; i < 5; i++) {
                    if(wide || i == 4) d.two(number(c, names[i]));
                    else d.write(number(c, names[i]));
                }
            }
            else if(name.equals("tIME")) {
                d.two(number(n, "year"));
                String[] names = { "month", "day", "hour", "minute", "second" };
                for(int i = 0; i < 5; i++) d.write(number(n, names[i]));
            }
            else {
                // Lists: a chunk for each entry
                for(; c != null; c = c.getNextSibling()) {
                    d = new Data();
                    String type = name, key = Meta.attribute(c, "keyword");
                    if(name.equals("tEXt")) {
                        d.key(key);
                        d.text(Meta.attribute(c, "value"));
                    }
                    else if(name.equals("zTXt")) {
                        d.key(key);
                        d.write(0);
                        d.packed(latin(Meta.attribute(c, "text")));
                    }
                    else if(name.equals("iTXt")) {
                        boolean packed = Meta.attribute(c, "compressionFlag").equalsIgnoreCase("TRUE");
                        d.key(key);
                        d.write(packed ? 1 : 0);
                        d.write(0);
                        d.key(Meta.attribute(c, "languageTag"));
                        d.put(Meta.attribute(c, "translatedKeyword").getBytes("UTF-8"));
                        d.write(0);
                        byte[] text = Meta.attribute(c, "text").getBytes("UTF-8");
                        if(packed) d.packed(text);
                        else d.put(text);
                    }
                    else {
                        type = Meta.attribute(c, "type");
                        if(type.length() != 4 || object(c) == null) continue;
                        d.put(object(c));
                    }
                    chunk(type, d);
                }
                continue;
            }
            chunk(name, d);
        }
    }

    /* ----- the pixels ----- */

    private Deflater deflater;
    private byte[] packed;
    private int have;

    /** Packs a row; IDAT chunks of up to 4 KB */
    private void pack(byte[] b, int n, boolean last) throws IOException {
        if(last) deflater.finish();
        else deflater.setInput(b, 0, n);
        while(true) {
            int k = deflater.deflate(packed, have, packed.length - have);
            if(k <= 0) break;
            have += k;
            if(have < packed.length) continue;
            chunk("IDAT", packed, have);
            have = 0;
        }
        if(last && have > 0) chunk("IDAT", packed, have);
    }

    void write(Pixels p, Meta m, ImageWriteParam param) throws IOException {
        int w = p.width, h = p.height, kind = p.kind, size = Math.max(1, kind), depth = depth(kind, p.palette);
        boolean interlaced = Meta.attribute(Meta.find(m.root, "IHDR"), "interlaceMethod").equals("adam7");
        put(latin("\u0089PNG\r\n\u001A\n"), 0, 8);
        Data d = new Data();
        d.four(w);
        d.four(h);
        d.write(depth);
        d.write(kind == Reader.INDEX ? 3 : kind == Reader.GREY ? 0 : kind == Reader.RGB ? 2 : 6);
        d.two(0);
        d.write(interlaced ? 1 : 0);
        chunk("IHDR", d);
        information(m, true, kind);
        if(kind == Reader.INDEX) {
            Data t = new Data();
            d = new Data();
            int clear = 0;
            for(int i = 0; i < p.palette.getMapSize(); i++) {
                d.write(p.palette.getRed(i));
                d.write(p.palette.getGreen(i));
                d.write(p.palette.getBlue(i));
                t.write(p.palette.getAlpha(i));
                if(p.palette.getAlpha(i) < 255) clear = i + 1;
            }
            chunk("PLTE", d);
            if(clear > 0) chunk("tRNS", t.toByteArray(), clear);
        }
        information(m, false, kind);

        deflater = new Deflater(Deflater.BEST_SPEED);
        packed = new byte[4096];
        have = 0;
        try {
            byte[] row = new byte[w * size], b = new byte[1 + w * size];
            if(!interlaced) for(int y = 0; y < h && !aborted(); y++) {
                p.row(y, row, 0);
                pack(b, filter(row, 0, size, w, size, depth, kind, b), false);
                if((y & 15) == 15) progress(y, h);
            }
            else {
                int[] x0 = { 0, 4, 0, 2, 0, 1, 0 }, y0 = { 0, 0, 4, 0, 2, 0, 1 }, dx = { 8, 8, 4, 4, 2, 2, 1 }, dy = { 8, 8, 8, 4, 4, 2, 2 };
                for(int pass = 0; pass < 7 && !aborted(); pass++) {
                    int n = (w - x0[pass] + dx[pass] - 1) / dx[pass];
                    if(n > 0) for(int y = y0[pass]; y < h; y += dy[pass]) {
                        p.row(y, row, 0);
                        pack(b, filter(row, x0[pass] * size, dx[pass] * size, n, size, depth, kind, b), false);
                    }
                    progress(pass + 1, 8);
                }
            }
            pack(null, 0, true);
        }
        finally {
            deflater.end();
            deflater = null;
            packed = null;
        }
        chunk("IEND", new byte[0], 0);
    }

    /** The row as it is packed: indices as they are, others as the difference to the pixel on the left */
    private static int filter(byte[] row, int s, int step, int n, int size, int depth, int kind, byte[] b) {
        int d = 1;
        if(kind == Reader.INDEX) {
            b[0] = 0;
            if(depth == 8) for(; n > 0; n--, s += step) b[d++] = row[s];
            else {
                int v = 0, shift = 8;
                for(; n > 0; n--, s += step) {
                    shift -= depth;
                    v |= row[s] << shift;
                    if(shift > 0) continue;
                    b[d++] = (byte)v;
                    v = 0;
                    shift = 8;
                }
                if(shift < 8) b[d++] = (byte)v;
            }
            return d;
        }
        b[0] = 1;
        for(int k = 0; k < size; k++) b[d + k] = row[s + k];
        d += size;
        if(size == 3) for(; n > 1; n--, d += 3) {
            int t = s;
            s += step;
            b[d] = (byte)(row[s] - row[t]);
            b[d + 1] = (byte)(row[s + 1] - row[t + 1]);
            b[d + 2] = (byte)(row[s + 2] - row[t + 2]);
        }
        else for(; n > 1; n--) {
            int t = s;
            s += step;
            for(int k = 0; k < size; k++) b[d++] = (byte)(row[s + k] - row[t + k]);
        }
        return d;
    }
}

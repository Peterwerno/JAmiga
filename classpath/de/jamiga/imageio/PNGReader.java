/*
 * PNGReader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.IndexColorModel;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.util.zip.DataFormatException;
import java.util.zip.Inflater;
import java.util.zip.InflaterInputStream;
import javax.imageio.IIOException;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.metadata.IIOMetadataNode;
import javax.imageio.spi.ImageReaderSpi;

/** PNG with everything that the format has; of 16 bits for a colour only the upper 8 are used */
final class PNGReader extends Reader {
    private static final int HEADER = 0x49484452, COLOURS = 0x504C5445, TRANSPARENT = 0x74524E53, PIXELS = 0x49444154, END = 0x49454E44;
    private static final String[] TYPES = { "Grayscale", null, "RGB", "Palette", "GrayAlpha", null, "RGBAlpha" };

    private int width, height, depth, type;
    private boolean interlaced;
    /** Where the contents of these chunks are, 0: not there */
    private int colours, coloursLength, transparent, transparentLength, pixels;
    private IndexColorModel palette;

    PNGReader(ImageReaderSpi spi) {
        super(spi);
    }

    void clear() {
        palette = null;
    }

    void parse() throws IOException {
        palette = null;
        colours = transparent = pixels = 0;
        if(!Formats.is(Formats.PNG, data, length)) throw new IIOException("Bad PNG signature!");
        if(big32(8) != 13 || big32(12) != HEADER) throw new IIOException("Bad length for IHDR chunk!");
        width = big32(16);
        height = big32(20);
        depth = get(24);
        type = get(25);
        interlaced = get(28) == 1;
        checkSize(width, height);
        if(type > 6 || TYPES[type] == null || depth != 1 && depth != 2 && depth != 4 && depth != 8 && depth != 16 ||
           depth < 8 && type != 0 && type != 3 || depth == 16 && type == 3 || get(26) != 0 || get(27) != 0 || get(28) > 1)
            throw new IIOException("Bad IHDR chunk!");
        for(int at = 33; at + 8 <= length;) {
            int n = big32(at), name = big32(at + 4);
            if(name == PIXELS) {
                pixels = at;
                break;
            }
            if(name == END || n < 0 || n > length - at - 12) break;
            if(name == COLOURS) {
                colours = at + 8;
                coloursLength = Math.min(256, n / 3);
            }
            else if(name == TRANSPARENT) {
                transparent = at + 8;
                transparentLength = n;
            }
            at += n + 12;
        }
        if(pixels == 0) throw new IIOException("No image data");
        if(type != 3) return;
        if(colours == 0 || coloursLength == 0) throw new IIOException("Required PLTE chunk missing");
        int size = entries();
        byte[] r = new byte[size], g = new byte[size], b = new byte[size], a = transparent == 0 ? null : new byte[size];
        for(int i = 0; i < size; i++) {
            if(i < coloursLength) {
                r[i] = data[colours + 3 * i];
                g[i] = data[colours + 3 * i + 1];
                b[i] = data[colours + 3 * i + 2];
            }
            if(a != null) a[i] = i < transparentLength ? data[transparent + i] : -1;
        }
        palette = a == null ? new IndexColorModel(8, size, r, g, b) : new IndexColorModel(8, size, r, g, b, a);
    }

    /** The JDK has 2, 4, 16 or 256 colours in a palette */
    private int entries() {
        return coloursLength <= 2 ? 2 : coloursLength <= 4 ? 4 : coloursLength <= 16 ? 16 : 256;
    }

    int width(int index) {
        return width;
    }

    int height(int index) {
        return height;
    }

    int kind(int index) {
        return type == 3 ? INDEX : type > 3 || transparent != 0 ? RGBA : type == 2 ? RGB : GREY;
    }

    IndexColorModel palette(int index) {
        return palette;
    }

    /* ----- the pixels ----- */

    private Inflater inflater;
    private int next;                   // chunk

    /** Unpacks a row */
    private void inflate(byte[] b, int n) throws IOException {
        int at = 0;
        try {
            while(at < n) {
                int k = inflater.inflate(b, at, n - at);
                at += k;
                if(k > 0) continue;
                if(!inflater.needsInput() || next + 12 > length || big32(next + 4) != PIXELS) throw new IIOException("Unexpected end of image data");
                int size = Math.min(big32(next), length - next - 8);
                if(size < 0) throw new IIOException("Bad chunk");
                if(size > 0) inflater.setInput(data, next + 8, size);
                next += size + 12;
            }
        }
        catch(DataFormatException e) {
            throw new IIOException("Error reading PNG image data", e);
        }
    }

    /** Takes the filter away */
    private static void unfilter(int filter, byte[] b, byte[] last, int n, int size) throws IOException {
        int i = 1, first = Math.min(size, n);
        switch(filter) {
            case 0:
                break;
            case 1:
                for(i = 1 + size; i <= n; i++) b[i] += b[i - size];
                break;
            case 2:
                for(; i <= n; i++) b[i] += last[i];
                break;
            case 3:
                for(; i <= first; i++) b[i] += (last[i] & 255) >> 1;
                for(; i <= n; i++) b[i] += (b[i - size] & 255) + (last[i] & 255) >> 1;
                break;
            case 4:
                for(; i <= first; i++) b[i] += last[i];
                for(; i <= n; i++) {
                    int left = b[i - size] & 255, up = last[i] & 255, corner = last[i - size] & 255;
                    int pa = up - corner, pb = left - corner, pc = pa + pb;
                    if(pa < 0) pa = -pa;
                    if(pb < 0) pb = -pb;
                    if(pc < 0) pc = -pc;
                    b[i] += pa <= pb && pa <= pc ? left : pb <= pc ? up : corner;
                }
                break;
            default:
                throw new IIOException("Unknown row filter type (= " + filter + ")!");
        }
    }

    void decode(int index, Rows rows) throws IOException {
        int kind = kind(index);
        if(kind >= RGB && depth == 8) {
            try {
                if(Native.decode(data, length, kind, rows)) return;
            }
            catch(IIOException e) {
                // Java says what is wrong
            }
        }
        inflater = new Inflater();
        next = pixels;
        try {
            if(interlaced) passes(rows, kind);
            else plain(rows, kind);
        }
        finally {
            inflater.end();
            inflater = null;
        }
    }

    private int bits() {
        return depth * (type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 1);
    }

    private void plain(Rows rows, int kind) throws IOException {
        int bits = bits(), n = width * bits + 7 >> 3, size = Math.max(1, bits >> 3), wanted = Math.max(1, kind);
        byte[] b = new byte[n + 1], last = new byte[n + 1], out = null;
        // Rows that are already as they have to be
        boolean direct = depth == 8 && size == wanted;
        if(!direct) out = new byte[width * wanted];
        for(int y = 0; y < height && !rows.done(y) && !aborted(); y++) {
            inflate(b, n + 1);
            unfilter(b[0], b, last, n, size);
            if(rows.wants(y)) {
                if(direct) rows.row(y, b, 1);
                else {
                    unpack(b, width, out, 0, wanted, kind);
                    rows.row(y, out, 0);
                }
            }
            byte[] h = last;
            last = b;
            b = h;
            if((y & 15) == 15) progress(y, height);
        }
    }

    /** Adam7. The whole picture has to be in memory, as a row comes in up to four parts */
    private void passes(Rows rows, int kind) throws IOException {
        int bits = bits(), size = Math.max(1, bits >> 3), wanted = Math.max(1, kind);
        byte[] all = new byte[width * height * wanted];
        int[] x0 = { 0, 4, 0, 2, 0, 1, 0 }, y0 = { 0, 0, 4, 0, 2, 0, 1 }, dx = { 8, 8, 4, 4, 2, 2, 1 }, dy = { 8, 8, 8, 4, 4, 2, 2 };
        for(int pass = 0; pass < 7 && !aborted(); pass++) {
            int w = (width - x0[pass] + dx[pass] - 1) / dx[pass], n = w * bits + 7 >> 3;
            if(w <= 0) continue;
            byte[] b = new byte[n + 1], last = new byte[n + 1];
            for(int y = y0[pass]; y < height; y += dy[pass]) {
                inflate(b, n + 1);
                unfilter(b[0], b, last, n, size);
                unpack(b, w, all, (y * width + x0[pass]) * wanted, dx[pass] * wanted, kind);
                byte[] h = last;
                last = b;
                b = h;
            }
            progress(pass + 1, 8);
        }
        for(int y = 0; y < height; y++) rows.row(y, all, y * width * wanted);
    }

    /** Makes one byte of each sample, and alpha from the colour that is transparent */
    private void unpack(byte[] b, int w, byte[] out, int d, int step, int kind) throws IOException {
        int at = 1;
        if(depth < 8) {
            int mask = (1 << depth) - 1, scale = type == 3 ? 1 : 255 / mask, shift = 8 - depth;
            int clear = kind == RGBA ? big16(transparent) & mask : -1;
            for(; w > 0; w--, d += step) {
                int v = b[at] >> shift & mask;
                if((shift -= depth) < 0) {
                    shift = 8 - depth;
                    at++;
                }
                out[d] = (byte)(v * scale);
                if(kind != RGBA) continue;
                out[d + 1] = out[d + 2] = out[d];
                out[d + 3] = (byte)(v == clear ? 0 : 255);
            }
            return;
        }
        int bytes = depth >> 3;
        boolean grey = type != 2 && type != 6;
        for(; w > 0; w--, d += step) {
            int start = at;
            out[d] = b[at];
            at += bytes;
            if(!grey) {
                out[d + 1] = b[at];
                out[d + 2] = b[at + bytes];
                at += bytes * 2;
            }
            else if(kind == RGBA) out[d + 1] = out[d + 2] = out[d];
            if(type > 3) {
                out[d + 3] = b[at];
                at += bytes;
            }
            else if(kind == RGBA) {
                boolean same = true;
                for(int i = start, k = transparent; i < at; i += bytes, k += 2)
                    same &= (bytes == 2 ? (b[i] & 255) << 8 | b[i + 1] & 255 : b[i] & 255) == big16(k);
                out[d + 3] = (byte)(same ? 0 : 255);
            }
        }
    }

    /* ----- metadata ----- */

    private int end;

    /** Latin 1 up to a 0 byte or the end of the chunk; end is then behind it */
    private String string(int at, int to, String code) throws IOException {
        end = at;
        while(end < to && data[end] != 0) end++;
        return new String(data, at, end++ - at, code);
    }

    private String unpacked(int at, int to, String code) throws IOException {
        InflaterInputStream in = new InflaterInputStream(new ByteArrayInputStream(data, at, Math.max(0, to - at)));
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        byte[] b = new byte[512];
        int n;
        while((n = in.read(b)) > 0) o.write(b, 0, n);
        return new String(o.toByteArray(), code);
    }

    private String name(int at) throws IOException {
        return new String(data, at, 4, "ISO-8859-1");
    }

    IIOMetadata metadata(int index) throws IOException {
        Meta m = new Meta(Meta.PNG, false);
        Meta.add(m.root, "IHDR", "width=" + width + "|height=" + height + "|bitDepth=" + depth + "|colorType=" + TYPES[type] +
            "|compressionMethod=deflate|filterMethod=adaptive|interlaceMethod=" + (interlaced ? "adam7" : "none"));
        for(int at = 33; at + 12 <= length;) {
            int n = big32(at), c = at + 8;
            String name = name(at + 4);
            if(name.equals("IEND") || n < 0 || n > length - at - 12) break;
            try {
                if(!name.equals("IDAT")) chunk(m, name, c, n);
            }
            catch(IOException e) {
                warn("Error in chunk " + name);
            }
            at += n + 12;
        }
        return m.done();
    }

    private static IIOMetadataNode set(IIOMetadataNode n, String name, String value) {
        n.setAttribute(name, value);
        return n;
    }

    private void chunk(Meta m, String name, int c, int n) throws IOException {
        int to = c + n;
        String rgb = n >= 6 ? "red=" + big16(c) + "|green=" + big16(c + 2) + "|blue=" + big16(c + 4) : "";
        if(name.equals("PLTE")) {
            if(type != 3) return;
            IIOMetadataNode e = m.element(name);
            for(int i = 0; i < entries(); i++) Meta.add(e, "PLTEEntry", "index=" + i + (i < coloursLength ?
                "|red=" + get(c + 3 * i) + "|green=" + get(c + 3 * i + 1) + "|blue=" + get(c + 3 * i + 2) : "|red=0|green=0|blue=0"));
        }
        else if(name.equals("bKGD")) {
            if(type == 3) Meta.add(m.element(name), "bKGD_Palette", "index=" + get(c));
            else if(type == 0 || type == 4) Meta.add(m.element(name), "bKGD_Grayscale", "gray=" + big16(c));
            else Meta.add(m.element(name), "bKGD_RGB", rgb);
        }
        else if(name.equals("cHRM")) {
            String[] names = { "whitePointX", "whitePointY", "redX", "redY", "greenX", "greenY", "blueX", "blueY" };
            for(int i = 0; i < 8; i++) set(m.element(name), names[i], Integer.toString(big32(c + 4 * i)));
        }
        else if(name.equals("gAMA")) set(m.element(name), "value", Integer.toString(big32(c)));
        else if(name.equals("hIST")) {
            IIOMetadataNode e = m.element(name);
            for(int i = 0; i < n / 2; i++) Meta.add(e, "hISTEntry", "index=" + i + "|value=" + big16(c + 2 * i));
        }
        else if(name.equals("iCCP")) {
            IIOMetadataNode e = set(set(m.element(name), "profileName", string(c, to, "ISO-8859-1")), "compressionMethod", "deflate");
            e.setUserObject(bytes(end + 1, to));
        }
        else if(name.equals("iTXt")) {
            IIOMetadataNode e = Meta.add(null, "iTXtEntry", null);
            set(e, "keyword", string(c, to, "ISO-8859-1"));
            boolean packed = get(end) != 0;
            set(e, "compressionFlag", Meta.truth(packed));
            set(e, "compressionMethod", Integer.toString(get(end + 1)));
            set(e, "languageTag", string(end + 2, to, "ISO-8859-1"));
            set(e, "translatedKeyword", string(end, to, "UTF-8"));
            set(e, "text", packed ? unpacked(end, to, "UTF-8") : new String(data, end, to - end, "UTF-8"));
            m.element(name).appendChild(e);
        }
        else if(name.equals("pHYs")) {
            IIOMetadataNode e = m.element(name);
            set(e, "pixelsPerUnitXAxis", Integer.toString(big32(c)));
            set(e, "pixelsPerUnitYAxis", Integer.toString(big32(c + 4)));
            set(e, "unitSpecifier", get(c + 8) == 1 ? "meter" : "unknown");
        }
        else if(name.equals("sBIT")) {
            String[] names = type == 0 || type == 4 ? new String[] { "gray", "alpha" } : new String[] { "red", "green", "blue", "alpha" };
            IIOMetadataNode e = Meta.add(m.element(name), "sBIT_" + TYPES[type], null);
            for(int i = 0; i < names.length && i < n; i++) set(e, names[i], Integer.toString(get(c + i)));
        }
        else if(name.equals("sPLT")) {
            IIOMetadataNode e = set(m.element(name), "name", string(c, to, "ISO-8859-1"));
            int bits = get(end), at = end + 1, size = bits == 16 ? 10 : 6;
            set(e, "sampleDepth", Integer.toString(bits));
            for(int i = 0; at + size <= to; i++, at += size) Meta.add(e, "sPLTEntry", "index=" + i + (bits == 16 ?
                "|red=" + big16(at) + "|green=" + big16(at + 2) + "|blue=" + big16(at + 4) + "|alpha=" + big16(at + 6) :
                "|red=" + get(at) + "|green=" + get(at + 1) + "|blue=" + get(at + 2) + "|alpha=" + get(at + 3)) +
                "|frequency=" + big16(at + size - 2));
        }
        else if(name.equals("sRGB")) set(m.element(name), "renderingIntent", INTENTS[get(c) & 3]);
        else if(name.equals("tEXt")) {
            IIOMetadataNode e = set(Meta.add(null, "tEXtEntry", null), "keyword", string(c, to, "ISO-8859-1"));
            set(e, "value", end < to ? new String(data, end, to - end, "ISO-8859-1") : "");
            m.element(name).appendChild(e);
        }
        else if(name.equals("tIME")) {
            IIOMetadataNode e = set(m.element(name), "year", Integer.toString(big16(c)));
            String[] names = { "month", "day", "hour", "minute", "second" };
            for(int i = 0; i < 5; i++) set(e, names[i], Integer.toString(get(c + 2 + i)));
        }
        else if(name.equals("tRNS")) {
            if(type == 3) {
                IIOMetadataNode e = Meta.add(m.element(name), "tRNS_Palette", null);
                for(int i = 0; i < n; i++) Meta.add(e, "tRNS_PaletteEntry", "index=" + i + "|alpha=" + get(c + i));
            }
            else if(type == 0) Meta.add(m.element(name), "tRNS_Grayscale", "gray=" + big16(c));
            else if(type == 2) Meta.add(m.element(name), "tRNS_RGB", rgb);
        }
        else if(name.equals("zTXt")) {
            IIOMetadataNode e = set(set(Meta.add(null, "zTXtEntry", null), "keyword", string(c, to, "ISO-8859-1")), "compressionMethod", "deflate");
            set(e, "text", unpacked(end + 1, to, "ISO-8859-1"));
            m.element(name).appendChild(e);
        }
        else Meta.add(m.element("UnknownChunks"), "UnknownChunk", "type=" + name).setUserObject(bytes(c, to));
    }

    static final String[] INTENTS = { "Perceptual", "Relative colorimetric", "Saturation", "Absolute colorimetric" };

    private byte[] bytes(int from, int to) {
        byte[] b = new byte[Math.max(0, to - from)];
        System.arraycopy(data, from, b, 0, b.length);
        return b;
    }
}

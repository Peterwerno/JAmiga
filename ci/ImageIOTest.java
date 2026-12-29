import java.awt.*;
import java.awt.color.ColorSpace;
import java.awt.image.*;
import java.io.*;
import java.util.*;
import java.util.zip.*;
import javax.imageio.*;
import javax.imageio.event.*;
import javax.imageio.metadata.*;
import javax.imageio.plugins.jpeg.*;
import javax.imageio.spi.*;
import javax.imageio.stream.*;
import org.w3c.dom.*;

/**
 * Tests javax.imageio. The output must be the same as with Sun's JDK 8 (the
 * workflow compares them); the pictures are made here, byte by byte.
 *
 * ImageIOTest                all but JPEG files, whose decoder needs a real system
 * ImageIOTest files [dir]    writes files, JPEG too
 * ImageIOTest check [dir]    reads them (with the JDK) and says how good they are
 * ImageIOTest compare        compares with the lines of the JDK in examples.jar, then "jpeg"
 * ImageIOTest jpeg           reads and writes JPEG in memory, for the Amiga
 */
public class ImageIOTest {

    static final int W = 13, H = 9;

    static void int32(OutputStream o, int v) throws IOException { o.write(v >> 24); o.write(v >> 16); o.write(v >> 8); o.write(v); }
    static byte[] latin(String s) throws IOException { return s.getBytes("ISO-8859-1"); }

    static void chunk(OutputStream o, String type, byte[] b) throws IOException {
        int32(o, b.length);
        CRC32 c = new CRC32();
        c.update(latin(type)); c.update(b);
        o.write(latin(type)); o.write(b);
        int32(o, (int)c.getValue());
    }

    static int sample(int x, int y, int k) { return k == 3 ? x * 20 & 255 : (x * (17 + k * 5) + y * (29 - k * 7)) & 255; }

    /** The rows of one pass with each kind of filter */
    static void rows(OutputStream o, int depth, int bands, int x0, int y0, int dx, int dy, int max) throws IOException {
        int w = (W - x0 + dx - 1) / dx, h = (H - y0 + dy - 1) / dy;
        if(w <= 0 || h <= 0) return;
        int n = (w * bands * depth + 7) / 8, bpp = Math.max(1, bands * depth / 8);
        byte[] last = new byte[n];
        for(int y = 0; y < h; y++) {
            byte[] row = new byte[n];
            for(int x = 0; x < w; x++) for(int k = 0; k < bands; k++) {
                int v = sample(x0 + x * dx, y0 + y * dy, bands == 2 && k == 1 ? 3 : k), i = x * bands + k;
                if(depth == 16) { row[2 * i] = (byte)v; row[2 * i + 1] = (byte)(v * 3); }
                else if(depth == 8) row[i] = (byte)(v % max);
                else row[i * depth / 8] |= (v >> (8 - depth)) % max << (8 - depth - i * depth % 8);
            }
            int f = y % 5;
            o.write(f);
            for(int i = 0; i < n; i++) {
                int a = i >= bpp ? row[i - bpp] & 255 : 0, b = last[i] & 255, c = i >= bpp ? last[i - bpp] & 255 : 0;
                int p = a + b - c, pa = Math.abs(p - a), pb = Math.abs(p - b), pc = Math.abs(p - c);
                int q = f == 0 ? 0 : f == 1 ? a : f == 2 ? b : f == 3 ? (a + b) / 2 : pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
                o.write(row[i] - q);
            }
            last = row;
        }
    }

    static byte[] png(int depth, int type, boolean interlace, Object[] chunks) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream(), h = new ByteArrayOutputStream(), d = new ByteArrayOutputStream();
        o.write(latin("\u0089PNG\r\n\u001A\n"));
        int32(h, W); int32(h, H); h.write(depth); h.write(type); h.write(0); h.write(0); h.write(interlace ? 1 : 0);
        chunk(o, "IHDR", h.toByteArray());
        for(int i = 0; i < chunks.length; i += 2) chunk(o, (String)chunks[i], (byte[])chunks[i + 1]);
        DeflaterOutputStream z = new DeflaterOutputStream(d);
        int bands = type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 1, max = type == 3 ? 16 : 256;
        if(depth < 8 && type == 3) max = 1 << depth;
        if(!interlace) rows(z, depth, bands, 0, 0, 1, 1, max);
        else {
            rows(z, depth, bands, 0, 0, 8, 8, max); rows(z, depth, bands, 4, 0, 8, 8, max); rows(z, depth, bands, 0, 4, 4, 8, max);
            rows(z, depth, bands, 2, 0, 4, 4, max); rows(z, depth, bands, 0, 2, 2, 4, max); rows(z, depth, bands, 1, 0, 2, 2, max);
            rows(z, depth, bands, 0, 1, 1, 2, max);
        }
        z.finish();
        byte[] b = d.toByteArray(), b1 = new byte[b.length / 2], b2 = new byte[b.length - b1.length];
        System.arraycopy(b, 0, b1, 0, b1.length);
        System.arraycopy(b, b1.length, b2, 0, b2.length);
        chunk(o, "IDAT", b1);
        chunk(o, "IDAT", b2);
        chunk(o, "IEND", new byte[0]);
        return o.toByteArray();
    }

    static byte[] bytes(int[] v) { byte[] b = new byte[v.length]; for(int i = 0; i < b.length; i++) b[i] = (byte)v[i]; return b; }
    static byte[] ints(int[] v) throws IOException { ByteArrayOutputStream o = new ByteArrayOutputStream(); for(int i = 0; i < v.length; i++) int32(o, v[i]); return o.toByteArray(); }
    static final int[] COLOURS = { 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 250, 200, 90, 255, 255, 255,
        9, 8, 7, 60, 50, 40, 100, 200, 30, 250, 240, 230, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18 };

    static byte[] join(byte[] a, byte[] b) { byte[] c = new byte[a.length + b.length]; System.arraycopy(a, 0, c, 0, a.length); System.arraycopy(b, 0, c, a.length, b.length); return c; }
    static byte[] pack(String s) throws IOException { ByteArrayOutputStream o = new ByteArrayOutputStream(); DeflaterOutputStream z = new DeflaterOutputStream(o); z.write(s.getBytes("UTF-8")); z.finish(); return o.toByteArray(); }

    /** All chunks with information */
    static Object[] info() throws IOException {
        return new Object[] {
            "cHRM", ints(new int[] { 31270, 32900, 64000, 33000, 30000, 60000, 15000, 6000 }), "gAMA", ints(new int[] { 45455 }),
            "sBIT", bytes(new int[] { 5, 6, 5 }), "sRGB", bytes(new int[] { 1 }), "bKGD", bytes(new int[] { 0, 10, 0, 20, 0, 30 }),
            "pHYs", join(ints(new int[] { 2835, 1417 }), bytes(new int[] { 1 })), "tIME", bytes(new int[] { 7, 234, 12, 29, 10, 11, 12 }),
            "tEXt", latin("Title\0Test picture"), "tEXt", latin("Author\0J\u00FCrgen"),
            "zTXt", join(latin("Comment\0\0"), pack("Packed text")), "iTXt", join(latin("Name\0\1\0de\0Name\0"), pack("\u00DCbung")),
            "iTXt", latin("Plain\0\0\0en\0\0not packed"), "teSt", bytes(new int[] { 1, 2, 3 })
        };
    }


    /** Packs with codes of growing width; no reuse of strings, so it is simple */
    static void lzw(OutputStream o, byte[] px, int bits) throws IOException {
        o.write(bits);
        ByteArrayOutputStream d = new ByteArrayOutputStream();
        int clear = 1 << bits, acc = 0, n = 0, width = bits + 1, next = clear + 2, prefix = -1;
        int[][] table = new int[4096][];
        int[] codes = new int[px.length * 2 + 8];
        java.util.Hashtable t = new java.util.Hashtable();
        acc = clear; n = width;
        for(int i = 0; i <= px.length; i++) {
            int emit = -1;
            if(i == px.length) emit = prefix;
            else if(prefix < 0) { prefix = px[i] & 255; continue; }
            else {
                Integer key = new Integer(prefix << 8 | px[i] & 255), c = (Integer)t.get(key);
                if(c != null) { prefix = c.intValue(); continue; }
                emit = prefix;
                t.put(key, new Integer(next));
                prefix = px[i] & 255;
            }
            acc |= emit << n; n += width;
            while(n >= 8) { d.write(acc); acc >>>= 8; n -= 8; }
            if(i < px.length && next++ == 1 << width && width < 12) width++;
        }
        acc |= clear + 1 << n; n += width;
        while(n > 0) { d.write(acc); acc >>>= 8; n -= 8; }
        byte[] b = d.toByteArray();
        for(int i = 0; i < b.length; i += 255) { int k = Math.min(255, b.length - i); o.write(k); o.write(b, i, k); }
        o.write(0);
    }

    static void frame(OutputStream o, int x, int y, int w, int h, int flags, byte[] table, int mul) throws IOException {
        o.write(','); o.write(bytes(new int[] { x, 0, y, 0, w, 0, h, 0, flags })); if(table != null) o.write(table);
        byte[] px = new byte[w * h];
        int p = 0;
        int[] start = (flags & 64) != 0 ? new int[] { 0, 4, 2, 1 } : new int[] { 0 }, step = (flags & 64) != 0 ? new int[] { 8, 8, 4, 2 } : new int[] { 1 };
        for(int k = 0; k < start.length; k++) for(int yy = start[k]; yy < h; yy += step[k]) for(int xx = 0; xx < w; xx++) px[p++] = (byte)(xx * mul / 3 + yy & 3);
        lzw(o, px, 2);
    }

    static byte[] gif() throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        o.write(latin("GIF89a"));
        o.write(bytes(new int[] { 24, 0, 20, 0, 0xF1, 2, 49, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255 }));
        o.write(bytes(new int[] { 0x21, 0xFF, 11 })); o.write(latin("NETSCAPE2.0")); o.write(bytes(new int[] { 3, 1, 5, 0, 0 }));
        o.write(bytes(new int[] { 0x21, 0xFE, 5 })); o.write(latin("Hello")); o.write(0);
        o.write(bytes(new int[] { 0x21, 0xF9, 4, 0, 10, 0, 0, 0 }));
        frame(o, 0, 0, 24, 20, 0, null, 2);
        o.write(bytes(new int[] { 0x21, 0xF9, 4, 5, 20, 0, 1, 0 }));
        frame(o, 3, 4, 17, 13, 0x40 | 0x80 | 1, bytes(new int[] { 9, 8, 7, 60, 50, 40, 100, 200, 30, 250, 240, 230 }), 5);
        o.write(bytes(new int[] { 0x21, 0xF9, 4, 8, 0, 0, 0, 0 }));
        frame(o, 1, 1, 3, 2, 0, null, 3);
        o.write(';');
        return o.toByteArray();
    }

    static void le16(OutputStream o, int v) throws IOException { o.write(v); o.write(v >> 8); }
    static void le32(OutputStream o, int v) throws IOException { le16(o, v); le16(o, v >> 16); }

    static byte[] bmp(int bits, int compression, boolean topDown) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream(), p = new ByteArrayOutputStream(), d = new ByteArrayOutputStream();
        int colours = bits <= 8 ? bits == 1 ? 2 : 6 : 0;
        for(int i = 0; i < colours; i++) { p.write(COLOURS[3 * i + 2]); p.write(COLOURS[3 * i + 1]); p.write(COLOURS[3 * i]); p.write(0); }
        if(compression == 3) { le32(p, bits == 16 ? 0xF800 : 0xFF0000); le32(p, bits == 16 ? 0x7E0 : 0xFF00); le32(p, bits == 16 ? 31 : 255); }
        for(int i = 0; i < H; i++) {
            int y = topDown ? i : H - 1 - i, max = bits == 1 ? 2 : 6, start = d.size();
            if(compression == 1 || compression == 2) {
                // Rows: runs, then single ones
                int x = 0;
                while(x < 6) { int c = sample(y, x, 0) % max; d.write(3); d.write(compression == 2 ? c << 4 | c + 1 : c); x += 3; }
                int n = W - x;
                if(y == 3) { d.write(0); d.write(2); d.write(2); d.write(0); n -= 2; x += 2; }
                d.write(0); d.write(n);
                int s = d.size();
                if(compression == 1) for(; x < W; x++) d.write(sample(x, y, 0) % max);
                else for(; x < W; x += 2) d.write(sample(x, y, 0) % max << 4 | (x + 1 < W ? sample(x + 1, y, 0) % max : 0));
                if((d.size() - s & 1) != 0) d.write(0);
                d.write(0); d.write(i == H - 1 ? 1 : 0);
                continue;
            }
            int acc = 0, n = 0;
            for(int x = 0; x < W; x++) {
                int r = sample(x, y, 0), g = sample(x, y, 1), b = sample(x, y, 2);
                if(bits == 24 || bits == 32) { d.write(b); d.write(g); d.write(r); if(bits == 32) d.write(0); }
                else if(bits == 16) le16(d, compression == 3 ? r >> 3 << 11 | g >> 2 << 5 | b >> 3 : r >> 3 << 10 | g >> 3 << 5 | b >> 3);
                else { acc = acc << bits | r % max; n += bits; if(n == 8) { d.write(acc); n = 0; acc = 0; } }
            }
            if(n > 0) d.write(acc << 8 - n);
            while((d.size() - start & 3) != 0) d.write(0);
        }
        o.write(latin("BM")); le32(o, 54 + p.size() + d.size()); le32(o, 0); le32(o, 54 + p.size());
        le32(o, 40); le32(o, W); le32(o, topDown ? -H : H); le16(o, 1); le16(o, bits); le32(o, compression); le32(o, d.size());
        le32(o, 2835); le32(o, 1417); le32(o, colours); le32(o, 0);
        o.write(p.toByteArray()); o.write(d.toByteArray());
        return o.toByteArray();
    }

    /* ----- what is printed ----- */

    /** The JDK has errors in its BMP reader, so what it does there is not looked at */
    static final boolean JDK = System.getProperty("java.vm.name").indexOf("OpenJDK") >= 0 || System.getProperty("java.vm.name").indexOf("HotSpot") >= 0;

    /** With "compare": the lines of the JDK, which are in the JAR */
    static BufferedReader expected;
    static int lines, wrong;

    static void print(String s) {
        if(expected == null) { System.out.println(s); return; }
        BufferedReader mine = new BufferedReader(new StringReader(s));
        try {
            for(String l = mine.readLine(); l != null; l = mine.readLine()) {
                String e = expected.readLine();
                if(!l.equals(e)) { wrong++; System.out.println("JAmiga: " + l); System.out.println("JDK:    " + e); }
                if(++lines % 100 == 0) System.out.println(lines + " lines, " + wrong + " wrong");
            }
        } catch(IOException e) { throw new Error(e.toString()); }
    }


    static boolean colour(BufferedImage im) { return im.getColorModel() instanceof IndexColorModel || im.getRaster().getNumBands() > 1; }

    /** The pixels: grey as it is in memory (the JDK has other colours for it), others as RGB */
    static String sum(BufferedImage im) {
        int w = im.getWidth(), h = im.getHeight(), n = 0;
        boolean grey = im.getType() == BufferedImage.TYPE_BYTE_GRAY || im.getRaster().getNumBands() < 3 && !(im.getColorModel() instanceof IndexColorModel);
        for(int y = 0; y < h; y++) for(int x = 0; x < w; x++) n = n * 31 + (grey ? im.getRaster().getSample(x, y, 0) : im.getRGB(x, y));
        return w + "x" + h + " " + Integer.toHexString(n);
    }

    static String error(Throwable e) { return e.getClass().getName(); }

    static void tree(Node n, String in) {
        StringBuffer b = new StringBuffer(in + n.getNodeName());
        NamedNodeMap a = n.getAttributes();
        for(int i = 0; i < a.getLength(); i++) b.append(" " + a.item(i).getNodeName() + "=" + a.item(i).getNodeValue());
        Object u = ((IIOMetadataNode)n).getUserObject();
        if(u instanceof byte[]) {
            b.append(" {");
            for(int i = 0; i < ((byte[])u).length; i++) b.append(((byte[])u)[i] + " ");
            b.append("}");
        }
        else if(u instanceof Number || u instanceof String) b.append(" {" + u + "}");
        else if(u != null) b.append(" {" + u.getClass().getName() + "}");
        StringBuffer c = new StringBuffer();
        for(int i = 0; i < b.length(); i++) if(b.charAt(i) < 127) c.append(b.charAt(i)); else c.append("<" + (int)b.charAt(i) + ">");
        print(c.toString());
        for(Node k = n.getFirstChild(); k != null; k = k.getNextSibling()) tree(k, in + " ");
    }

    static void meta(IIOMetadata m, boolean standard) {
        if(m == null) { print("none"); return; }
        print("read only " + m.isReadOnly() + ", standard " + m.isStandardMetadataFormatSupported());
        String[] s = m.getMetadataFormatNames();
        for(int i = 0; i < s.length; i++) if(standard || i == 0) tree(m.getAsTree(s[i]), "");
    }

    static ImageReader reader(byte[] b, ImageInputStream[] in) throws IOException {
        in[0] = new MemoryCacheImageInputStream(new ByteArrayInputStream(b));
        Iterator i = ImageIO.getImageReaders(in[0]);
        if(!i.hasNext()) return null;
        ImageReader r = (ImageReader)i.next();
        r.setInput(in[0]);
        return r;
    }

    static ImageReader reader(byte[] b) throws IOException { return reader(b, new ImageInputStream[1]); }

    /** Reads a picture in each way */
    static void show(String name, byte[] b, boolean standard) throws IOException {
        print("===== " + name);
        BufferedImage im = ImageIO.read(new ByteArrayInputStream(b));
        print("read " + sum(im));
        ImageReader r = reader(b);
        print(r.getOriginatingProvider().getFormatNames()[0] + " " + r.isIgnoringMetadata() + " " + r.isSeekForwardOnly());
        IIOMetadata s = r.getStreamMetadata();
        if(s != null) { print("stream"); meta(s, standard); }
        int n = r.getNumImages(true);
        for(int i = 0; i < n; i++) {
            print("--- " + i + " " + r.getWidth(i) + "x" + r.getHeight(i) + " " + r.getAspectRatio(i) + " " + sum(r.read(i)));
            meta(r.getImageMetadata(i), standard);
        }
        try { r.read(n); print("no exception"); } catch(IndexOutOfBoundsException e) { print("IndexOutOfBoundsException"); }
        ImageReadParam p = r.getDefaultReadParam();
        p.setSourceRegion(new Rectangle(1, 1, 100, 100));
        print("region " + sum(r.read(0, p)));
        p.setSourceSubsampling(3, 2, 1, 0);
        print("subsampled " + sum(r.read(0, p)));
        p.setDestinationOffset(new Point(2, 1));
        im = r.read(0, p);
        print("offset " + im.getWidth() + "x" + im.getHeight());
        p.setSourceRegion(null);
        int[] types = { BufferedImage.TYPE_INT_RGB, BufferedImage.TYPE_INT_ARGB, BufferedImage.TYPE_3BYTE_BGR, BufferedImage.TYPE_4BYTE_ABGR, BufferedImage.TYPE_USHORT_565_RGB };
        for(int i = 0; i < types.length && colour(ImageIO.read(new ByteArrayInputStream(b))); i++) {
            im = new BufferedImage(6, 5, types[i]);
            // (the JDK does not add or drop alpha)
            if(im.getRaster().getNumBands() != ImageIO.read(new ByteArrayInputStream(b)).getRaster().getNumBands()) continue;
            p.setDestination(im);
            p.setDestinationOffset(new Point(1 - i, i - 2));
            print("into " + types[i] + " " + (r.read(0, p) == im) + " " + (types[i] == BufferedImage.TYPE_USHORT_565_RGB ? "" : sum(im)));
        }
        r.dispose();
    }

    /* ----- the tests ----- */

    static byte[] some(int n) { byte[] b = new byte[n]; for(int i = 0; i < n; i++) b[i] = (byte)(i * 37 + (i >> 3)); return b; }

    static void input(String name, ImageInputStream in) throws IOException {
        print("----- " + name);
        print(in.isCached() + " " + in.getByteOrder() + " " + in.getStreamPosition() + " " + in.getBitOffset() + " " + in.getFlushedPosition());
        print(in.read() + " " + in.readByte() + " " + in.readUnsignedByte() + " " + in.readShort() + " " + in.readUnsignedShort() + " " + (int)in.readChar() + " " + in.readInt() + " " + in.readUnsignedInt() + " " + in.readLong() + " " + Float.floatToIntBits(in.readFloat()) + " " + Double.doubleToLongBits(in.readDouble()));
        in.setByteOrder(java.nio.ByteOrder.LITTLE_ENDIAN);
        print(in.readShort() + " " + in.readUnsignedShort() + " " + (int)in.readChar() + " " + in.readInt() + " " + in.readUnsignedInt() + " " + in.readLong() + " " + Float.floatToIntBits(in.readFloat()) + " " + Double.doubleToLongBits(in.readDouble()));
        in.mark();
        print(in.readBit() + " " + in.readBits(5) + " " + in.getBitOffset() + " " + in.readBits(13) + " " + in.getStreamPosition() + " " + in.getBitOffset() + " " + in.readBits(47));
        in.setBitOffset(3);
        in.mark();
        print(in.readBits(2) + " " + in.read() + " " + in.getBitOffset());
        in.reset();
        print(in.getStreamPosition() + " " + in.getBitOffset());
        in.reset();
        print(in.getStreamPosition() + " " + in.getBitOffset());
        in.reset();
        print("without a mark " + in.getStreamPosition());
        short[] s = new short[5]; in.readFully(s, 1, 3); int[] i = new int[4]; in.readFully(i, 0, 3); char[] c = new char[3]; in.readFully(c, 0, 3);
        long[] l = new long[2]; in.readFully(l, 0, 2); float[] f = new float[2]; in.readFully(f, 0, 2); double[] d = new double[2]; in.readFully(d, 0, 2);
        print(s[0] + " " + s[1] + " " + s[3] + " " + i[2] + " " + (int)c[1] + " " + l[1] + " " + Float.floatToIntBits(f[1]) + " " + Double.doubleToLongBits(d[1]));
        IIOByteBuffer b = new IIOByteBuffer(new byte[1], 0, 1);
        in.readBytes(b, 10);
        print(b.getLength() + " " + b.getData()[b.getOffset() + 9] + " " + in.getStreamPosition());
        print(in.skipBytes(20) + " " + in.skipBytes(20L) + " " + in.getStreamPosition());
        in.seek(300);
        print(in.read(new byte[1000]) + " " + in.read(new byte[1]) + " " + in.read() + " " + in.getStreamPosition());
        try { in.readInt(); print("?"); } catch(EOFException e) { print("EOFException"); }
        try { in.readBit(); print("?"); } catch(EOFException e) { print("EOFException"); }
        in.seek(50);
        in.flushBefore(40);
        print(in.getFlushedPosition() + " " + in.read());
        try { in.seek(39); print("?"); } catch(IndexOutOfBoundsException e) { print("IndexOutOfBoundsException"); }
        try { in.flushBefore(100); print("?"); } catch(IndexOutOfBoundsException e) { print("IndexOutOfBoundsException"); }
        in.seek(395);
        print("line " + (in.readLine() != null) + " " + in.readLine());
        in.close();
        try { in.read(); print("?"); } catch(IOException e) { print("closed"); }
        try { in.close(); print("?"); } catch(IOException e) { print("closed"); }
    }

    static void output(String name, ImageOutputStream o) throws IOException {
        print("----- " + name);
        o.write(1); o.writeByte(2); o.writeBoolean(true); o.writeShort(0x1234); o.writeChar('x'); o.writeInt(0x12345678); o.writeLong(0x123456789ABCDEFL);
        o.writeFloat(1.5F); o.writeDouble(-2.25); o.writeUTF("J\u00FCrgen"); o.writeBytes("abc"); o.writeChars("de");
        o.setByteOrder(java.nio.ByteOrder.LITTLE_ENDIAN);
        o.writeShort(0x1234); o.writeInt(0x12345678); o.writeLong(0x123456789ABCDEFL); o.writeDouble(3);
        o.writeShorts(new short[] { 1, 2, 3 }, 1, 2); o.writeInts(new int[] { 4, 5 }, 0, 2); o.writeChars(new char[] { 'a', 'b' }, 0, 2);
        o.writeLongs(new long[] { 6 }, 0, 1); o.writeFloats(new float[] { 7 }, 0, 1); o.writeDoubles(new double[] { 8 }, 0, 1);
        o.writeBit(1); o.writeBits(5, 4);
        print(o.getStreamPosition() + " " + o.getBitOffset() + " " + o.length());
        o.writeBits(0x123456789AL, 39); o.writeBits(3, 3);
        print(o.getStreamPosition() + " " + o.getBitOffset());
        o.write(9);
        o.seek(4); o.write(99);
        o.seek(5); o.writeBits(1, 3);
        o.seek(0);
        byte[] b = new byte[500];
        int n = 0, k;
        while((k = o.read(b, n, 500 - n)) > 0) n += k;
        StringBuffer t = new StringBuffer();
        for(int i = 0; i < n; i++) t.append(b[i] + " ");
        print(n + ": " + t);
        o.seek(n + 10); o.write(5);
        print(o.length() + " " + o.getStreamPosition());
        o.flush();
        print("flushed " + o.getFlushedPosition());
        o.close();
    }

    static void streams() throws IOException {
        print("===== streams");
        byte[] b = some(400);
        input("memory", new MemoryCacheImageInputStream(new ByteArrayInputStream(b)));
        input("cache file", new FileCacheImageInputStream(new ByteArrayInputStream(b), new File(".")));
        File f = new File("imageio.tmp");
        FileOutputStream o = new FileOutputStream(f);
        o.write(b);
        o.close();
        input("file", new FileImageInputStream(f));
        input("open file", ImageIO.createImageInputStream(new RandomAccessFile(f, "r")));
        f.delete();
        ByteArrayOutputStream a = new ByteArrayOutputStream();
        output("memory", new MemoryCacheImageOutputStream(a));
        print("written " + a.size());
        a = new ByteArrayOutputStream();
        output("cache file", new FileCacheImageOutputStream(a, null));
        print("written " + a.size());
        output("file", ImageIO.createImageOutputStream(f));
        print("written " + f.length());
        f.delete();
        print(ImageIO.createImageInputStream("text") + " " + ImageIO.createImageOutputStream("text") + " " + ImageIO.createImageInputStream(new File("not there")));
    }

    static void params() {
        print("===== parameters");
        ImageReadParam p = new ImageReadParam();
        print(p.getSourceRegion() + " " + p.getSourceXSubsampling() + " " + p.getSubsamplingYOffset() + " " + p.getSourceBands() + " " + p.getDestinationOffset() + " " + p.canSetSourceRenderSize() + " " + p.getSourceMaxProgressivePass() + " " + p.hasController());
        Object[] bad = { new Rectangle(0, 0, 0, 5), new Rectangle(-1, 0, 5, 5) };
        for(int i = 0; i < 2; i++) try { p.setSourceRegion((Rectangle)bad[i]); print("?"); } catch(IllegalArgumentException e) { print("bad region"); }
        int[][] steps = { { 0, 1, 0, 0 }, { 1, 1, 1, 0 }, { 2, 2, -1, 0 } };
        for(int i = 0; i < 3; i++) try { p.setSourceSubsampling(steps[i][0], steps[i][1], steps[i][2], steps[i][3]); print("?"); } catch(IllegalArgumentException e) { print("bad steps"); }
        p.setSourceRegion(new Rectangle(0, 0, 2, 2));
        try { p.setSourceSubsampling(4, 4, 3, 3); print("?"); } catch(IllegalStateException e) { print("nothing left"); }
        int[][] bands = { { 1, 1 }, { -1 }, {} };
        for(int i = 0; i < 3; i++) try { p.setSourceBands(bands[i]); print("ok " + p.getSourceBands().length); } catch(IllegalArgumentException e) { print("bad bands"); }
        try { p.setSourceProgressivePasses(-1, 2); print("?"); } catch(IllegalArgumentException e) { print("bad passes"); }
        p.setSourceProgressivePasses(2, 3);
        print(p.getSourceMinProgressivePass() + " " + p.getSourceMaxProgressivePass() + " " + p.getSourceNumProgressivePasses());
        ImageWriter w = (ImageWriter)ImageIO.getImageWritersByFormatName("jpeg").next();
        ImageWriteParam q = w.getDefaultWriteParam();
        print(q.canWriteCompressed() + " " + q.canWriteProgressive() + " " + q.canWriteTiles() + " " + q.getCompressionMode() + " " + q.getCompressionTypes()[0] + " " + q.getProgressiveMode());
        try { q.getCompressionQuality(); print("?"); } catch(IllegalStateException e) { print("not explicit"); }
        q.setCompressionMode(ImageWriteParam.MODE_EXPLICIT);
        print(q.getCompressionQuality() + " " + q.getCompressionType() + " " + q.isCompressionLossless() + " " + q.getCompressionQualityValues().length + " " + q.getCompressionQualityDescriptions()[1]);
        q.setCompressionQuality(.3F);
        print("" + q.getCompressionQuality());
        try { q.setCompressionQuality(1.1F); print("?"); } catch(IllegalArgumentException e) { print("bad quality"); }
        try { q.setTilingMode(1); print("?"); } catch(UnsupportedOperationException e) { print("no tiles"); }
        try { w.write(new BufferedImage(1, 1, 1)); print("?"); } catch(IllegalStateException e) { print("no output"); } catch(IOException e) { print("?"); }
        try { w.setOutput("text"); print("?"); } catch(IllegalArgumentException e) { print("bad output"); }
        ImageWriteParam n = new ImageWriteParam(Locale.GERMAN);
        print(n.canWriteCompressed() + " " + n.canWriteProgressive() + " " + n.canOffsetTiles() + " " + n.getLocale());
        try { n.getCompressionMode(); print("?"); } catch(UnsupportedOperationException e) { print("not compressed"); }
        print(JPEGQTable.K1Luminance.getTable()[63] + " " + JPEGQTable.K2Div2Chrominance.getTable()[0] + " " + JPEGHuffmanTable.StdACChrominance.getValues().length);
    }

    static void types() {
        print("===== types");
        int[] t = { BufferedImage.TYPE_INT_RGB, BufferedImage.TYPE_INT_ARGB, BufferedImage.TYPE_INT_ARGB_PRE, BufferedImage.TYPE_INT_BGR, BufferedImage.TYPE_3BYTE_BGR, BufferedImage.TYPE_4BYTE_ABGR, BufferedImage.TYPE_BYTE_GRAY };
        for(int i = 0; i < t.length; i++) {
            ImageTypeSpecifier s = ImageTypeSpecifier.createFromBufferedImageType(t[i]);
            BufferedImage im = s.createBufferedImage(3, 2);
            print(t[i] + " " + s.getBufferedImageType() + " " + s.getNumBands() + " " + s.getBitsPerBand(0) + " " + im.getType() + " " + im.getWidth() + " " + s.getSampleModel(5, 4).getWidth() + " " + s.equals(new ImageTypeSpecifier(im)) + " " + s.getColorModel().hasAlpha());
        }
        ColorSpace c = ColorSpace.getInstance(ColorSpace.CS_sRGB);
        ImageTypeSpecifier s = ImageTypeSpecifier.createInterleaved(c, new int[] { 0, 1, 2 }, DataBuffer.TYPE_BYTE, false, false);
        print(s.getBufferedImageType() + " " + s.getNumBands() + " " + s.createBufferedImage(2, 2).getRaster().getNumBands());
        s = ImageTypeSpecifier.createPacked(c, 0xFF0000, 0xFF00, 0xFF, 0xFF000000, DataBuffer.TYPE_INT, false);
        print(s.getBufferedImageType() + " " + s.equals(ImageTypeSpecifier.createFromBufferedImageType(2)));
        byte[] r = { 0, 1, 2, 3 };
        s = ImageTypeSpecifier.createIndexed(r, r, r, null, 2, DataBuffer.TYPE_BYTE);
        print(s.getNumBands() + " " + s.getColorModel().getPixelSize());
        s = ImageTypeSpecifier.createGrayscale(8, DataBuffer.TYPE_BYTE, false);
        print(s.getNumBands() + " " + s.getBufferedImageType());
        try { ImageTypeSpecifier.createFromBufferedImageType(0); print("?"); } catch(IllegalArgumentException e) { print("bad type"); }
        try { s.createBufferedImage(0, 1); print("?"); } catch(IllegalArgumentException e) { print("bad size"); }
    }

    /** A plug-in as a program can have it */
    public static class OwnSpi extends ImageReaderSpi {
        public OwnSpi() { super("me", "2", new String[] { "own" }, new String[] { "ow", "own" }, new String[] { "image/x-own" }, "Own", STANDARD_INPUT_TYPE, null, false, null, null, null, null, false, null, null, null, null); }
        public boolean canDecodeInput(Object o) throws IOException { ImageInputStream i = (ImageInputStream)o; i.mark(); int c = i.read(); i.reset(); return c == '#'; }
        public String getDescription(Locale l) { return "own"; }
        public ImageReader createReaderInstance(Object o) { return new Own(this); }
        public void onRegistration(ServiceRegistry r, Class c) { print("registered as " + c.getName()); }
        public void onDeregistration(ServiceRegistry r, Class c) { print("no longer registered"); }
    }

    static class Own extends ImageReader {
        Own(ImageReaderSpi s) { super(s); }
        public int getNumImages(boolean b) { return 1; }
        public int getWidth(int i) { return 4; }
        public int getHeight(int i) { return 3; }
        public Iterator getImageTypes(int i) {
            ArrayList l = new ArrayList();
            l.add(ImageTypeSpecifier.createFromBufferedImageType(BufferedImage.TYPE_INT_RGB));
            l.add(ImageTypeSpecifier.createFromBufferedImageType(BufferedImage.TYPE_INT_BGR));
            return l.iterator();
        }
        public IIOMetadata getStreamMetadata() { return null; }
        public IIOMetadata getImageMetadata(int i) { return null; }
        public BufferedImage read(int i, ImageReadParam p) throws IOException {
            BufferedImage im = getDestination(p, getImageTypes(i), 4, 3);
            checkReadParamBandSettings(p, 3, im.getSampleModel().getNumBands());
            Rectangle a = new Rectangle(), b = new Rectangle();
            computeRegions(p, 4, 3, im, a, b);
            print("from " + a + " to " + b);
            return im;
        }
    }

    static boolean has(String[] list, String name) { return Arrays.asList(list).contains(name); }

    static void registry() throws IOException {
        print("===== registry");
        String[] names = { "png", "PNG", "jpg", "JPEG", "gif", "bmp", "BMP" }, types = { "image/png", "image/x-png", "image/jpeg", "image/gif", "image/bmp" }, suffixes = { "png", "jpg", "jpeg", "gif", "bmp" };
        for(int i = 0; i < names.length; i++) print(names[i] + " " + has(ImageIO.getReaderFormatNames(), names[i]) + " " + ImageIO.getImageReadersByFormatName(names[i]).hasNext());
        for(int i = 0; i < types.length; i++) print(types[i] + " " + has(ImageIO.getReaderMIMETypes(), types[i]) + " " + ImageIO.getImageReadersByMIMEType(types[i]).hasNext());
        for(int i = 0; i < suffixes.length; i++) print(suffixes[i] + " " + ImageIO.getImageReadersBySuffix(suffixes[i]).hasNext());
        String[] out = { "png", "jpeg", "bmp", "tga" };
        for(int i = 0; i < out.length; i++) print(out[i] + " " + has(ImageIO.getWriterFormatNames(), out[i]) + " " + ImageIO.getImageWritersByFormatName(out[i]).hasNext());
        try { ImageIO.getImageReadersByFormatName(null); print("?"); } catch(IllegalArgumentException e) { print("no name"); }
        ImageReader r = (ImageReader)ImageIO.getImageReadersByFormatName("png").next();
        ImageWriter w = ImageIO.getImageWriter(r);
        print(w.getOriginatingProvider().getFormatNames()[0] + " " + ImageIO.getImageReader(w).getFormatName());
        IIORegistry reg = IIORegistry.getDefaultInstance();
        OwnSpi own = new OwnSpi();
        print("" + reg.registerServiceProvider(own, ImageReaderSpi.class) + reg.contains(own) + reg.registerServiceProvider(new OwnSpi(), ImageReaderSpi.class) + reg.contains(own));
        print("" + (reg.getServiceProviderByClass(OwnSpi.class) != null));
        // (with fewer than 8 bytes the JDK may not find it, depending on the order of the readers)
        byte[] b = { '#', 1, 2, 3, 4, 5, 6, 7, 8, 9 };
        r = reader(b);
        ImageReadParam p = r.getDefaultReadParam();
        print(r.getFormatName() + " " + sum(r.read(0, p)));
        p.setSourceRegion(new Rectangle(1, 1, 10, 10));
        p.setSourceSubsampling(2, 1, 1, 0);
        p.setDestinationOffset(new Point(2, 1));
        print(sum(r.read(0, p)));
        p.setDestinationType(ImageTypeSpecifier.createFromBufferedImageType(BufferedImage.TYPE_INT_BGR));
        print("" + r.read(0, p).getType());
        p.setDestinationType(ImageTypeSpecifier.createFromBufferedImageType(BufferedImage.TYPE_3BYTE_BGR));
        try { r.read(0, p); print("?"); } catch(IIOException e) { print("bad type"); }
        p = new ImageReadParam();
        p.setDestination(new BufferedImage(3, 2, BufferedImage.TYPE_INT_RGB));
        p.setDestinationOffset(new Point(-2, 1));
        r.read(0, p);
        p.setDestinationOffset(new Point(-1, 0));
        r.read(0, p);
        p.setDestinationOffset(new Point(5, 0));
        try { r.read(0, p); print("?"); } catch(IllegalArgumentException e) { print("outside"); }
        p = new ImageReadParam();
        p.setSourceBands(new int[] { 0, 3, 1 });
        try { r.read(0, p); print("?"); } catch(IllegalArgumentException e) { print("bad bands"); }
        print(ImageIO.read(new ByteArrayInputStream(b)).getWidth() + " " + r.readAll(0, null).getRenderedImage().getWidth());
        reg.deregisterServiceProvider(reg.getServiceProviderByClass(OwnSpi.class));
        print("" + ImageIO.read(new ByteArrayInputStream(b)));
    }

    static void pictures() throws IOException {
        Object[] none = {}, pal = { "PLTE", bytes(COLOURS), "tRNS", bytes(new int[] { 0, 128 }), "bKGD", new byte[] { 2 }, "hIST", new byte[32] };
        for(int k = 0; k < 2; k++) {
            boolean i = k == 1;
            String s = i ? " interlaced" : "";
            show("RGB" + s, png(8, 2, i, info()), true);
            show("palette 4" + s, png(4, 3, i, new Object[] { "PLTE", bytes(COLOURS) }), true);
            show("palette 8" + s, png(8, 3, i, new Object[] { "PLTE", bytes(COLOURS) }), true);
            show("palette with alpha" + s, png(4, 3, i, pal), true);
            show("palette 2" + s, png(2, 3, i, new Object[] { "PLTE", bytes(new int[] { 1, 2, 3, 40, 50, 60, 70, 80, 90, 200, 210, 220 }) }), false);
            show("palette 1" + s, png(1, 3, i, new Object[] { "PLTE", bytes(new int[] { 1, 2, 3, 200, 210, 220 }) }), false);
            show("RGBA" + s, png(8, 6, i, none), true);
            show("grey 8" + s, png(8, 0, i, new Object[] { "bKGD", new byte[] { 0, 2 } }), true);
        }
        show("GIF", gif(), true);
        // (the JDK's metadata of a BMP has red and blue exchanged, so only the pixels)
        int[][] kinds = { { 1, 0 }, { 4, 1 }, { 8, 0 }, { 24, 0 }, { 32, 1 } };
        for(int i = 0; i < kinds.length; i++) {
            byte[] b = bmp(kinds[i][0], 0, kinds[i][1] == 1);
            BufferedImage im = ImageIO.read(new ByteArrayInputStream(b));
            ImageReader r = reader(b);
            print("BMP " + kinds[i][0] + " " + sum(im) + " " + r.getFormatName() + " " + r.getImageMetadata(0).getNativeMetadataFormatName());
            ImageReadParam p = r.getDefaultReadParam();
            p.setSourceRegion(new Rectangle(2, 1, 9, 7));
            p.setSourceSubsampling(3, 2, 1, 0);
            BufferedImage part = r.read(0, p);
            int wrong = 0;
            for(int y = 0; y < part.getHeight(); y++) for(int x = 0; x < part.getWidth(); x++) if(part.getRGB(x, y) != im.getRGB(3 + 3 * x, 1 + 2 * y)) wrong++;
            print("part " + part.getWidth() + "x" + part.getHeight() + " " + (JDK ? 0 : wrong) + " wrong");
        }
        // What the JDK shows in another way or not at all
        int[][] others = { { 16, 2 }, { 16, 6 }, { 16, 0 }, { 4, 0 }, { 2, 0 }, { 1, 0 }, { 8, 4 }, { 16, 4 } };
        for(int k = 0; k < others.length; k++) for(int i = 0; i < 2; i++) {
            BufferedImage im = ImageIO.read(new ByteArrayInputStream(png(others[k][0], others[k][1], i == 1, none)));
            int depth = others[k][0], bands = others[k][1] == 0 ? 1 : others[k][1] == 2 ? 3 : others[k][1] == 6 ? 4 : 2, wrong = 0;
            for(int y = 0; y < H; y++) for(int x = 0; x < W; x++) {
                int v = depth < 8 ? sample(x, y, 0) >> (8 - depth) : sample(x, y, 0), rgb = im.getRGB(x, y);
                int size = im.getSampleModel().getSampleSize(0), r = im.getRaster().getSample(x, y, 0);
                if(bands > 2) { if(far(rgb >> 16, v) || far(rgb >> 8, sample(x, y, 1))) wrong++; }
                else if((size == 16 ? r >> 8 : r) != v && r != v * 255 / ((1 << depth) - 1)) wrong++;
                if(bands == 2 || bands == 4) if(far(rgb >>> 24, sample(x, y, 3))) wrong++;
            }
            print("PNG " + depth + " bits, type " + others[k][1] + ": " + wrong + " wrong");
        }
        for(int k = 0; k < 2; k++) {
            BufferedImage im = ImageIO.read(new ByteArrayInputStream(bmp(16, k * 3, k == 0)));
            int wrong = 0;
            for(int y = 0; y < H; y++) for(int x = 0; x < W; x++) if((im.getRGB(x, y) >> 19 & 31) != sample(x, y, 0) >> 3) wrong++;
            print("BMP 16: " + wrong + " wrong");
        }
        for(int bits = 4; bits < 9; bits += 4) {
            int wrong = 0;
            try {
                BufferedImage im = ImageIO.read(new ByteArrayInputStream(bmp(bits, bits == 4 ? 2 : 1, false)));
                for(int y = 0; y < H; y++) for(int x = 0; x < W; x++) {
                    int v = x < 6 ? sample(y, x - x % 3, 0) % 6 + (bits == 4 ? x % 3 & 1 : 0) : y == 3 && x < 8 ? 0 : sample(x, y, 0) % 6;
                    if(im.getRaster().getSample(x, y, 0) != v) wrong++;
                }
            }
            catch(ArrayIndexOutOfBoundsException e) {
                if(!JDK) throw e;
            }
            print("BMP " + bits + " RLE: " + (JDK ? 0 : wrong) + " wrong");
        }
        // Damaged files
        byte[] b = png(8, 2, false, none), c = new byte[60], d = gif(), e = new byte[80];
        System.arraycopy(b, 0, c, 0, 60);
        try { ImageIO.read(new ByteArrayInputStream(c)); print("?"); } catch(IOException x) { print("damaged PNG"); }
        System.arraycopy(b, 0, e, 0, 20);
        try { print("" + ImageIO.read(new ByteArrayInputStream(e))); } catch(IOException x) { print("damaged PNG"); }
        print("no picture: " + ImageIO.read(new ByteArrayInputStream(new byte[100])) + " " + ImageIO.read(new ByteArrayInputStream(new byte[0])));
        try { ImageIO.read(new File("not there")); print("?"); } catch(IOException x) { print("no file"); }
        try { ImageIO.read((File)null); print("?"); } catch(IllegalArgumentException x) { print("null"); }
    }

    /** 16 bits for a colour are rounded in another way */
    static boolean far(int a, int b) { return Math.abs((a & 255) - b) > 1; }

    static class Listener implements IIOReadProgressListener, IIOWriteProgressListener {
        float last = -1;
        public void sequenceStarted(ImageReader r, int i) { print("sequence " + i); }
        public void sequenceComplete(ImageReader r) { print("sequence complete"); }
        public void imageStarted(ImageReader r, int i) { print("started " + i); }
        public void imageProgress(ImageReader r, float p) { if(p < last) print("backwards"); last = p; }
        public void imageComplete(ImageReader r) { print("complete"); last = -1; }
        public void thumbnailStarted(ImageReader r, int i, int k) {}
        public void thumbnailProgress(ImageReader r, float p) {}
        public void thumbnailComplete(ImageReader r) {}
        public void readAborted(ImageReader r) { print("aborted"); }
        public void imageStarted(ImageWriter r, int i) { print("writing " + i); }
        public void imageProgress(ImageWriter r, float p) { if(p < last) print("backwards"); last = p; }
        public void imageComplete(ImageWriter r) { print("written"); last = -1; }
        public void thumbnailStarted(ImageWriter r, int i, int k) {}
        public void thumbnailProgress(ImageWriter r, float p) {}
        public void thumbnailComplete(ImageWriter r) {}
        public void writeAborted(ImageWriter r) { print("aborted"); }
    }

    static void listeners() throws IOException {
        print("===== listeners");
        ImageReader r = reader(gif());
        r.addIIOReadProgressListener(new Listener());
        r.read(1);
        Iterator i = r.readAll(new ArrayList(Arrays.asList(new Object[] { null, null, null, null })).iterator());
        int n = 0;
        while(i.hasNext()) { n += ((IIOImage)i.next()).getRenderedImage().getWidth(); }
        print("widths " + n);
        r.removeAllIIOReadProgressListeners();
        r.read(0);
        r.reset();
        print("" + r.getInput());
        try { r.read(0); print("?"); } catch(IllegalStateException e) { print("no input"); }
        ImageWriter w = (ImageWriter)ImageIO.getImageWritersByFormatName("png").next();
        w.addIIOWriteProgressListener(new Listener());
        w.setOutput(new MemoryCacheImageOutputStream(new ByteArrayOutputStream()));
        w.write(image(BufferedImage.TYPE_INT_RGB, 40, 30));
        w.dispose();
    }

    /* ----- writing ----- */

    static BufferedImage image(int type, int w, int h) {
        BufferedImage im = new BufferedImage(w, h, type);
        for(int y = 0; y < h; y++) for(int x = 0; x < w; x++) {
            int r = 28 + Math.abs((x * 11 + 100) % 400 - 200), g = y * 255 / h, b = (x + y) * 255 / (w + h), a = im.getColorModel().hasAlpha() ? x * 255 / w : 255;
            if(im.getRaster().getNumBands() == 1) im.getRaster().setSample(x, y, 0, r);
            else im.setRGB(x, y, a << 24 | r << 16 | g << 8 | b);
        }
        return im;
    }

    static IndexColorModel palette(int n, int transparent) {
        byte[] r = new byte[n], g = new byte[n], b = new byte[n];
        for(int i = 0; i < n; i++) { r[i] = (byte)(i * 255 / (n - 1)); g[i] = (byte)(i * 90); b[i] = (byte)(255 - i); }
        return new IndexColorModel(8, n, r, g, b, transparent);
    }

    static BufferedImage indexed(int n, int transparent, int w, int h) {
        BufferedImage im = new BufferedImage(w, h, BufferedImage.TYPE_BYTE_INDEXED, palette(n, transparent));
        for(int y = 0; y < h; y++) for(int x = 0; x < w; x++) im.getRaster().setSample(x, y, 0, (x / 3 + y) % n);
        return im;
    }

    static boolean same(BufferedImage a, BufferedImage b) {
        if(a.getWidth() != b.getWidth() || a.getHeight() != b.getHeight()) return false;
        boolean grey = a.getRaster().getNumBands() == 1 && a.getType() == BufferedImage.TYPE_BYTE_GRAY;
        for(int y = 0; y < a.getHeight(); y++) for(int x = 0; x < a.getWidth(); x++)
            if(grey ? a.getRaster().getSample(x, y, 0) != b.getRaster().getSample(x, y, 0) : a.getRGB(x, y) != b.getRGB(x, y)) return false;
        return true;
    }

    static byte[] save(ImageWriter w, IIOImage im, ImageWriteParam p) throws IOException {
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        ImageOutputStream s = ImageIO.createImageOutputStream(o);
        w.setOutput(s);
        w.write(null, im, p);
        s.close();
        return o.toByteArray();
    }

    static final String[] NAMES = { "rgb", "argb", "bgr", "abgr", "grey", "index256", "index16", "index4", "index2", "transparent", "intbgr" };

    static BufferedImage picture(int i, int w, int h) {
        switch(i) {
            case 0: return image(BufferedImage.TYPE_INT_RGB, w, h);
            case 1: return image(BufferedImage.TYPE_INT_ARGB, w, h);
            case 2: return image(BufferedImage.TYPE_3BYTE_BGR, w, h);
            case 3: return image(BufferedImage.TYPE_4BYTE_ABGR, w, h);
            case 4: return image(BufferedImage.TYPE_BYTE_GRAY, w, h);
            case 5: return indexed(256, -1, w, h);
            case 6: return indexed(16, -1, w, h);
            case 7: return indexed(4, -1, w, h);
            case 8: return indexed(2, -1, w, h);
            case 9: return indexed(16, 3, w, h);
            default: return image(BufferedImage.TYPE_INT_BGR, w, h);
        }
    }

    static void writing() throws IOException {
        print("===== writing");
        String[] formats = { "png", "bmp" };
        for(int f = 0; f < 2; f++) for(int i = 0; i < NAMES.length; i++) for(int size = 1; size < 70; size += 34) {
            BufferedImage im = picture(i, size, size / 2 + 1);
            ByteArrayOutputStream o = new ByteArrayOutputStream();
            boolean opaque = !im.getColorModel().hasAlpha();
            if(f == 1 && !opaque) continue;             // (as in later JDKs)
            print(formats[f] + " " + NAMES[i] + " " + im.getWidth() + " " + ImageIO.write(im, formats[f], o) + " " + (JDK && f == 1 || same(im, ImageIO.read(new ByteArrayInputStream(o.toByteArray())))));
        }
        ImageWriter w = (ImageWriter)ImageIO.getImageWritersByFormatName("png").next();
        ImageWriteParam p = w.getDefaultWriteParam();
        print(p.canWriteCompressed() + " " + p.canWriteProgressive());
        p.setProgressiveMode(ImageWriteParam.MODE_DEFAULT);
        int[] some = { 0, 1, 4, 5, 7 };
        for(int i = 0; i < some.length; i++) {
            BufferedImage im = picture(some[i], 35, 22);
            byte[] b = save(w, new IIOImage(im, null, null), p);
            print("interlaced " + same(im, ImageIO.read(new ByteArrayInputStream(b))) + " " + b[28]);
        }
        p = w.getDefaultWriteParam();
        p.setSourceRegion(new Rectangle(3, 4, 100, 9));
        p.setSourceSubsampling(3, 2, 1, 1);
        for(int i = 0; i < some.length; i++) print("part " + sum(ImageIO.read(new ByteArrayInputStream(save(w, new IIOImage(picture(some[i], 35, 22), null, null), p)))));
        // A part of a larger image
        print("inside " + sum(ImageIO.read(new ByteArrayInputStream(save(w, new IIOImage(picture(2, 35, 22).getSubimage(5, 6, 20, 10), null, null), null)))));
        // Metadata that goes from file to file
        Object[] c = info();
        c[9] = new byte[] { 0, 10, 0, 10, 0, 10 };      // (the JDK writes three times the red)
        ImageReader r = reader(png(8, 2, false, c));
        byte[] b = save(w, r.readAll(0, null), null);
        meta(reader(b).getImageMetadata(0), true);
        IIOMetadata m = w.getDefaultImageMetadata(new ImageTypeSpecifier(picture(0, 1, 1)), null);
        IIOMetadataNode root = new IIOMetadataNode("javax_imageio_png_1.0"), n = new IIOMetadataNode("tEXt"), e = new IIOMetadataNode("tEXtEntry");
        e.setAttribute("keyword", "Title");
        e.setAttribute("value", "Mine");
        n.appendChild(e);
        root.appendChild(n);
        m.mergeTree("javax_imageio_png_1.0", root);
        root = new IIOMetadataNode("javax_imageio_1.0");
        n = new IIOMetadataNode("Text");
        e = new IIOMetadataNode("TextEntry");
        e.setAttribute("keyword", "Author");
        e.setAttribute("value", "Me");
        e.setAttribute("encoding", "ISO-8859-1");
        e.setAttribute("language", "");
        e.setAttribute("compression", "none");
        n.appendChild(e);
        root.appendChild(n);
        n = new IIOMetadataNode("Dimension");
        e = new IIOMetadataNode("HorizontalPixelSize"); e.setAttribute("value", "0.25"); n.appendChild(e);
        e = new IIOMetadataNode("VerticalPixelSize"); e.setAttribute("value", "0.5"); n.appendChild(e);
        root.appendChild(n);
        m.mergeTree("javax_imageio_1.0", root);
        b = save(w, new IIOImage(picture(0, 5, 5), null, m), null);
        IIOMetadata k = reader(b).getImageMetadata(0);
        IIOMetadataNode t = (IIOMetadataNode)k.getAsTree("javax_imageio_png_1.0");
        // (the JDK takes the size for its opposite)
        print("size " + (JDK || ((Element)t.getElementsByTagName("pHYs").item(0)).getAttribute("pixelsPerUnitXAxis").equals("4000")));
        for(int i = 0; i < t.getElementsByTagName("*").getLength(); i++) {
            Element x = (Element)t.getElementsByTagName("*").item(i);
            if(x.getAttribute("value").length() > 0) print(x.getTagName() + " " + x.getAttribute("keyword") + "=" + x.getAttribute("value"));
        }
        try { m.mergeTree("javax_imageio_png_1.0", new IIOMetadataNode("wrong")); print("?"); } catch(IIOInvalidTreeException x) { print("wrong tree"); }
        try { m.getAsTree("other"); print("?"); } catch(IllegalArgumentException x) { print("unknown format"); }
        m = w.getDefaultImageMetadata(new ImageTypeSpecifier(picture(1, 1, 1)), null);
        print(((Element)((IIOMetadataNode)m.getAsTree(m.getNativeMetadataFormatName())).getFirstChild()).getAttribute("colorType"));
        w = (ImageWriter)ImageIO.getImageWritersByFormatName("jpeg").next();
        print("JPEG defaults");
        meta(w.getDefaultImageMetadata(new ImageTypeSpecifier(picture(0, 1, 1)), null), true);
        print("no such format: " + ImageIO.write(picture(0, 1, 1), "xyz", new ByteArrayOutputStream()));
    }

    static void format() {
        print("===== standard format");
        IIOMetadataFormat f = IIOMetadataFormatImpl.getStandardFormatInstance();
        String[] names = { "javax_imageio_1.0", "Chroma", "ColorSpaceType", "PaletteEntry", "Data", "BitsPerSample", "TextEntry", "ImageModificationTime", "Transparency" };
        for(int i = 0; i < names.length; i++) {
            StringBuffer b = new StringBuffer(names[i] + " " + f.getChildPolicy(names[i]) + " " + f.getObjectValueType(names[i]) + ":");
            String[] c = f.getChildNames(names[i]), a = f.getAttributeNames(names[i]);
            for(int k = 0; c != null && k < c.length; k++) b.append(" " + c[k]);
            for(int k = 0; a != null && k < a.length; k++) b.append(" " + a[k] + "(" + f.getAttributeValueType(names[i], a[k]) + f.getAttributeDataType(names[i], a[k]) + f.isAttributeRequired(names[i], a[k]) + f.getAttributeDefaultValue(names[i], a[k]) + ")");
            print(b.toString());
        }
        print(Arrays.asList(f.getAttributeEnumerations("ColorSpaceType", "name")).toString());
        print(f.getAttributeMinValue("ImageModificationTime", "month") + " " + f.getAttributeMaxValue("ImageModificationTime", "month") + " " + f.canNodeAppear("Chroma", ImageTypeSpecifier.createFromBufferedImageType(1)));
        try { f.getChildPolicy("nothing"); print("?"); } catch(IllegalArgumentException e) { print("no such element"); }
    }

    /* ----- JPEG ----- */

    static double quality(BufferedImage a, BufferedImage b) {
        double d = 0;
        int n = 0;
        boolean grey = a.getRaster().getNumBands() == 1 && !(a.getColorModel() instanceof IndexColorModel) || a.getType() == BufferedImage.TYPE_BYTE_GRAY;
        for(int y = 0; y < a.getHeight(); y++) for(int x = 0; x < a.getWidth(); x++) for(int k = 0; k < (grey ? 1 : 3); k++, n++) {
            int e = grey ? a.getRaster().getSample(x, y, 0) - b.getRaster().getSample(x, y, 0) : (a.getRGB(x, y) >> 8 * k & 255) - (b.getRGB(x, y) >> 8 * k & 255);
            d += e * e;
        }
        return d == 0 ? 99 : 10 * Math.log(255.0 * 255 * n / d) / Math.log(10);
    }

    static final float[] QUALITIES = { .05F, .3F, .75F, .95F, 1 };

    static byte[] jpeg(BufferedImage im, float q) throws IOException {
        ImageWriter w = (ImageWriter)ImageIO.getImageWritersByFormatName("jpeg").next();
        ImageWriteParam p = w.getDefaultWriteParam();
        p.setCompressionMode(ImageWriteParam.MODE_EXPLICIT);
        p.setCompressionQuality(q);
        return save(w, new IIOImage(im, null, null), p);
    }

    static void files(File dir, boolean check) throws IOException {
        for(int i = 0; i < NAMES.length; i++) {
            BufferedImage im = picture(i, 75, 50);
            String[] kinds = { "png", "bmp", "jpg" };
            for(int k = 0; k < 3; k++) {
                if(k > 0 && im.getColorModel().hasAlpha()) continue;
                File f = new File(dir, NAMES[i] + "." + kinds[k]);
                if(!check) print(f.getName() + " " + ImageIO.write(im, kinds[k], f));
                else print(f.getName() + " " + (int)quality(im, ImageIO.read(f)) + " dB, " + f.length() + " bytes");
            }
        }
        for(int i = 0; i < 2 * QUALITIES.length; i++) {
            BufferedImage im = picture(i & 1 ^ (i & 1) * 5, 131, 77);
            File f = new File(dir, "q" + i + ".jpg");
            if(check) {
                byte[] b = jpeg(im, QUALITIES[i / 2]);
                print(f.getName() + " " + (int)quality(im, ImageIO.read(f)) + " dB, " + f.length() + " bytes; here " + (int)quality(im, ImageIO.read(new ByteArrayInputStream(b))) + " dB, " + b.length + " bytes");
                continue;
            }
            FileOutputStream o = new FileOutputStream(f);
            o.write(jpeg(im, QUALITIES[i / 2]));
            o.close();
        }
    }

    static void jpegs() throws IOException {
        for(int i = 0; i < 2 * QUALITIES.length; i++) {
            BufferedImage im = picture((i & 1) * 4, 131, 77);
            byte[] b = jpeg(im, QUALITIES[i / 2]);
            print("quality " + QUALITIES[i / 2] + ": " + ((int)quality(im, ImageIO.read(new ByteArrayInputStream(b))) >= (i < 2 ? 18 : i < 4 ? 28 : 32)));
        }
        byte[] b = jpeg(picture(0, 40, 30), .9F);
        ImageReader r = reader(b);
        print(r.getFormatName() + " " + r.getWidth(0) + "x" + r.getHeight(0) + " " + r.read(0).getType());
        meta(r.getImageMetadata(0), true);
        BufferedImage all = r.read(0);
        ImageReadParam p = r.getDefaultReadParam();
        p.setSourceRegion(new Rectangle(5, 6, 30, 20));
        p.setSourceSubsampling(3, 2, 1, 1);
        BufferedImage part = r.read(0, p);
        int wrong = 0;
        for(int y = 0; y < part.getHeight(); y++) for(int x = 0; x < part.getWidth(); x++) if(part.getRGB(x, y) != all.getRGB(6 + 3 * x, 7 + 2 * y)) wrong++;
        print("part " + part.getWidth() + "x" + part.getHeight() + " " + wrong + " wrong");
        int[] types = { BufferedImage.TYPE_INT_RGB, BufferedImage.TYPE_4BYTE_ABGR, BufferedImage.TYPE_USHORT_565_RGB };
        for(int i = 0; i < 3; i++) {
            part = new BufferedImage(12, 11, types[i]);
            p.setDestination(part);
            p.setDestinationOffset(new Point(1, -1));
            r.read(0, p);
            wrong = 0;
            for(int y = 0; y < 9; y++) for(int x = 0; x < 9; x++) if(((part.getRGB(x + 1, y) ^ all.getRGB(6 + 3 * x, 9 + 2 * y)) & 0xF8F8F8) != 0) wrong++;
            print("into " + types[i] + " " + wrong + " wrong " + Integer.toHexString(part.getRGB(0, 0)));
        }
        byte[] c = new byte[30];
        System.arraycopy(b, 0, c, 0, 30);
        try { print("" + ImageIO.read(new ByteArrayInputStream(c))); } catch(IOException e) { print("damaged"); }
    }

    public static void main(String[] args) throws Exception {
        String what = args.length > 0 ? args[0] : "all";
        File dir = new File(args.length > 1 ? args[1] : ".");
        if(what.equals("files") || what.equals("check")) files(dir, what.equals("check"));
        else if(what.equals("jpeg")) jpegs();
        else if(what.equals("time")) time(dir);
        else {
            boolean all = what.equals("all"), compare = what.equals("compare");
            if(compare) {
                InputStream in = ImageIOTest.class.getResourceAsStream("ImageIOTest.txt");
                if(in == null) { print("no ImageIOTest.txt to compare with"); return; }
                expected = new BufferedReader(new InputStreamReader(in, "ISO-8859-1"));
                all = true;
            }
            if(all || what.equals("params")) { params(); types(); format(); }
            if(all || what.equals("streams")) streams();
            if(all || what.equals("registry")) registry();
            if(all || what.equals("pictures")) pictures();
            if(all || what.equals("listeners")) listeners();
            if(all || what.equals("writing")) writing();
            if(compare) {
                print("DONE");
                expected = null;
                jpegs();
                print(lines + " lines compared with the JDK, " + wrong + " wrong" + (wrong == 0 ? ": ALL OK" : ""));
            }
        }
        print("DONE");
    }

    /** How long it takes to read files, and to write a picture of 320 x 240 */
    static void time(File f) throws IOException {
        File[] list = f.isDirectory() ? f.listFiles() : new File[] { f };
        BufferedImage im = new BufferedImage(320, 240, BufferedImage.TYPE_INT_RGB);
        int[] row = new int[320];
        for(int y = 0; y < 240; y++) {
            for(int x = 0; x < 320; x++) row[x] = (x * y >> 6 & 255) << 16 | y << 8 | x + y >> 2;
            im.setRGB(0, y, 320, 1, row, 0, 320);
        }
        for(int i = 0; i < list.length; i++) {
            long t = System.currentTimeMillis();
            BufferedImage r = ImageIO.read(list[i]);
            print(list[i].getName() + " " + (r == null ? "?" : r.getWidth() + "x" + r.getHeight()) + " " + (System.currentTimeMillis() - t) + " ms");
        }
        String[] kinds = { "png", "bmp", "jpg" };
        for(int i = 0; i < 6; i++) {
            long t = System.currentTimeMillis();
            ByteArrayOutputStream o = new ByteArrayOutputStream();
            ImageIO.write(im, kinds[i % 3], o);
            print("write " + kinds[i % 3] + " " + (System.currentTimeMillis() - t) + " ms, " + o.size() + " bytes");
        }
    }
}

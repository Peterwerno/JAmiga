/*
 * ImageIO.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio;

import java.awt.image.*;
import java.io.*;
import java.net.URL;
import java.util.Iterator;
import java.util.NoSuchElementException;
import java.util.zip.*;
import de.jamiga.intuition.BitMap;

/**
 * Reads pictures (GIF, PNG, JPEG, IFF ILBM) into a BufferedImage, with the
 * decoders in C that the AWT has as well, and writes PNG files.
 *
 * This is the part of the class that most programs use. Readers and writers
 * as objects of their own (ImageReader, ImageWriter), streams for them and
 * plug-ins do not exist here.
 */
public final class ImageIO {
    private static final String[] READ = { "png", "gif", "jpg", "jpeg", "iff", "ilbm" };
    private static final String[] READ_TYPES = { "image/png", "image/gif", "image/jpeg", "image/x-ilbm" };

    private static boolean useCache;
    private static File cacheDirectory;

    private ImageIO() {}

    /* ----- reading ----- */

    /**
     * Reads a picture
     *
     * @param input (File)
     * @return the picture, null when the format is not known
     */
    public static BufferedImage read(File input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null");
        if(!input.canRead()) throw new IIOException("Can't read input file!");
        InputStream in = new FileInputStream(input);
        try {
            return decode(in, (int)input.length());
        }
        finally {
            in.close();
        }
    }

    public static BufferedImage read(URL input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null");
        InputStream in;
        try {
            in = input.openStream();
        }
        catch(IOException e) {
            throw new IIOException("Can't get input stream from URL!", e);
        }
        try {
            return decode(in, 0);
        }
        finally {
            in.close();
        }
    }

    /** The stream stays open */
    public static BufferedImage read(InputStream input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null");
        return decode(input, 0);
    }

    /**
     * Reads all that comes
     *
     * @param expected (int) how much that is, 0 when it is not known
     */
    private static BufferedImage decode(InputStream in, int expected) throws IOException {
        byte[] b = new byte[Math.max(4096, expected + 1)];
        int n = 0, k;
        while((k = in.read(b, n, b.length - n)) >= 0) {
            n += k;
            if(n == b.length) {
                byte[] longer = new byte[2 * n];
                System.arraycopy(b, 0, longer, 0, n);
                b = longer;
            }
        }
        int[] size = BitMap.size(b, n);
        if(size == null) return null;
        int w = size[0], h = size[1];
        int[] pixels = BitMap.decodePixels(b, n, w, h);
        if(pixels == null) throw new IIOException("Damaged picture");

        boolean alpha = false;
        for(int i = 0; i < pixels.length && !alpha; i++) alpha = pixels[i] >>> 24 != 0xFF;
        // The image takes over the array
        DirectColorModel model = alpha ? new DirectColorModel(32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000) :
                                         new DirectColorModel(24, 0xFF0000, 0xFF00, 0xFF);
        int[] masks = alpha ? new int[] { 0xFF0000, 0xFF00, 0xFF, 0xFF000000 } : new int[] { 0xFF0000, 0xFF00, 0xFF };
        return new BufferedImage(model, Raster.createPackedRaster(new DataBufferInt(pixels, pixels.length), w, h, w, masks, null),
                                 false, null);
    }

    /* ----- writing ----- */

    /**
     * Writes a picture
     *
     * @param image (RenderedImage)
     * @param format (String) "png"
     * @param output (File) an old file with this name is replaced
     * @return false when the format cannot be written
     */
    public static boolean write(RenderedImage image, String format, File output) throws IOException {
        if(output == null) throw new IllegalArgumentException("output == null");
        if(!known(image, format)) return false;
        OutputStream out = new BufferedOutputStream(new FileOutputStream(output), 4096);
        try {
            writePNG(image, out);
        }
        finally {
            out.close();
        }
        return true;
    }

    /** The stream stays open */
    public static boolean write(RenderedImage image, String format, OutputStream output) throws IOException {
        if(output == null) throw new IllegalArgumentException("output == null");
        if(!known(image, format)) return false;
        writePNG(image, output);
        output.flush();
        return true;
    }

    private static boolean known(RenderedImage image, String format) {
        if(image == null) throw new IllegalArgumentException("im == null");
        if(format == null) throw new IllegalArgumentException("formatName == null");
        return format.equalsIgnoreCase("png");
    }

    private static final byte[] SIGNATURE = { (byte)0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };

    private static void writePNG(RenderedImage image, OutputStream out) throws IOException {
        int w = image.getWidth(), h = image.getHeight();
        ColorModel model = image.getColorModel();
        boolean alpha = model.hasAlpha();
        BufferedImage buffered = image instanceof BufferedImage ? (BufferedImage)image : null;
        Raster raster = buffered == null ? image.getData() : null;

        out.write(SIGNATURE);
        ByteArrayOutputStream bytes = new ByteArrayOutputStream(13);
        DataOutputStream header = new DataOutputStream(bytes);
        header.writeInt(w);
        header.writeInt(h);
        header.write(8);                    // bits
        header.write(alpha ? 6 : 2);        // RGBA or RGB
        header.write(0);
        header.write(0);
        header.write(0);
        chunk(out, "IHDR", bytes.toByteArray(), bytes.size());

        Deflater deflater = new Deflater(Deflater.BEST_SPEED);
        DeflaterOutputStream data = new DeflaterOutputStream(new Chunks(out), deflater, 1024);
        int[] pixels = new int[w];
        byte[] row = new byte[1 + w * (alpha ? 4 : 3)];
        row[0] = 1;                         // each byte as the difference to the pixel on the left
        Object element = null;
        for(int y = 0; y < h; y++) {
            if(buffered != null) buffered.getRGB(0, y, w, 1, pixels, 0, w);
            else for(int x = 0; x < w; x++) {
                element = raster.getDataElements(raster.getMinX() + x, raster.getMinY() + y, element);
                pixels[x] = model.getRGB(element);
            }
            int last = 0, n = 1;
            for(int x = 0; x < w; x++) {
                int p = pixels[x];
                row[n++] = (byte)((p >> 16) - (last >> 16));
                row[n++] = (byte)((p >> 8) - (last >> 8));
                row[n++] = (byte)(p - last);
                if(alpha) row[n++] = (byte)((p >>> 24) - (last >>> 24));
                last = p;
            }
            data.write(row, 0, n);
        }
        data.finish();
        data.flush();
        deflater.end();
        chunk(out, "IEND", row, 0);
    }

    /** What is written to it, as IDAT chunks */
    private static class Chunks extends OutputStream {
        private final OutputStream out;

        Chunks(OutputStream out) {
            this.out = out;
        }

        public void write(int b) throws IOException {
            write(new byte[] { (byte)b }, 0, 1);
        }

        public void write(byte[] b, int offset, int length) throws IOException {
            if(length == 0) return;
            if(offset != 0) {
                byte[] part = new byte[length];
                System.arraycopy(b, offset, part, 0, length);
                b = part;
            }
            chunk(out, "IDAT", b, length);
        }
    }

    private static void chunk(OutputStream out, String type, byte[] data, int length) throws IOException {
        byte[] name = type.getBytes("ISO-8859-1");
        CRC32 crc = new CRC32();
        crc.update(name);
        crc.update(data, 0, length);
        writeInt(out, length);
        out.write(name);
        out.write(data, 0, length);
        writeInt(out, (int)crc.getValue());
    }

    private static void writeInt(OutputStream out, int i) throws IOException {
        out.write(i >> 24);
        out.write(i >> 16);
        out.write(i >> 8);
        out.write(i);
    }

    /* ----- what there is ----- */

    public static String[] getReaderFormatNames() {
        return (String[])READ.clone();
    }

    public static String[] getReaderMIMETypes() {
        return (String[])READ_TYPES.clone();
    }

    public static String[] getWriterFormatNames() {
        return new String[] { "png" };
    }

    public static String[] getWriterMIMETypes() {
        return new String[] { "image/png" };
    }

    /**
     * Programs ask with hasNext() whether pictures of this kind can be read.
     * There are no ImageReader objects behind it, only read(): next() fails.
     */
    public static Iterator getImageReadersBySuffix(String suffix) {
        return readers(READ, suffix);
    }

    public static Iterator getImageReadersByFormatName(String name) {
        return readers(READ, name);
    }

    public static Iterator getImageReadersByMIMEType(String type) {
        return readers(READ_TYPES, type);
    }

    private static Iterator readers(String[] known, String wanted) {
        if (wanted == null) throw new IllegalArgumentException();
        boolean found = false;
        for (int i = 0; i < known.length; i++)
            if (known[i].equalsIgnoreCase(wanted)) found = true;
        final boolean more = found;
        return new Iterator() {
            public boolean hasNext() {
                return more;
            }

            public Object next() {
                if (more) throw new UnsupportedOperationException("use ImageIO.read()");
                throw new NoSuchElementException();
            }

            public void remove() {
                throw new UnsupportedOperationException();
            }
        };
    }

    public static void scanForPlugins() {}

    /** Files are always read into the memory: this has no effect */
    public static void setUseCache(boolean use) {
        useCache = use;
    }

    public static boolean getUseCache() {
        return useCache;
    }

    public static void setCacheDirectory(File directory) {
        if(directory != null && !directory.isDirectory()) throw new IllegalArgumentException("Not a directory!");
        cacheDirectory = directory;
    }

    public static File getCacheDirectory() {
        return cacheDirectory;
    }
}

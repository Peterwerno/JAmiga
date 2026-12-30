/*
 * Formats.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.io.*;
import java.util.Locale;
import javax.imageio.*;
import javax.imageio.spi.*;
import javax.imageio.stream.*;

/** JAmiga's own readers, writers and streams for javax.imageio */
public final class Formats {
    /** There is a registry, which programs can change */
    public static boolean registered;

    static final String VENDOR = "JAmiga", VERSION = "1.0";
    static final Class[] INPUT = { ImageInputStream.class }, OUTPUT = { ImageOutputStream.class };

    private Formats() {}

    public static void register(IIORegistry r) {
        registered = true;
        r.registerServiceProvider(new JPEGIn());
        r.registerServiceProvider(new BMPIn());
        r.registerServiceProvider(new GIFIn());
        r.registerServiceProvider(new PNGIn());
        r.registerServiceProvider(new ILBMIn());
        r.registerServiceProvider(new JPEGOut());
        r.registerServiceProvider(new BMPOut());
        r.registerServiceProvider(new PNGOut());
        r.registerServiceProvider(new FromFile());
        r.registerServiceProvider(new FromRandomAccessFile());
        r.registerServiceProvider(new FromStream());
        r.registerServiceProvider(new ToFile());
        r.registerServiceProvider(new ToRandomAccessFile());
        r.registerServiceProvider(new ToStream());
    }

    /** The reader for a file in memory without the registry, null: unknown format */
    public static ImageReader reader(byte[] b, int n) {
        Reader r = is(PNG, b, n) ? (Reader)new PNGReader(null) : is(JPEG, b, n) ? (Reader)new JPEGReader(null) :
                   is(GIF, b, n) ? (Reader)new GIFReader(null) : is(ILBM, b, n) ? (Reader)new ILBMReader(null) :
                   is(BMP, b, n) ? (Reader)new BMPReader(null) : null;
        if(r != null) r.setData(b, n);
        return r;
    }

    static final int PNG = 0, JPEG = 1, GIF = 2, BMP = 3, ILBM = 4;

    private static boolean starts(byte[] b, int at, String s) {
        for(int i = 0; i < s.length(); i++) if((b[at + i] & 255) != s.charAt(i)) return false;
        return true;
    }

    /** Do these bytes (at least the first 14) look like that format? */
    static boolean is(int format, byte[] b, int n) {
        if(n < 12) return false;
        switch(format) {
            case PNG:
                return starts(b, 0, "\u0089PNG\r\n\u001A\n");
            case JPEG:
                return starts(b, 0, "\u00FF\u00D8\u00FF");
            case GIF:
                return starts(b, 0, "GIF87a") || starts(b, 0, "GIF89a");
            case BMP:
                // "BM" can be any text
                return n >= 14 && starts(b, 0, "BM") && b[6] == 0 && b[7] == 0 && b[8] == 0 && b[9] == 0;
            default:
                return starts(b, 0, "FORM") && starts(b, 8, "ILBM");
        }
    }

    /* ----- readers ----- */

    abstract static class In extends ImageReaderSpi {
        final int format;

        In(int format, String[] names, String[] suffixes, String[] types, String reader, String writer, String stream, String image) {
            super(VENDOR, VERSION, names, suffixes, types, "de.jamiga.imageio." + reader, INPUT,
                  writer == null ? null : new String[] { "de.jamiga.imageio.Formats$" + writer },
                  false, stream, null, null, null, true, image, null, null, null);
            this.format = format;
        }

        public boolean canDecodeInput(Object source) throws IOException {
            if(source == null) throw new IllegalArgumentException("input == null!");
            if(!(source instanceof ImageInputStream)) return false;
            ImageInputStream in = (ImageInputStream)source;
            byte[] b = new byte[14];
            int n = 0, k;
            in.mark();
            while(n < b.length && (k = in.read(b, n, b.length - n)) > 0) n += k;
            in.reset();
            return is(format, b, n);
        }

        public String getDescription(Locale locale) {
            return "JAmiga " + names[0].toUpperCase(java.util.Locale.ENGLISH) + " Image Reader";
        }
    }

    static String[] list(String a, String b) {
        return new String[] { a, b };
    }

    public static class PNGIn extends In {
        public PNGIn() {
            super(PNG, list("png", "PNG"), new String[] { "png" }, list("image/png", "image/x-png"), "PNGReader", "PNGOut", null, Meta.PNG);
        }

        public ImageReader createReaderInstance(Object extension) {
            return new PNGReader(this);
        }
    }

    private static final String[] JPEG_NAMES = { "jpg", "JPG", "jpeg", "JPEG" }, JPEG_SUFFIXES = { "jpg", "jpeg" };

    public static class JPEGIn extends In {
        public JPEGIn() {
            super(JPEG, JPEG_NAMES, JPEG_SUFFIXES, new String[] { "image/jpeg" }, "JPEGReader", "JPEGOut", null, Meta.JPEG);
        }

        public ImageReader createReaderInstance(Object extension) {
            return new JPEGReader(this);
        }
    }

    public static class GIFIn extends In {
        public GIFIn() {
            super(GIF, list("gif", "GIF"), new String[] { "gif" }, new String[] { "image/gif" }, "GIFReader", null, Meta.GIF_STREAM, Meta.GIF);
        }

        public ImageReader createReaderInstance(Object extension) {
            return new GIFReader(this);
        }
    }

    public static class BMPIn extends In {
        public BMPIn() {
            super(BMP, list("bmp", "BMP"), new String[] { "bmp" }, list("image/bmp", "image/x-bmp"), "BMPReader", "BMPOut", null, Meta.BMP);
        }

        public ImageReader createReaderInstance(Object extension) {
            return new BMPReader(this);
        }
    }

    public static class ILBMIn extends In {
        public ILBMIn() {
            super(ILBM, new String[] { "iff", "IFF", "ilbm", "ILBM" }, new String[] { "iff", "ilbm", "lbm" },
                  list("image/x-ilbm", "image/x-iff"), "ILBMReader", null, null, null);
        }

        public ImageReader createReaderInstance(Object extension) {
            return new ILBMReader(this);
        }
    }

    /* ----- writers ----- */

    abstract static class Out extends ImageWriterSpi {
        Out(String[] names, String[] suffixes, String[] types, String writer, String reader, String image) {
            super(VENDOR, VERSION, names, suffixes, types, "de.jamiga.imageio." + writer, OUTPUT,
                  new String[] { "de.jamiga.imageio.Formats$" + reader }, false, null, null, null, null, true, image, null, null, null);
        }

        public String getDescription(Locale locale) {
            return "JAmiga " + names[0].toUpperCase(java.util.Locale.ENGLISH) + " Image Writer";
        }
    }

    public static class PNGOut extends Out {
        public PNGOut() {
            super(list("png", "PNG"), new String[] { "png" }, list("image/png", "image/x-png"), "PNGWriter", "PNGIn", Meta.PNG);
        }

        public boolean canEncodeImage(ImageTypeSpecifier type) {
            return type.getNumBands() <= 4;
        }

        public ImageWriter createWriterInstance(Object extension) {
            return new PNGWriter(this);
        }
    }

    /** What has no transparency */
    static boolean opaque(ImageTypeSpecifier type) {
        return !type.getColorModel().hasAlpha() && (type.getNumBands() == 1 || type.getNumBands() == 3);
    }

    public static class JPEGOut extends Out {
        public JPEGOut() {
            super(JPEG_NAMES, JPEG_SUFFIXES, new String[] { "image/jpeg" }, "JPEGWriter", "JPEGIn", Meta.JPEG);
        }

        public boolean canEncodeImage(ImageTypeSpecifier type) {
            return opaque(type);
        }

        public boolean isFormatLossless() {
            return false;
        }

        public ImageWriter createWriterInstance(Object extension) {
            return new JPEGWriter(this);
        }
    }

    public static class BMPOut extends Out {
        public BMPOut() {
            super(list("bmp", "BMP"), new String[] { "bmp" }, list("image/bmp", "image/x-bmp"), "BMPWriter", "BMPIn", Meta.BMP);
        }

        public boolean canEncodeImage(ImageTypeSpecifier type) {
            return opaque(type);
        }

        public ImageWriter createWriterInstance(Object extension) {
            return new BMPWriter(this);
        }
    }

    /* ----- streams ----- */

    public static class FromFile extends ImageInputStreamSpi {
        public FromFile() {
            super(VENDOR, VERSION, File.class);
        }

        public String getDescription(Locale locale) {
            return "Service provider that instantiates a FileImageInputStream from a File";
        }

        public ImageInputStream createInputStreamInstance(Object input, boolean useCache, File cacheDir) throws IOException {
            if(!(input instanceof File)) throw new IllegalArgumentException();
            try {
                return new FileImageInputStream((File)input);
            }
            catch(FileNotFoundException e) {
                return null;            // as the JDK
            }
        }
    }

    public static class FromRandomAccessFile extends ImageInputStreamSpi {
        public FromRandomAccessFile() {
            super(VENDOR, VERSION, RandomAccessFile.class);
        }

        public String getDescription(Locale locale) {
            return "Service provider that instantiates a FileImageInputStream from a RandomAccessFile";
        }

        public ImageInputStream createInputStreamInstance(Object input, boolean useCache, File cacheDir) {
            if(!(input instanceof RandomAccessFile)) throw new IllegalArgumentException();
            return new FileImageInputStream((RandomAccessFile)input);
        }
    }

    public static class FromStream extends ImageInputStreamSpi {
        public FromStream() {
            super(VENDOR, VERSION, InputStream.class);
        }

        public String getDescription(Locale locale) {
            return "Service provider that instantiates a FileCacheImageInputStream or MemoryCacheImageInputStream from an InputStream";
        }

        public boolean canUseCacheFile() {
            return true;
        }

        public ImageInputStream createInputStreamInstance(Object input, boolean useCache, File cacheDir) throws IOException {
            if(!(input instanceof InputStream)) throw new IllegalArgumentException();
            if(useCache) return new FileCacheImageInputStream((InputStream)input, cacheDir);
            return new MemoryCacheImageInputStream((InputStream)input);
        }
    }

    public static class ToFile extends ImageOutputStreamSpi {
        public ToFile() {
            super(VENDOR, VERSION, File.class);
        }

        public String getDescription(Locale locale) {
            return "Service provider that instantiates a FileImageOutputStream from a File";
        }

        public ImageOutputStream createOutputStreamInstance(Object output, boolean useCache, File cacheDir) throws IOException {
            if(!(output instanceof File)) throw new IllegalArgumentException();
            return new FileImageOutputStream((File)output);
        }
    }

    public static class ToRandomAccessFile extends ImageOutputStreamSpi {
        public ToRandomAccessFile() {
            super(VENDOR, VERSION, RandomAccessFile.class);
        }

        public String getDescription(Locale locale) {
            return "Service provider that instantiates a FileImageOutputStream from a RandomAccessFile";
        }

        public ImageOutputStream createOutputStreamInstance(Object output, boolean useCache, File cacheDir) {
            if(!(output instanceof RandomAccessFile)) throw new IllegalArgumentException();
            return new FileImageOutputStream((RandomAccessFile)output);
        }
    }

    public static class ToStream extends ImageOutputStreamSpi {
        public ToStream() {
            super(VENDOR, VERSION, OutputStream.class);
        }

        public String getDescription(Locale locale) {
            return "Service provider that instantiates an OutputStreamImageOutputStream from an OutputStream";
        }

        public boolean canUseCacheFile() {
            return true;
        }

        public ImageOutputStream createOutputStreamInstance(Object output, boolean useCache, File cacheDir) throws IOException {
            if(!(output instanceof OutputStream)) throw new IllegalArgumentException();
            if(useCache) return new FileCacheImageOutputStream((OutputStream)output, cacheDir);
            return new MemoryCacheImageOutputStream((OutputStream)output);
        }
    }
}

/*
 * ImageIO.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio;

import java.awt.image.BufferedImage;
import java.awt.image.RenderedImage;
import java.io.*;
import java.net.URL;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.NoSuchElementException;
import javax.imageio.spi.*;
import javax.imageio.stream.*;
import de.jamiga.imageio.Formats;

/**
 * Reads and writes pictures. JAmiga's own readers (GIF, PNG, JPEG, BMP, IFF
 * ILBM) and writers (PNG, JPEG, BMP) are in de.jamiga.imageio; programs can
 * bring more of them along.
 *
 * Most programs only call read(): this goes straight to the reader. The
 * registry of the plug-ins and all that belongs to it are loaded when a
 * program asks for something else.
 */
public final class ImageIO {
    private static boolean useCache;
    private static File cacheDirectory;

    private ImageIO() {}

    /* ----- streams ----- */

    /** Files for this take the same memory if T: is in the RAM disk: they are only used when a program wants it */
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

    /** @return null when there is no stream for such an object */
    public static ImageInputStream createImageInputStream(Object input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null!");
        for(Iterator i = IIORegistry.getDefaultInstance().getServiceProviders(ImageInputStreamSpi.class, true); i.hasNext();) {
            ImageInputStreamSpi spi = (ImageInputStreamSpi)i.next();
            if(spi.getInputClass().isInstance(input)) return spi.createInputStreamInstance(input, useCache, cacheDirectory);
        }
        return null;
    }

    /** @return null when there is no stream for such an object */
    public static ImageOutputStream createImageOutputStream(Object output) throws IOException {
        if(output == null) throw new IllegalArgumentException("output == null!");
        for(Iterator i = IIORegistry.getDefaultInstance().getServiceProviders(ImageOutputStreamSpi.class, true); i.hasNext();) {
            ImageOutputStreamSpi spi = (ImageOutputStreamSpi)i.next();
            if(spi.getOutputClass().isInstance(output)) return spi.createOutputStreamInstance(output, useCache, cacheDirectory);
        }
        return null;
    }

    /* ----- finding readers and writers ----- */

    /** Looks for new plug-ins on the class path */
    public static void scanForPlugins() {
        IIORegistry.getDefaultInstance().registerApplicationClasspathSpis();
    }

    private static final int FORMATS = 0, SUFFIXES = 1, TYPES = 2;

    private static String[] names(ImageReaderWriterSpi spi, int what) {
        String[] names = what == FORMATS ? spi.getFormatNames() : what == SUFFIXES ? spi.getFileSuffixes() : spi.getMIMETypes();
        return names == null ? new String[0] : names;
    }

    private static boolean contains(String[] names, String name) {
        for(int i = 0; i < names.length; i++) if(name.equalsIgnoreCase(names[i])) return true;
        return false;
    }

    /** All providers of a kind that know this name */
    private static ArrayList find(Class kind, int what, String name) {
        ArrayList found = new ArrayList();
        for(Iterator i = IIORegistry.getDefaultInstance().getServiceProviders(kind, true); i.hasNext();) {
            ImageReaderWriterSpi spi = (ImageReaderWriterSpi)i.next();
            if(contains(names(spi, what), name)) found.add(spi);
        }
        return found;
    }

    private static String[] all(Class kind, int what) {
        ArrayList list = new ArrayList();
        for(Iterator i = IIORegistry.getDefaultInstance().getServiceProviders(kind, true); i.hasNext();) {
            String[] names = names((ImageReaderWriterSpi)i.next(), what);
            for(int k = 0; k < names.length; k++) if(!list.contains(names[k])) list.add(names[k]);
        }
        return (String[])list.toArray(new String[list.size()]);
    }

    /** Makes the readers, writers or transcoders of these providers, one by one */
    private static class Makers implements Iterator {
        private final Iterator providers;

        Makers(ArrayList list) {
            providers = list.iterator();
        }

        public boolean hasNext() {
            return providers.hasNext();
        }

        public Object next() {
            if(!hasNext()) throw new NoSuchElementException();
            Object spi = providers.next();
            try {
                if(spi instanceof ImageReaderSpi) return ((ImageReaderSpi)spi).createReaderInstance();
                if(spi instanceof ImageWriterSpi) return ((ImageWriterSpi)spi).createWriterInstance();
                return ((ImageTranscoderSpi)spi).createTranscoderInstance();
            }
            catch(IOException e) {
                IIORegistry.getDefaultInstance().deregisterServiceProvider(spi);
                return null;
            }
        }

        public void remove() {
            throw new UnsupportedOperationException();
        }
    }

    private static Iterator search(Class kind, int what, String name, String parameter) {
        if(name == null) throw new IllegalArgumentException(parameter + " == null!");
        return new Makers(find(kind, what, name));
    }

    public static String[] getReaderFormatNames() {
        return all(ImageReaderSpi.class, FORMATS);
    }

    public static String[] getReaderMIMETypes() {
        return all(ImageReaderSpi.class, TYPES);
    }

    public static Iterator getImageReadersByFormatName(String name) {
        return search(ImageReaderSpi.class, FORMATS, name, "formatName");
    }

    public static Iterator getImageReadersBySuffix(String suffix) {
        return search(ImageReaderSpi.class, SUFFIXES, suffix, "fileSuffix");
    }

    public static Iterator getImageReadersByMIMEType(String type) {
        return search(ImageReaderSpi.class, TYPES, type, "MIMEType");
    }

    /** The readers that can read this input */
    public static Iterator getImageReaders(Object input) {
        if(input == null) throw new IllegalArgumentException("input == null!");
        ArrayList found = new ArrayList();
        for(Iterator i = IIORegistry.getDefaultInstance().getServiceProviders(ImageReaderSpi.class, true); i.hasNext();) {
            ImageReaderSpi spi = (ImageReaderSpi)i.next();
            ImageInputStream stream = input instanceof ImageInputStream ? (ImageInputStream)input : null;
            try {
                if(stream != null) stream.mark();
                try {
                    if(spi.canDecodeInput(input)) found.add(spi);
                }
                finally {
                    if(stream != null) stream.reset();
                }
            }
            catch(IOException e) {}
        }
        return new Makers(found);
    }

    public static String[] getWriterFormatNames() {
        return all(ImageWriterSpi.class, FORMATS);
    }

    public static String[] getWriterMIMETypes() {
        return all(ImageWriterSpi.class, TYPES);
    }

    public static Iterator getImageWritersByFormatName(String name) {
        return search(ImageWriterSpi.class, FORMATS, name, "formatName");
    }

    public static Iterator getImageWritersBySuffix(String suffix) {
        return search(ImageWriterSpi.class, SUFFIXES, suffix, "fileSuffix");
    }

    public static Iterator getImageWritersByMIMEType(String type) {
        return search(ImageWriterSpi.class, TYPES, type, "MIMEType");
    }

    /** The writers for such images and this format */
    public static Iterator getImageWriters(ImageTypeSpecifier type, String name) {
        if(type == null) throw new IllegalArgumentException("type == null!");
        if(name == null) throw new IllegalArgumentException("formatName == null!");
        ArrayList found = find(ImageWriterSpi.class, FORMATS, name);
        for(int i = found.size() - 1; i >= 0; i--)
            if(!((ImageWriterSpi)found.get(i)).canEncodeImage(type)) found.remove(i);
        return new Makers(found);
    }

    /** The writer that belongs to a reader: it knows its metadata */
    public static ImageWriter getImageWriter(ImageReader reader) {
        if(reader == null) throw new IllegalArgumentException("reader == null!");
        ImageReaderSpi spi = reader.getOriginatingProvider();
        return spi == null ? null : (ImageWriter)partner(spi.getImageWriterSpiNames(), ImageWriterSpi.class);
    }

    /** The reader that belongs to a writer */
    public static ImageReader getImageReader(ImageWriter writer) {
        if(writer == null) throw new IllegalArgumentException("writer == null!");
        ImageWriterSpi spi = writer.getOriginatingProvider();
        return spi == null ? null : (ImageReader)partner(spi.getImageReaderSpiNames(), ImageReaderSpi.class);
    }

    private static Object partner(String[] names, Class kind) {
        for(int i = 0; names != null && i < names.length; i++) {
            Iterator all = IIORegistry.getDefaultInstance().getServiceProviders(kind, true);
            while(all.hasNext()) {
                Object spi = all.next();
                if(!spi.getClass().getName().equals(names[i])) continue;
                ArrayList one = new ArrayList();
                one.add(spi);
                return new Makers(one).next();
            }
        }
        return null;
    }

    public static Iterator getImageTranscoders(ImageReader reader, ImageWriter writer) {
        if(reader == null) throw new IllegalArgumentException("reader == null!");
        if(writer == null) throw new IllegalArgumentException("writer == null!");
        ArrayList found = new ArrayList();
        if(reader.getOriginatingProvider() != null && writer.getOriginatingProvider() != null) {
            String from = reader.getOriginatingProvider().getClass().getName(), to = writer.getOriginatingProvider().getClass().getName();
            for(Iterator i = IIORegistry.getDefaultInstance().getServiceProviders(ImageTranscoderSpi.class, true); i.hasNext();) {
                ImageTranscoderSpi spi = (ImageTranscoderSpi)i.next();
                if(from.equals(spi.getReaderServiceProviderName()) && to.equals(spi.getWriterServiceProviderName())) found.add(spi);
            }
        }
        return new Makers(found);
    }

    /* ----- reading ----- */

    /**
     * Reads a picture
     *
     * @param input (File)
     * @return the picture, null when no reader knows the format
     */
    public static BufferedImage read(File input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null!");
        if(!input.canRead()) throw new IIOException("Can't read input file!");
        InputStream in = new FileInputStream(input);
        try {
            return decode(in, (int)input.length());
        }
        finally {
            in.close();
        }
    }

    /** The stream stays open */
    public static BufferedImage read(InputStream input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null!");
        return decode(input, 0);
    }

    public static BufferedImage read(URL input) throws IOException {
        if(input == null) throw new IllegalArgumentException("input == null!");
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

    /** @param expected (int) how many bytes will come, 0 when it is not known */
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
        // A program that has changed the list of readers wants those
        if(!Formats.registered) {
            ImageReader reader = Formats.reader(b, n);
            if(reader != null) return reader.read(0);
        }
        return read(new MemoryCacheImageInputStream(new ByteArrayInputStream(b, 0, n)));
    }

    /** Closes the stream, but not when it returns null */
    public static BufferedImage read(ImageInputStream stream) throws IOException {
        if(stream == null) throw new IllegalArgumentException("stream == null!");
        Iterator readers = getImageReaders(stream);
        if(!readers.hasNext()) return null;
        ImageReader reader = (ImageReader)readers.next();
        ImageReadParam param = reader.getDefaultReadParam();
        reader.setInput(stream, true, true);
        try {
            return reader.read(0, param);
        }
        finally {
            reader.dispose();
            stream.close();
        }
    }

    /* ----- writing ----- */

    private static ImageWriter writer(RenderedImage image, String format) {
        if(image == null) throw new IllegalArgumentException("im == null!");
        if(format == null) throw new IllegalArgumentException("formatName == null!");
        Iterator writers = getImageWriters(ImageTypeSpecifier.createFromRenderedImage(image), format);
        return writers.hasNext() ? (ImageWriter)writers.next() : null;
    }

    private static void write(RenderedImage image, ImageWriter writer, ImageOutputStream out) throws IOException {
        writer.setOutput(out);
        try {
            writer.write(image);
        }
        finally {
            writer.dispose();
            out.flush();
        }
    }

    /**
     * Writes a picture
     *
     * @param format (String) "png", "jpg", "bmp" or the name of a plug-in
     * @return false when the format cannot be written, or not with such an
     *         image (JPEG has no transparency)
     */
    public static boolean write(RenderedImage image, String format, ImageOutputStream output) throws IOException {
        if(output == null) throw new IllegalArgumentException("output == null!");
        ImageWriter writer = writer(image, format);
        if(writer == null) return false;
        write(image, writer, output);
        return true;
    }

    /** An old file with this name is replaced */
    public static boolean write(RenderedImage image, String format, File output) throws IOException {
        if(output == null) throw new IllegalArgumentException("output == null!");
        ImageWriter writer = writer(image, format);
        if(writer == null) return false;
        output.delete();
        ImageOutputStream out = createImageOutputStream(output);
        if(out == null) throw new IIOException("Can't create an ImageOutputStream!");
        try {
            write(image, writer, out);
        }
        finally {
            out.close();
        }
        return true;
    }

    /** The stream stays open */
    public static boolean write(RenderedImage image, String format, OutputStream output) throws IOException {
        if(output == null) throw new IllegalArgumentException("output == null!");
        ImageWriter writer = writer(image, format);
        if(writer == null) return false;
        ImageOutputStream out = createImageOutputStream(output);
        if(out == null) throw new IIOException("Can't create an ImageOutputStream!");
        try {
            write(image, writer, out);
        }
        finally {
            out.close();
        }
        return true;
    }
}

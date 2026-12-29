/*
 * Reader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.image.BufferedImage;
import java.awt.image.IndexColorModel;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Iterator;
import javax.imageio.*;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.spi.ImageReaderSpi;
import javax.imageio.stream.ImageInputStream;

/**
 * What the readers have in common. They work on the whole file in memory:
 * packed pictures are small, and the decoders in C need it so, too.
 */
abstract class Reader extends ImageReader {
    /** Kinds of pixels, and the number of bytes for each */
    static final int INDEX = 0, GREY = 1, RGB = 3, RGBA = 4;

    /** The file, null: not read yet */
    byte[] data;
    int length;
    private boolean parsed;

    Reader(ImageReaderSpi spi) {
        super(spi);
    }

    /** Used by ImageIO.read(), instead of setInput() */
    void setData(byte[] data, int length) {
        this.data = data;
        this.length = length;
        input = data;
        ignoreMetadata = true;
    }

    public void setInput(Object input, boolean forwardOnly, boolean ignoreMetadata) {
        super.setInput(input, forwardOnly, ignoreMetadata);
        data = null;
        parsed = false;
        clear();
    }

    public void dispose() {
        data = null;
        clear();
    }

    private void load() throws IOException {
        if(input == null) throw new IllegalStateException("No input source set!");
        if(data == null) {
            ImageInputStream in = (ImageInputStream)input;
            long left = in.length() - in.getStreamPosition();
            data = new byte[left > 0 && left < 0x7FFFFFF ? (int)left + 1 : 8192];
            length = 0;
            int n;
            while((n = in.read(data, length, data.length - length)) > 0) {
                length += n;
                if(length == data.length) {
                    byte[] longer = new byte[2 * length];
                    System.arraycopy(data, 0, longer, 0, length);
                    data = longer;
                }
            }
            parsed = false;
        }
        if(parsed) return;
        try {
            parse();
        }
        catch(ArrayIndexOutOfBoundsException e) {
            throw new IIOException("Unexpected end of file", e);
        }
        parsed = true;
    }

    /* ----- what each format does ----- */

    /** Forgets all about the last file */
    void clear() {}

    /** Reads the sizes; may throw an ArrayIndexOutOfBoundsException when the file is too short */
    abstract void parse() throws IOException;

    int images() {
        return 1;
    }

    abstract int width(int index);

    abstract int height(int index);

    /** INDEX, GREY, RGB or RGBA */
    abstract int kind(int index);

    /** The colours for INDEX */
    IndexColorModel palette(int index) {
        return null;
    }

    abstract void decode(int index, Rows rows) throws IOException;

    /** What the file says about a picture, null: nothing */
    IIOMetadata metadata(int index) throws IOException {
        return null;
    }

    IIOMetadata streamMetadata() throws IOException {
        return null;
    }

    /* ----- help for them ----- */

    final int get(int at) throws IOException {
        if(at >= length) throw new IIOException("Unexpected end of file");
        return data[at] & 255;
    }

    final int big16(int at) throws IOException {
        return get(at) << 8 | get(at + 1);
    }

    final int big32(int at) throws IOException {
        return big16(at) << 16 | big16(at + 2);
    }

    final int little16(int at) throws IOException {
        return get(at) | get(at + 1) << 8;
    }

    final int little32(int at) throws IOException {
        return little16(at) | little16(at + 2) << 16;
    }

    /** Pictures larger than what the AWT can show are refused, as damaged ones often have such sizes */
    static void checkSize(int width, int height) throws IOException {
        if(width <= 0 || height <= 0 || width > 32000 || height > 32000) throw new IIOException("Bad size: " + width + " x " + height);
    }

    final void progress(int done, int all) {
        if(progressListeners != null) processImageProgress(100f * done / all);
    }

    final boolean aborted() {
        return abortRequested();
    }

    final void warn(String text) {
        processWarningOccurred(text);
    }

    /* ----- ImageReader ----- */

    private void check(int index) throws IOException {
        if(index < minIndex) throw new IndexOutOfBoundsException("imageIndex < minIndex!");
        load();
        if(index >= images()) throw new IndexOutOfBoundsException("imageIndex >= numImages!");
        if(seekForwardOnly) minIndex = index;
    }

    public int getNumImages(boolean allowSearch) throws IOException {
        if(input == null) throw new IllegalStateException("No input source set!");
        if(seekForwardOnly && allowSearch) throw new IllegalStateException("seekForwardOnly and allowSearch can't both be true!");
        load();
        return images();
    }

    public int getWidth(int index) throws IOException {
        check(index);
        return width(index);
    }

    public int getHeight(int index) throws IOException {
        check(index);
        return height(index);
    }

    /** The one in which the file has them first; the first that is not fast to draw */
    public Iterator getImageTypes(int index) throws IOException {
        check(index);
        ArrayList types = new ArrayList(3);
        int kind = kind(index);
        if(kind == INDEX) types.add(new ImageTypeSpecifier(Rows.image(1, 1, INDEX, palette(index))));
        else if(kind == GREY) types.add(type(BufferedImage.TYPE_BYTE_GRAY));
        if(kind != RGBA && kind != INDEX || kind == INDEX && !palette(index).hasAlpha()) {
            types.add(type(BufferedImage.TYPE_3BYTE_BGR));
            types.add(type(BufferedImage.TYPE_INT_RGB));
        }
        else {
            types.add(type(BufferedImage.TYPE_4BYTE_ABGR));
            types.add(type(BufferedImage.TYPE_INT_ARGB));
        }
        return types.iterator();
    }

    private static ImageTypeSpecifier type(int type) {
        return ImageTypeSpecifier.createFromBufferedImageType(type);
    }

    public IIOMetadata getStreamMetadata() throws IOException {
        load();
        return ignoreMetadata ? null : streamMetadata();
    }

    public IIOMetadata getImageMetadata(int index) throws IOException {
        check(index);
        return ignoreMetadata ? null : metadata(index);
    }

    public boolean isRandomAccessEasy(int index) throws IOException {
        check(index);
        return true;
    }

    public BufferedImage read(int index, ImageReadParam param) throws IOException {
        check(index);
        clearAbortRequest();
        int w = width(index), h = height(index), kind = kind(index);
        checkSize(w, h);
        BufferedImage image = null;
        if(param == null || param.getDestination() == null && param.getDestinationType() == null) {
            // (without the long way over the types)
            int right = w, bottom = h;
            if(param != null) {
                java.awt.Rectangle from = new java.awt.Rectangle(), to = new java.awt.Rectangle();
                computeRegions(param, w, h, null, from, to);
                right = to.x + to.width;
                bottom = to.y + to.height;
            }
            image = Rows.image(right, bottom, kind, kind == INDEX ? palette(index) : null);
        }
        else image = getDestination(param, getImageTypes(index), w, h);
        if(param != null && (param.getSourceBands() != null || param.getDestinationBands() != null))
            checkReadParamBandSettings(param, Math.max(kind, 1), image.getSampleModel().getNumBands());
        Rows rows = new Rows(param, w, h, kind, kind == INDEX ? palette(index) : null, image);
        processImageStarted(index);
        decode(index, rows);
        if(abortRequested()) processReadAborted();
        else {
            progress(1, 1);
            processImageComplete();
        }
        return image;
    }
}

/*
 * Writer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.io.IOException;
import javax.imageio.IIOImage;
import javax.imageio.ImageTypeSpecifier;
import javax.imageio.ImageWriteParam;
import javax.imageio.ImageWriter;
import javax.imageio.metadata.*;
import javax.imageio.spi.ImageWriterSpi;
import javax.imageio.stream.ImageOutputStream;

/** What the writers have in common */
abstract class Writer extends ImageWriter {
    private final String format;
    private final boolean palettes;
    ImageOutputStream out;
    /** Collects small pieces */
    final byte[] buffer = new byte[4096];
    int filled;

    Writer(ImageWriterSpi spi, String format, boolean palettes) {
        super(spi);
        this.format = format;
        this.palettes = palettes;
    }

    public void setOutput(Object output) {
        super.setOutput(output);
        out = (ImageOutputStream)output;
    }

    /** What the file says about a picture of this kind */
    abstract Meta meta(int kind, java.awt.image.IndexColorModel palette, ImageWriteParam param);

    /** Writes the picture; the metadata is of this format */
    abstract void write(Pixels p, Meta m, ImageWriteParam param) throws IOException;

    public IIOMetadata getDefaultStreamMetadata(ImageWriteParam param) {
        return null;
    }

    public IIOMetadata convertStreamMetadata(IIOMetadata in, ImageWriteParam param) {
        return null;
    }

    public IIOMetadata getDefaultImageMetadata(ImageTypeSpecifier type, ImageWriteParam param) {
        java.awt.image.ColorModel m = type.getColorModel();
        int kind = Pixels.kind(m, type.getNumBands(), palettes);
        return meta(kind, kind == Reader.INDEX ? (java.awt.image.IndexColorModel)m : null, param).done();
    }

    public IIOMetadata convertImageMetadata(IIOMetadata in, ImageTypeSpecifier type, ImageWriteParam param) {
        if(in == null) throw new IllegalArgumentException("inData == null!");
        if(type == null) throw new IllegalArgumentException("imageType == null!");
        return convert(in, (Meta)getDefaultImageMetadata(type, param));
    }

    /** Puts what the program (or another file) says into the metadata for this picture; null when it cannot be used */
    private Meta convert(IIOMetadata in, Meta m) {
        boolean own = format.equals(in.getNativeMetadataFormatName());
        if(!own && !in.isStandardMetadataFormatSupported()) return null;
        if(m.isReadOnly()) return m;
        try {
            String name = own ? format : IIOMetadataFormatImpl.standardMetadataFormatName;
            IIOMetadataNode fixed = own ? fixed(m) : null;
            m.mergeTree(name, in.getAsTree(name));
            // The size and kind of the pixels are those of this picture
            for(org.w3c.dom.Node n = fixed == null ? null : fixed.getFirstChild(); n != null; n = n.getNextSibling())
                m.root.replaceChild(n.cloneNode(true), m.element(n.getNodeName()));
        }
        catch(IIOInvalidTreeException e) {
            return null;
        }
        return m;
    }

    /** The nodes that describe the pixels, below one of any name */
    IIOMetadataNode fixed(Meta m) {
        return null;
    }

    public void write(IIOMetadata stream, IIOImage image, ImageWriteParam param) throws IOException {
        if(out == null) throw new IllegalStateException("output == null!");
        if(image == null) throw new IllegalArgumentException("image == null!");
        if(image.hasRaster()) throw new UnsupportedOperationException("image has a Raster!");
        clearAbortRequest();
        Pixels p = new Pixels(image, param, palettes);
        Meta m = meta(p.kind, p.palette, param);
        if(image.getMetadata() != null) {
            Meta all = convert(image.getMetadata(), m);
            if(all == null) processWarningOccurred(0, "The metadata cannot be used");
            else m = all;
        }
        filled = 0;
        processImageStarted(0);
        write(p, m, param);
        if(filled > 0) out.write(buffer, 0, filled);
        filled = 0;
        if(abortRequested()) processWriteAborted();
        else {
            progress(1, 1);
            processImageComplete();
        }
    }

    final void progress(int done, int all) {
        if(progressListeners != null) processImageProgress(100f * done / all);
    }

    final boolean aborted() {
        return abortRequested();
    }

    final void put(int b) throws IOException {
        if(filled == buffer.length) {
            out.write(buffer, 0, filled);
            filled = 0;
        }
        buffer[filled++] = (byte)b;
    }

    final void put(byte[] b, int offset, int n) throws IOException {
        if(filled + n > buffer.length) {
            out.write(buffer, 0, filled);
            filled = 0;
            if(n > buffer.length) {
                out.write(b, offset, n);
                return;
            }
        }
        System.arraycopy(b, offset, buffer, filled, n);
        filled += n;
    }

    /** From an attribute that a program may have set */
    static int limit(int v, int min, int max) {
        return v < min ? min : v > max ? max : v;
    }
}

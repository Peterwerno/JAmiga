/*
 * File:    java17/desktop/sun/awt/amiga/IlbmReader.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

package sun.awt.amiga;

import java.awt.Rectangle;
import java.awt.image.BufferedImage;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import javax.imageio.IIOException;
import javax.imageio.ImageReadParam;
import javax.imageio.ImageReader;
import javax.imageio.ImageTypeSpecifier;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.spi.ImageReaderSpi;
import javax.imageio.stream.ImageInputStream;

/** IFF ILBM for javax.imageio. */
public final class IlbmReader extends ImageReader {
    /** IIORegistry registers it */
    public static final class Spi extends ImageReaderSpi {
        public Spi() {
            super("JAmiga", "1.0", new String[] { "ilbm", "ILBM", "iff", "IFF" }, new String[] { "iff", "ilbm", "lbm" }, new String[] { "image/x-ilbm", "image/iff" },
                    "sun.awt.amiga.IlbmReader", new Class<?>[] { ImageInputStream.class }, null, false, null, null, null, null, false, null, null, null, null);
        }

        public boolean canDecodeInput(Object source) throws IOException {
            if (!(source instanceof ImageInputStream in)) return false;
            in.mark();
            try {
                byte[] b = new byte[12];
                in.readFully(b);
                return new String(b, 0, 0, 4).equals("FORM") && new String(b, 0, 8, 4).equals("ILBM");
            }
            catch (EOFException e) { return false; }
            finally { in.reset(); }
        }

        public ImageReader createReaderInstance(Object extension) { return new IlbmReader(this); }
        public String getDescription(Locale locale) { return "IFF ILBM"; }
    }

    private Ilbm header;
    private long start;

    IlbmReader(ImageReaderSpi spi) { super(spi); }

    public void setInput(Object input, boolean forward, boolean ignore) {
        super.setInput(input, forward, ignore);
        header = null;
        try { if (input != null) start = ((ImageInputStream)input).getStreamPosition(); }
        catch (IOException e) { start = 0; }
    }

    private Ilbm open(boolean onlyHeader) throws IOException {
        if (!(input instanceof ImageInputStream in)) throw new IllegalStateException("No input");
        in.seek(start);
        try {
            return new Ilbm(new InputStream() {
                public int read() throws IOException { return in.read(); }
                public int read(byte[] b, int offset, int length) throws IOException { return in.read(b, offset, length); }
            }, onlyHeader);
        }
        catch (EOFException e) { throw new IIOException("The file is too short", e); }
    }

    private Ilbm header(int index) throws IOException {
        if (index != 0) throw new IndexOutOfBoundsException();
        if (header == null) header = open(true);
        return header;
    }

    public int getNumImages(boolean search) { return 1; }
    public int getWidth(int index) throws IOException { return header(index).width; }
    public int getHeight(int index) throws IOException { return header(index).height; }
    public IIOMetadata getStreamMetadata() { return null; }
    public IIOMetadata getImageMetadata(int index) { return null; }

    public Iterator<ImageTypeSpecifier> getImageTypes(int index) throws IOException {
        List<ImageTypeSpecifier> one = Collections.singletonList(ImageTypeSpecifier.createFromBufferedImageType(header(index).transparent ? BufferedImage.TYPE_INT_ARGB : BufferedImage.TYPE_INT_RGB));
        return one.iterator();
    }

    public BufferedImage read(int index, ImageReadParam param) throws IOException {
        Ilbm size = header(index);
        clearAbortRequest();
        BufferedImage to = getDestination(param, getImageTypes(index), size.width, size.height);
        Rectangle from = new Rectangle(), part = new Rectangle();
        computeRegions(param, size.width, size.height, to, from, part);
        int stepX = param == null ? 1 : param.getSourceXSubsampling(), stepY = param == null ? 1 : param.getSourceYSubsampling();
        processImageStarted(index);
        Ilbm picture = open(false);
        int[] row = new int[size.width], line = new int[part.width];
        for (int y = 0, out = 0; out < part.height; y++) {
            picture.row(row);
            if (y < from.y || (y - from.y) % stepY != 0) continue;
            for (int x = 0; x < part.width; x++) line[x] = row[from.x + x * stepX];
            to.setRGB(part.x, part.y + out++, part.width, 1, line, 0, part.width);
            processImageProgress(100f * out / part.height);
            if (abortRequested()) {
                processReadAborted();
                return to;
            }
        }
        processImageComplete();
        return to;
    }
}

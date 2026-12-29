/*
 * Rows.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.Rectangle;
import java.awt.image.*;
import java.util.Hashtable;
import javax.imageio.ImageReadParam;
import gnu.java.awt.image.ImageState;

/**
 * Takes the rows of a picture from a reader and puts them into a
 * BufferedImage: the part of them that the program wants, in the way in
 * which that image stores its pixels.
 */
final class Rows {
    /** What to take from the picture, and where it goes */
    final Rectangle from = new Rectangle(), to = new Rectangle();
    final int stepX, stepY;
    private final int kind, size;
    private final int[] colours;            // of a palette
    private final int[] sourceBands, bands; // null: all

    private final BufferedImage image;
    private final WritableRaster raster;

    /** With a byte for each part of the colour; null: something else */
    private byte[] bytes;
    /** With 0xAARRGGBB */
    private int[] ints;
    /** The first pixel, between two pixels, between two rows */
    private int offset, stride, scan;
    /** Where red, green, blue and alpha are in a pixel; the palette index and grey are "red" */
    private int[] at;
    private boolean opaque;
    private int[] line;

    Rows(ImageReadParam param, int width, int height, int kind, IndexColorModel palette, BufferedImage image) {
        this.kind = kind;
        this.image = image;
        size = Math.max(kind, 1);
        stepX = param == null ? 1 : param.getSourceXSubsampling();
        stepY = param == null ? 1 : param.getSourceYSubsampling();
        sourceBands = param == null ? null : param.getSourceBands();
        bands = param == null ? null : param.getDestinationBands();
        regions(param, width, height, image, from, to);
        Object state = image.getProperty(ImageState.NAME, null);
        if(state instanceof ImageState) {
            // Not image.getRaster(): after that each drawing would look at all pixels again
            ((ImageState)state).write();
            raster = image.getRaster((ImageState)state);
        }
        else raster = image.getRaster();
        if(kind == Reader.INDEX) {
            colours = new int[256];
            for(int i = 0; i < 256; i++) colours[i] = i < palette.getMapSize() ? palette.getRGB(i) : 0xFF000000;
        }
        else colours = null;
        if(sourceBands == null && bands == null) fast(palette);
    }

    /** (the method of ImageReader can only be called by its subclasses) */
    private static void regions(ImageReadParam param, int w, int h, BufferedImage image, Rectangle from, Rectangle to) {
        Helper.regions(param, w, h, image, from, to);
    }

    /** A new image */
    static BufferedImage image(int w, int h, int kind, IndexColorModel palette) {
        int size = Math.max(kind, 1);
        int[] order = kind == Reader.RGB ? new int[] { 2, 1, 0 } : kind == Reader.RGBA ? new int[] { 3, 2, 1, 0 } : new int[] { 0 };
        WritableRaster r = Raster.createInterleavedRaster(new DataBufferByte(w * h * size), w, h, w * size, size, order, null);
        if(kind == Reader.INDEX) return new BufferedImage(palette, r, false, new Hashtable());
        return new BufferedImage(model(kind), r, false, new Hashtable());
    }

    private static final ColorModel[] models = new ColorModel[5];

    private static ColorModel model(int kind) {
        if(models[kind] == null)
            models[kind] = new BufferedImage(1, 1, kind == Reader.GREY ? BufferedImage.TYPE_BYTE_GRAY :
                kind == Reader.RGB ? BufferedImage.TYPE_3BYTE_BGR : BufferedImage.TYPE_4BYTE_ABGR).getColorModel();
        return models[kind];
    }

    /** Looks if the array of the image can be filled directly */
    private void fast(IndexColorModel palette) {
        DataBuffer buffer = raster.getDataBuffer();
        SampleModel model = raster.getSampleModel();
        ColorModel cm = image.getColorModel();
        int x = raster.getMinX() - raster.getSampleModelTranslateX(), y = raster.getMinY() - raster.getSampleModelTranslateY();
        if(buffer.getNumBanks() != 1 || image.isAlphaPremultiplied()) return;
        if(buffer instanceof DataBufferByte && model instanceof ComponentSampleModel) {
            ComponentSampleModel m = (ComponentSampleModel)model;
            int[] order = m.getBandOffsets();
            if(cm instanceof IndexColorModel) {
                // The same palette, or grey tones as in TYPE_BYTE_GRAY
                if(kind == Reader.INDEX ? !cm.equals(palette) : kind != Reader.GREY || image.getType() != BufferedImage.TYPE_BYTE_GRAY) return;
            }
            else if(order.length < 3 || order.length > 4 || !cm.getColorSpace().isCS_sRGB()) return;
            stride = m.getPixelStride();
            scan = m.getScanlineStride();
            at = order;
            offset = buffer.getOffset() + y * scan + x * stride;
            bytes = ((DataBufferByte)buffer).getData();
        }
        else if(buffer instanceof DataBufferInt && model instanceof SinglePixelPackedSampleModel && cm instanceof DirectColorModel) {
            DirectColorModel d = (DirectColorModel)cm;
            if(d.getRedMask() != 0xFF0000 || d.getGreenMask() != 0xFF00 || d.getBlueMask() != 0xFF) return;
            opaque = d.hasAlpha();
            stride = 1;
            scan = ((SinglePixelPackedSampleModel)model).getScanlineStride();
            offset = buffer.getOffset() + y * scan + x;
            ints = ((DataBufferInt)buffer).getData();
        }
    }

    /** No row from this one on is needed (when they come from top to bottom) */
    boolean done(int y) {
        return y >= from.y + from.height;
    }

    boolean wants(int y) {
        return y >= from.y && y < from.y + from.height && (stepY == 1 || (y - from.y) % stepY == 0);
    }

    /**
     * A row, in any order
     *
     * @param b (byte[]) red, green, blue and alpha; grey; or the index
     * @param s (int) where the row starts
     */
    void row(int y, byte[] b, int s) {
        if(!wants(y)) return;
        put(stepY == 1 ? y - from.y : (y - from.y) / stepY, b, s + from.x * size, stepX * size);
    }

    /** A row that has only the pixels that are wanted; y counts these rows */
    void packed(int y, byte[] b, int s) {
        put(y, b, s, size);
    }

    private void put(int y, byte[] b, int s, int step) {
        y += to.y;
        int n = to.width;
        if(bytes != null) toBytes(offset + y * scan + to.x * stride, b, s, step, n);
        else if(ints != null) toInts(offset + y * scan + to.x, b, s, step, n);
        else toImage(y, b, s, step, n);
    }

    private void toBytes(int d, byte[] b, int s, int step, int n) {
        byte[] bytes = this.bytes;
        int stride = this.stride;
        if(at.length == 1) {
            d += at[0];
            if(step == 1 && stride == 1) System.arraycopy(b, s, bytes, d, n);
            else for(; n > 0; n--, s += step, d += stride) bytes[d] = b[s];
            return;
        }
        int red = at[0], green = at[1], blue = at[2];
        if(kind == Reader.INDEX) {
            int[] colours = this.colours;
            int alpha = at.length > 3 ? at[3] : -1;
            for(; n > 0; n--, s += step, d += stride) {
                int c = colours[b[s] & 255];
                bytes[d + red] = (byte)(c >> 16);
                bytes[d + green] = (byte)(c >> 8);
                bytes[d + blue] = (byte)c;
                if(alpha >= 0) bytes[d + alpha] = (byte)(c >> 24);
            }
            return;
        }
        if(at.length > 3) {
            int k = d + at[3];
            if(kind == Reader.RGBA) for(int i = 0, q = s + 3; i < n; i++, q += step, k += stride) bytes[k] = b[q];
            else for(int i = 0; i < n; i++, k += stride) bytes[k] = (byte)255;
        }
        if(kind == Reader.GREY)
            for(; n > 0; n--, s += step, d += stride) bytes[d + red] = bytes[d + green] = bytes[d + blue] = b[s];
        else for(; n > 0; n--, s += step, d += stride) {
            bytes[d + red] = b[s];
            bytes[d + green] = b[s + 1];
            bytes[d + blue] = b[s + 2];
        }
    }

    private void toInts(int d, byte[] b, int s, int step, int n) {
        int[] ints = this.ints;
        int alpha = opaque ? 0xFF000000 : 0;
        switch(kind) {
            case Reader.INDEX:
                int[] colours = this.colours;
                int mask = opaque ? -1 : 0xFFFFFF;
                for(; n > 0; n--, s += step) ints[d++] = colours[b[s] & 255] & mask;
                break;
            case Reader.GREY:
                for(; n > 0; n--, s += step) ints[d++] = (b[s] & 255) * 0x10101 | alpha;
                break;
            case Reader.RGB:
                for(; n > 0; n--, s += step) ints[d++] = (b[s] & 255) << 16 | (b[s + 1] & 255) << 8 | b[s + 2] & 255 | alpha;
                break;
            default:
                if(opaque) for(; n > 0; n--, s += step)
                    ints[d++] = b[s + 3] << 24 | (b[s] & 255) << 16 | (b[s + 1] & 255) << 8 | b[s + 2] & 255;
                else for(; n > 0; n--, s += step)
                    ints[d++] = (b[s] & 255) << 16 | (b[s + 1] & 255) << 8 | b[s + 2] & 255;
        }
    }

    /** An image of any other kind, or only some bands */
    private void toImage(int y, byte[] b, int s, int step, int n) {
        if(line == null) line = new int[n];
        if(sourceBands == null && bands == null) {
            for(int i = 0; i < n; i++, s += step) line[i] = kind == Reader.INDEX ? colours[b[s] & 255] :
                kind == Reader.GREY ? (b[s] & 255) * 0x10101 | 0xFF000000 :
                (kind == Reader.RGBA ? b[s + 3] << 24 : 0xFF000000) | (b[s] & 255) << 16 | (b[s + 1] & 255) << 8 | b[s + 2] & 255;
            image.setRGB(to.x, y, n, 1, line, 0, n);
            return;
        }
        int count = sourceBands != null ? sourceBands.length : bands.length;
        for(int k = 0; k < count; k++) {
            int q = s + (sourceBands == null ? k : sourceBands[k]);
            for(int i = 0; i < n; i++, q += step) line[i] = b[q] & 255;
            raster.setSamples(to.x, y, n, 1, bands == null ? k : bands[k], line);
        }
    }

    /* ----- for the decoders in C ----- */

    /** The array that a decoder can fill itself, null: only row() works */
    byte[] array() {
        return bytes != null && (at.length == 1 || kind != Reader.INDEX) ? bytes : null;
    }

    /** What the decoder must know for that, see Native.decode() */
    int[] box() {
        int d = offset + to.y * scan + to.x * stride;
        boolean colour = at.length >= 3;
        return new int[] { from.x, from.y, stepX, stepY, to.width, to.height, scan, stride,
            colour ? d + at[0] : -1, d + at[colour ? 1 : 0], colour ? d + at[2] : -1, at.length > 3 ? d + at[3] : -1 };
    }
}

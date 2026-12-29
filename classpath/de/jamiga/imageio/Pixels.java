/*
 * Pixels.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.Rectangle;
import java.awt.image.*;
import javax.imageio.IIOImage;
import javax.imageio.IIOParam;
import gnu.java.awt.image.ImageState;

/** Gives the writers the rows of an image, one byte for each part of a colour */
final class Pixels {
    /** What the rows have, as in Reader */
    final int kind, width, height;
    final IndexColorModel palette;
    private final int size, startX, startY, stepX, stepY, count;
    private final int[] bands;
    private final Raster raster;
    private final ColorModel model;

    private byte[] bytes;
    private int[] ints;
    private int offset, stride, scan;
    private int[] at;
    /** Indices, to be written as colours */
    private int[] colours;
    private final boolean grey;
    private Object element;
    private int[] samples;

    /** Is it a grey picture, with a palette or without? */
    private static boolean isGrey(ColorModel m, int bands) {
        if(!(m instanceof IndexColorModel)) return bands == 1 && !m.hasAlpha();
        IndexColorModel p = (IndexColorModel)m;
        if(p.getMapSize() != 256 || p.hasAlpha()) return false;
        for(int i = 0; i < 256; i++) if(p.getRGB(i) != (0xFF000000 | i * 0x10101)) return false;
        return true;
    }

    static int kind(ColorModel m, int bands, boolean index) {
        if(isGrey(m, bands)) return Reader.GREY;
        if(m instanceof IndexColorModel && index && ((IndexColorModel)m).getMapSize() <= 256) return Reader.INDEX;
        return m.hasAlpha() ? Reader.RGBA : Reader.RGB;
    }

    /** @param index (boolean) the format has palettes */
    Pixels(IIOImage image, IIOParam param, boolean index) {
        RenderedImage r = image.getRenderedImage();
        if(r instanceof BufferedImage) {
            BufferedImage b = (BufferedImage)r;
            Object state = b.getProperty(ImageState.NAME, null);
            if(state instanceof ImageState) {
                ((ImageState)state).read();
                raster = b.getRaster((ImageState)state);
            }
            else raster = b.getRaster();
        }
        else raster = r.getData();
        model = r.getColorModel();
        Rectangle area = new Rectangle(raster.getMinX(), raster.getMinY(), raster.getWidth(), raster.getHeight());
        if(param != null) {
            Rectangle wanted = param.getSourceRegion();
            if(wanted != null) {
                wanted.translate(area.x, area.y);
                area = area.intersection(wanted);
            }
            int x = param.getSubsamplingXOffset(), y = param.getSubsamplingYOffset();
            area = new Rectangle(area.x + x, area.y + y, area.width - x, area.height - y);
            stepX = param.getSourceXSubsampling();
            stepY = param.getSourceYSubsampling();
            bands = param.getSourceBands();
        }
        else {
            stepX = stepY = 1;
            bands = null;
        }
        if(area.width <= 0 || area.height <= 0) throw new IllegalArgumentException("Empty source region!");
        startX = area.x;
        startY = area.y;
        width = (area.width + stepX - 1) / stepX;
        height = (area.height + stepY - 1) / stepY;
        count = raster.getNumBands();
        if(bands != null) {
            if(bands.length == 2 || bands.length > 4) throw new IllegalArgumentException("Cannot write " + bands.length + " bands");
            for(int i = 0; i < bands.length; i++) if(bands[i] >= count) throw new IllegalArgumentException("Bad band");
            kind = bands.length;
            grey = false;
            palette = null;
            size = kind;
            return;
        }
        grey = isGrey(model, count);
        kind = kind(model, count, index);
        palette = kind == Reader.INDEX ? (IndexColorModel)model : null;
        size = Math.max(1, kind);
        fast();
    }

    private void fast() {
        DataBuffer buffer = raster.getDataBuffer();
        SampleModel m = raster.getSampleModel();
        if(buffer.getNumBanks() != 1 || model.isAlphaPremultiplied() && model.hasAlpha()) return;
        int x = startX - raster.getSampleModelTranslateX(), y = startY - raster.getSampleModelTranslateY();
        if(buffer instanceof DataBufferByte && m instanceof ComponentSampleModel) {
            ComponentSampleModel c = (ComponentSampleModel)m;
            boolean index = model instanceof IndexColorModel;
            if(!index && count != size) return;
            if(!index && count >= 3 && !model.getColorSpace().isCS_sRGB()) return;
            if(index && kind >= Reader.RGB) {
                IndexColorModel p = (IndexColorModel)model;
                colours = new int[256];
                for(int i = 0; i < p.getMapSize() && i < 256; i++) colours[i] = p.getRGB(i);
            }
            at = c.getBandOffsets();
            stride = c.getPixelStride();
            scan = c.getScanlineStride();
            bytes = ((DataBufferByte)buffer).getData();
        }
        else if(buffer instanceof DataBufferInt && m instanceof SinglePixelPackedSampleModel && model instanceof DirectColorModel) {
            DirectColorModel d = (DirectColorModel)model;
            if(d.getRedMask() != 0xFF0000 || d.getGreenMask() != 0xFF00 || d.getBlueMask() != 0xFF) return;
            stride = 1;
            scan = ((SinglePixelPackedSampleModel)m).getScanlineStride();
            ints = ((DataBufferInt)buffer).getData();
        }
        offset = buffer.getOffset() + y * scan + x * stride;
        scan *= stepY;
        stride *= stepX;
    }

    void row(int y, byte[] out, int d) {
        int n = width, s = offset + y * scan;
        if(ints != null) {
            int[] ints = this.ints;
            int step = stride;
            if(kind == Reader.RGB) for(; n > 0; n--, s += step, d += 3) {
                int c = ints[s];
                out[d] = (byte)(c >> 16);
                out[d + 1] = (byte)(c >> 8);
                out[d + 2] = (byte)c;
            }
            else for(; n > 0; n--, s += step) d = put(ints[s], out, d);
        }
        else if(bytes != null) {
            byte[] bytes = this.bytes;
            int step = stride;
            if(colours != null) {
                s += at[0];
                for(; n > 0; n--, s += step) d = put(colours[bytes[s] & 255], out, d);
            }
            else if(size == 1) {
                s += at[0];
                if(step == 1) System.arraycopy(bytes, s, out, d, n);
                else for(; n > 0; n--, s += step) out[d++] = bytes[s];
            }
            else {
                int red = at[0], green = at[1], blue = at[2], k = size;
                if(k == 4) for(int i = 0, q = s + at[3], e = d + 3; i < n; i++, q += step, e += 4) out[e] = bytes[q];
                for(; n > 0; n--, s += step, d += k) {
                    out[d] = bytes[s + red];
                    out[d + 1] = bytes[s + green];
                    out[d + 2] = bytes[s + blue];
                }
            }
        }
        else slow(startY + y * stepY, out, d);
    }

    private int put(int c, byte[] out, int d) {
        out[d++] = (byte)(c >> 16);
        out[d++] = (byte)(c >> 8);
        out[d++] = (byte)c;
        if(kind == Reader.RGBA) out[d++] = (byte)(c >> 24);
        return d;
    }

    /** Images of any kind, and single bands */
    private void slow(int y, byte[] out, int d) {
        if(size == 1 || bands != null) {
            for(int k = 0; k < size; k++) {
                int band = bands == null ? 0 : bands[k], bits = raster.getSampleModel().getSampleSize(band);
                samples = raster.getSamples(raster.getMinX(), y, raster.getWidth(), 1, band, samples);
                for(int x = 0, s = startX - raster.getMinX(); x < width; x++, s += stepX) {
                    int v = samples[s];
                    if(kind != Reader.INDEX && bits < 8) v = v * 255 / ((1 << bits) - 1);
                    out[d + k + x * size] = (byte)(bits > 8 ? v >> bits - 8 : v);
                }
            }
            return;
        }
        for(int x = 0; x < width; x++) {
            element = raster.getDataElements(startX + x * stepX, y, element);
            d = put(model.getRGB(element), out, d);
        }
    }
}

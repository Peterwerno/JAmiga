/*
 * BufferedPicture.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import gnu.java.awt.image.ImageState;
import java.awt.Graphics2D;
import java.awt.image.*;
import de.jamiga.intuition.BitMap;

/**
 * The bitplanes of a BufferedImage. They are made when it is drawn for the
 * first time and are used again as long as its pixels stay the same.
 *
 * What a program draws with createGraphics() goes into bitplanes too, as
 * the Amiga does it much faster than Java could write single pixels. When
 * the program asks for the pixels, they are read back, in the colours that
 * the screen has.
 */
final class BufferedPicture implements ImageState.Copy {
    private final BufferedImage image;
    private final ImageState state;
    private final int width, height;
    /** Made from the pixels */
    private BitMap picture;
    /** What createGraphics() draws into, null until then */
    private BitMap screen;

    private BufferedPicture(BufferedImage image, ImageState state) {
        this.image = image;
        this.state = state;
        width = image.getWidth();
        height = image.getHeight();
    }

    static BufferedPicture of(BufferedImage image) {
        ImageState state = (ImageState)image.getProperty(ImageState.NAME, null);
        synchronized(state) {
            if(state.copy == null) state.copy = new BufferedPicture(image, state);
            return (BufferedPicture)state.copy;
        }
    }

    /** The bitplanes to draw */
    BitMap picture() {
        synchronized(state) {
            boolean old = state.written || state.shared;
            if(screen != null) {
                if(old) load();
                return screen;
            }
            if(picture == null || old) {
                if(picture != null) picture.close();
                picture = convert();
                state.written = false;
            }
            return picture;
        }
    }

    Graphics2D createGraphics() {
        synchronized(state) {
            if(screen == null) {
                boolean alpha = image.getColorModel().hasAlpha();
                screen = new BitMap(width, height, true, alpha);
                if(state.written || state.shared) load();
                else if(!alpha) {
                    // All pixels are 0
                    screen.getRastPort().rectFill(new IntuiWindowGfx(screen).penOf(java.awt.Color.black), 0, 0, width - 1, height - 1);
                    screen.getRastPort().setChanged(false);
                }
                if(picture != null) picture.close();
                picture = null;
            }
            else if(state.written || state.shared) load();
            IntuiWindowGfx g = new IntuiWindowGfx(screen);
            g.setColor(java.awt.Color.white);
            g.setBackground(java.awt.Color.black);
            return g;
        }
    }

    /** Copies the pixels to the bitplanes that a program draws into */
    private void load() {
        BitMap b = convert();
        de.jamiga.intuition.RastPort rp = screen.getRastPort();
        if(rp.hasMask()) rp.rectFill(de.jamiga.intuition.RastPort.TRANSPARENT, 0, 0, width - 1, height - 1);
        rp.drawBitMap(b, 0, 0, 0, 0, width, height);
        rp.setChanged(false);
        b.close();
        state.written = false;
    }

    public void read() {
        synchronized(state) {
            if(screen == null || !screen.getRastPort().isChanged()) return;
            // (setRGB() comes back here)
            screen.getRastPort().setChanged(false);
            int[] pixels = screen.getPixels();
            if(pixels == null) return;
            int[] data = data();
            if(data != null) {
                int offset = offset(), scan = scan();
                for(int y = 0; y < height; y++) System.arraycopy(pixels, y * width, data, offset + y * scan, width);
            }
            else image.setRGB(0, 0, width, height, pixels, 0, width);
            state.written = false;
        }
    }

    /* ----- the pixels ----- */

    /** The array with 0xAARRGGBB for each pixel, null when they are something else */
    private int[] data() {
        WritableRaster r = image.getRaster(state);
        if(!(r.getDataBuffer() instanceof DataBufferInt) || !(r.getSampleModel() instanceof SinglePixelPackedSampleModel) ||
           !(image.getColorModel() instanceof DirectColorModel) || image.isAlphaPremultiplied()) return null;
        DirectColorModel m = (DirectColorModel)image.getColorModel();
        if(m.getRedMask() != 0xFF0000 || m.getGreenMask() != 0xFF00 || m.getBlueMask() != 0xFF) return null;
        return ((DataBufferInt)r.getDataBuffer()).getData();
    }

    private int scan() {
        return ((SinglePixelPackedSampleModel)image.getRaster(state).getSampleModel()).getScanlineStride();
    }

    private int offset() {
        // (a part of a larger image)
        Raster r = image.getRaster(state);
        return r.getDataBuffer().getOffset() + (r.getMinY() - r.getSampleModelTranslateY()) * scan() + r.getMinX() - r.getSampleModelTranslateX();
    }

    /** Makes bitplanes from the pixels */
    private BitMap convert() {
        BitMap b = new BitMap(width, height, false);
        if(!b.start(width, height, false)) return b;
        int[] data = data(), row = new int[width];
        boolean alpha = image.getColorModel().hasAlpha();
        if(data == null && bytes(b, row)) {
            b.finish();
            return b;
        }
        if(data != null && alpha) b.setPixels(0, 0, width, height, data, offset(), scan());
        else {
            int offset = data == null ? 0 : offset(), scan = data == null ? 0 : scan();
            for(int y = 0; y < height; y++, offset += scan) {
                if(data != null) for(int x = 0; x < width; x++) row[x] = data[offset + x] | 0xFF000000;
                else pixels(y, row);
                b.setPixels(0, y, width, 1, row, 0, width);
            }
        }
        b.finish();
        return b;
    }

    /** Images with one byte for each part of the colour, as javax.imageio makes them; false: it is something else */
    private boolean bytes(BitMap b, int[] row) {
        Raster r = image.getRaster(state);
        ColorModel m = image.getColorModel();
        if(!(r.getDataBuffer() instanceof DataBufferByte) || r.getDataBuffer().getNumBanks() != 1 ||
           !(r.getSampleModel() instanceof ComponentSampleModel) || image.isAlphaPremultiplied()) return false;
        ComponentSampleModel c = (ComponentSampleModel)r.getSampleModel();
        byte[] data = ((DataBufferByte)r.getDataBuffer()).getData();
        int[] order = c.getBandOffsets();
        int scan = c.getScanlineStride(), step = c.getPixelStride();
        int offset = r.getDataBuffer().getOffset() + (r.getMinY() - r.getSampleModelTranslateY()) * scan +
                     (r.getMinX() - r.getSampleModelTranslateX()) * step;
        if(m instanceof IndexColorModel) {
            if(step != 1 || order.length != 1) return false;
            int[] colours = new int[256];
            for(int i = Math.min(256, ((IndexColorModel)m).getMapSize()); i-- > 0;) colours[i] = m.getRGB(i);
            b.setPixels(0, 0, width, height, data, colours, offset + order[0], scan);
            return true;
        }
        if(order.length < 3 || order.length > 4 || !m.getColorSpace().isCS_sRGB()) return false;
        int red = order[0], green = order[1], blue = order[2], alpha = order.length > 3 && m.hasAlpha() ? order[3] : -1;
        for(int y = 0; y < height; y++, offset += scan) {
            int at = offset;
            if(alpha < 0) for(int x = 0; x < row.length; x++, at += step)
                row[x] = 0xFF000000 | (data[at + red] & 255) << 16 | (data[at + green] & 255) << 8 | data[at + blue] & 255;
            else for(int x = 0; x < row.length; x++, at += step)
                row[x] = data[at + alpha] << 24 | (data[at + red] & 255) << 16 | (data[at + green] & 255) << 8 | data[at + blue] & 255;
            b.setPixels(0, y, width, 1, row, 0, width);
        }
        return true;
    }

    private void pixels(int y, int[] row) {
        Raster r = image.getRaster(state);
        ColorModel m = image.getColorModel();
        Object pixel = null;
        for(int x = 0; x < row.length; x++) row[x] = m.getRGB(pixel = r.getDataElements(x, y, pixel));
    }
}

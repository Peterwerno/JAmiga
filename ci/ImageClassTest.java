import java.awt.*;
import java.awt.geom.AffineTransform;
import java.awt.image.*;
import java.util.Hashtable;

/**
 * Tests java.awt.image without a screen: filters, MemoryImageSource,
 * PixelGrabber and the colour models. The output must be the same as with
 * Sun's JDK 8 (the workflow compares them).
 */
public class ImageClassTest {
    static final int W = 13, H = 9;
    static int[] pix = new int[W * H];
    static byte[] ind = new byte[W * H];

    static void show(String name, ImageProducer p, int x, int y, int w, int h) throws Exception {
        PixelGrabber g = new PixelGrabber(image(p), x, y, w, h, true);
        boolean ok = g.grabPixels();
        int[] r = (int[])g.getPixels();
        StringBuffer s = new StringBuffer();
        int sum = 0;
        for(int i = 0; r != null && i < r.length; i++) {
            sum = sum * 31 + r[i];
            if(i < 6 || i == r.length - 1) s.append(' ').append(Integer.toHexString(r[i]));
        }
        System.out.println(name + ": " + ok + " " + (g.getStatus() & (ImageObserver.ALLBITS | ImageObserver.FRAMEBITS | ImageObserver.ERROR | ImageObserver.ABORT)) + " " + g.getWidth() + "x" + g.getHeight() + " " + Integer.toHexString(sum) + s);
    }

    static ImageProducer filter(ImageProducer p, ImageFilter f) {
        return new FilteredImageSource(p, f);
    }

    static class Swap extends RGBImageFilter {
        Swap(boolean index) { canFilterIndexColorModel = index; }
        public int filterRGB(int x, int y, int rgb) {
            if(x >= 0) rgb += x + 256 * y;
            return rgb & 0xff00ff00 | (rgb >> 16) & 0xff | (rgb & 0xff) << 16;
        }
    }

    public static void main(String[] args) throws Exception {
        byte[] r = new byte[256], g = new byte[256], b = new byte[256], a = new byte[256];
        for(int i = 0; i < 256; i++) {
            r[i] = (byte)i;
            g[i] = (byte)(255 - i);
            b[i] = (byte)(i * 7);
            a[i] = (byte)(i * 3);
        }
        for(int i = 0; i < pix.length; i++) {
            pix[i] = 0xff000000 | i * 0x10305;
            ind[i] = (byte)(i * 5);
        }
        IndexColorModel[] m = {
            new IndexColorModel(8, 256, r, g, b),
            new IndexColorModel(8, 256, r, g, b, 40),
            new IndexColorModel(8, 256, r, g, b, a),
            new IndexColorModel(4, 16, r, g, b),
        };
        for(int i = 0; i < m.length; i++) {
            ColorModel c = m[i];
            System.out.println("index " + i + ": " + c.getPixelSize() + " " + c.hasAlpha() + " " + c.getTransparency() + " " + c.getNumComponents()
                + " " + c.getTransferType() + " " + m[i].getMapSize() + " " + m[i].getTransparentPixel() + " " + m[i].isValid(15) + m[i].isValid(16) + m[i].isValid()
                + " " + Integer.toHexString(c.getRGB(12)) + " " + c.getRed(12) + " " + c.getGreen(12) + " " + c.getBlue(12) + " " + c.getAlpha(12));
        }
        ColorModel[] d = {
            ColorModel.getRGBdefault(),
            new DirectColorModel(24, 0xff0000, 0xff00, 0xff),
            new DirectColorModel(24, 0xff, 0xff00, 0xff0000),
            new DirectColorModel(16, 0xf000, 0x0f00, 0x00f0, 0x000f),
        };
        for(int i = 0; i < d.length; i++) {
            ColorModel c = d[i];
            System.out.println("direct " + i + ": " + c.getPixelSize() + " " + c.hasAlpha() + " " + Integer.toHexString(c.getRGB(0x80c07a39)) + " " + c.getAlpha(0x1234));
        }
        System.out.println("default " + (ColorModel.getRGBdefault() == ColorModel.getRGBdefault()));

        ImageProducer rgb = new MemoryImageSource(W, H, pix, 0, W);
        ImageProducer index = new MemoryImageSource(W, H, m[0], ind, 0, W);
        ImageProducer clear = new MemoryImageSource(W, H, m[1], ind, 0, W);
        show("all", rgb, 0, 0, -1, -1);
        show("part", rgb, 3, 2, 5, 4);
        show("index", index, 0, 0, -1, -1);
        show("transparent", clear, 0, 0, -1, -1);
        show("offset", new MemoryImageSource(5, 4, pix, 15, W), 0, 0, -1, -1);
        show("crop", filter(rgb, new CropImageFilter(4, 3, 6, 5)), 0, 0, -1, -1);
        show("crop index", filter(index, new CropImageFilter(4, 3, 6, 5)), 0, 0, -1, -1);
        show("replicate 5x4", filter(rgb, new ReplicateScaleFilter(5, 4)), 0, 0, -1, -1);
        show("replicate 30x20", filter(rgb, new ReplicateScaleFilter(30, 20)), 0, 0, -1, -1);
        show("replicate index", filter(index, new ReplicateScaleFilter(26, -1)), 0, 0, -1, -1);
        show("rgb filter", filter(rgb, new Swap(false)), 0, 0, -1, -1);
        show("index filter", filter(index, new Swap(true)), 0, 0, -1, -1);
        show("index as rgb", filter(index, new Swap(false)), 0, 0, -1, -1);
        show("two filters", filter(filter(rgb, new CropImageFilter(1, 1, 8, 6)), new Swap(false)), 0, 0, -1, -1);
        System.out.println("source unchanged " + (pix[20] == (0xff000000 | 20 * 0x10305)));

        // Mean values: rounding may differ by a little
        int[] flat = new int[12 * 8];
        for(int i = 0; i < flat.length; i++) flat[i] = (i % 12) / 3 % 2 == 0 ? 0xff204060 : 0xffa0c0e0;
        show("smooth", filter(new MemoryImageSource(12, 8, flat, 0, 12), new AreaAveragingScaleFilter(4, 2)), 0, 0, -1, -1);
        show("smooth up", filter(new MemoryImageSource(12, 8, flat, 0, 12), new AreaAveragingScaleFilter(24, 16)), 0, 0, -1, -1);
        PixelGrabber mean = new PixelGrabber(image(filter(new MemoryImageSource(12, 8, flat, 0, 12), new AreaAveragingScaleFilter(2, 2))), 0, 0, 2, 2, true);
        mean.grabPixels();
        int v = ((int[])mean.getPixels())[1];
        System.out.println("mean " + (Math.abs((v >> 16 & 255) - 0x60) <= 1) + (Math.abs((v & 255) - 0xa0) <= 1));

        // Bytes without conversion
        PixelGrabber bytes = new PixelGrabber(image(index), 0, 0, W, H, false);
        bytes.grabPixels();
        System.out.println("bytes " + (bytes.getPixels() instanceof byte[]) + " " + ((byte[])bytes.getPixels())[30] + " " + (bytes.getColorModel() == m[0]));

        // An animation: the program changes its array
        MemoryImageSource anim = new MemoryImageSource(W, H, pix, 0, W);
        anim.setAnimated(true);
        Log log = new Log();
        anim.startProduction(log);
        pix[0] = 0x12345678;
        anim.newPixels(0, 0, 3, 2);
        anim.newPixels(11, 7, 9, 9);
        anim.newPixels(1, 1, 2, 2, false);
        anim.setFullBufferUpdates(true);
        anim.newPixels(1, 1, 2, 2);
        filters();
    }

    static Image image(final ImageProducer p) {
        return new Image() {
            public int getWidth(ImageObserver o) { return W; }
            public int getHeight(ImageObserver o) { return H; }
            public ImageProducer getSource() { return p; }
            public Graphics getGraphics() { return null; }
            public Object getProperty(String s, ImageObserver o) { return null; }
            public void flush() {}
        };
    }

    static class Log implements ImageConsumer {
        public void setDimensions(int w, int h) { System.out.println("size " + w + " " + h); }
        public void setProperties(Hashtable p) {}
        public void setColorModel(ColorModel c) {}
        public void setHints(int h) {}
        public void setPixels(int x, int y, int w, int h, ColorModel c, byte[] p, int o, int s) {}
        public void setPixels(int x, int y, int w, int h, ColorModel c, int[] p, int o, int s) {
            System.out.println("pixels " + x + " " + y + " " + w + " " + h + " " + Integer.toHexString(p[o]));
        }
        public void imageComplete(int s) { System.out.println("complete " + s); }
    }

    static void show(String name, BufferedImage b) {
        StringBuffer s = new StringBuffer(name + ": " + b.getWidth() + "x" + b.getHeight());
        for(int y = 0; y < b.getHeight(); y += 3)
            for(int x = 0; x < b.getWidth(); x += 3) s.append(' ').append(Integer.toHexString(b.getRGB(x, y)));
        System.out.println(s);
    }

    /** The filters for a BufferedImage */
    static void filters() {
        float[] k = { 0, .125f, 0, .125f, .25f, .25f, 0, .25f, 0 };
        byte[] negative = new byte[256];
        for(int i = 0; i < 256; i++) negative[i] = (byte)(255 - i);
        BufferedImageOp[] ops = {
            new ConvolveOp(new Kernel(3, 3, k)),
            new ConvolveOp(new Kernel(3, 3, k), ConvolveOp.EDGE_NO_OP, null),
            new RescaleOp(1.5f, 10, null),
            new LookupOp(new ByteLookupTable(0, negative), null),
            new AffineTransformOp(AffineTransform.getScaleInstance(2, 2), AffineTransformOp.TYPE_NEAREST_NEIGHBOR)
        };
        for(int type = BufferedImage.TYPE_INT_RGB; type <= BufferedImage.TYPE_INT_ARGB; type++) {
            BufferedImage b = new BufferedImage(8, 8, type);
            for(int i = 0; i < 64; i++) b.setRGB(i % 8, i / 8, i * 0x04000000 | i * 0x030201);
            for(int i = type == BufferedImage.TYPE_INT_RGB ? 0 : 2; i < ops.length; i++)
                show("op " + i + " type " + type, ops[i].filter(b, null));
        }
        int[] t = { BufferedImage.TYPE_3BYTE_BGR, BufferedImage.TYPE_4BYTE_ABGR, BufferedImage.TYPE_INT_BGR, BufferedImage.TYPE_USHORT_565_RGB };
        for(int i = 0; i < t.length; i++) {
            BufferedImage b = new BufferedImage(5, 5, t[i]);
            for(int p = 0; p < 25; p++) b.setRGB(p % 5, p / 5, p % 2 == 0 ? 0xFFFF0000 : p % 3 == 0 ? 0xFF0000FF : 0xFFFFFFFF);
            show("type " + t[i], b);
        }
    }
}

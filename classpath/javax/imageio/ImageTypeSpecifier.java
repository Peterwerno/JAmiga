/*
 * ImageTypeSpecifier.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio;

import java.awt.Transparency;
import java.awt.color.ColorSpace;
import java.awt.image.*;
import java.util.Hashtable;

/** How the pixels of an image are stored: its models for colours and for memory */
public class ImageTypeSpecifier {
    protected ColorModel colorModel;
    protected SampleModel sampleModel;
    /** The constant of BufferedImage, -1: not looked for yet */
    private int type = -1;

    public ImageTypeSpecifier(ColorModel colorModel, SampleModel sampleModel) {
        if(colorModel == null) throw new IllegalArgumentException("colorModel == null!");
        if(sampleModel == null) throw new IllegalArgumentException("sampleModel == null!");
        if(!colorModel.isCompatibleSampleModel(sampleModel))
            throw new IllegalArgumentException("sampleModel is incompatible with colorModel!");
        this.colorModel = colorModel;
        this.sampleModel = sampleModel;
    }

    public ImageTypeSpecifier(RenderedImage image) {
        if(image == null) throw new IllegalArgumentException("image == null!");
        colorModel = image.getColorModel();
        sampleModel = image.getSampleModel();
        if(image instanceof BufferedImage) type = ((BufferedImage)image).getType();
    }

    /* ----- making them ----- */

    public static ImageTypeSpecifier createPacked(ColorSpace space, int red, int green, int blue, int alpha,
                                                  int transferType, boolean premultiplied) {
        if(space == null) throw new IllegalArgumentException("colorSpace == null!");
        if(space.getType() != ColorSpace.TYPE_RGB) throw new IllegalArgumentException("colorSpace is not of type TYPE_RGB!");
        if(transferType != DataBuffer.TYPE_BYTE && transferType != DataBuffer.TYPE_USHORT && transferType != DataBuffer.TYPE_INT)
            throw new IllegalArgumentException("Bad value for transferType!");
        if(red == 0 && green == 0 && blue == 0 && alpha == 0) throw new IllegalArgumentException("No mask has at least 1 bit set!");
        int bits = transferType == DataBuffer.TYPE_BYTE ? 8 : transferType == DataBuffer.TYPE_USHORT ? 16 : 32;
        // As those of BufferedImage, so that they are equal
        if(transferType == DataBuffer.TYPE_INT && red == 0xFF0000 && green == 0xFF00 && blue == 0xFF && space.isCS_sRGB()) {
            if(alpha == 0) return createFromBufferedImageType(BufferedImage.TYPE_INT_RGB);
            if(alpha == 0xFF000000)
                return createFromBufferedImageType(premultiplied ? BufferedImage.TYPE_INT_ARGB_PRE : BufferedImage.TYPE_INT_ARGB);
        }
        int[] masks = alpha == 0 ? new int[] { red, green, blue } : new int[] { red, green, blue, alpha };
        return new ImageTypeSpecifier(new DirectColorModel(space, bits, red, green, blue, alpha, premultiplied, transferType),
                                      new SinglePixelPackedSampleModel(transferType, 1, 1, masks));
    }

    private static ComponentColorModel model(ColorSpace space, int n, int type, boolean alpha, boolean premultiplied) {
        if(n != space.getNumComponents() + (alpha ? 1 : 0)) throw new IllegalArgumentException("Bad length for bandOffsets!");
        int[] bits = new int[n];
        for(int i = 0; i < n; i++) bits[i] = DataBuffer.getDataTypeSize(type);
        return new ComponentColorModel(space, bits, alpha, premultiplied, alpha ? Transparency.TRANSLUCENT : Transparency.OPAQUE, type);
    }

    public static ImageTypeSpecifier createInterleaved(ColorSpace space, int[] offsets, int dataType, boolean alpha, boolean premultiplied) {
        if(space == null) throw new IllegalArgumentException("colorSpace == null!");
        if(offsets == null) throw new IllegalArgumentException("bandOffsets == null!");
        checkType(dataType);
        ColorModel cm = model(space, offsets.length, dataType, alpha, premultiplied);
        int low = offsets[0], high = low;
        for(int i = 1; i < offsets.length; i++) {
            low = Math.min(low, offsets[i]);
            high = Math.max(high, offsets[i]);
        }
        int stride = high - low + 1;
        return new ImageTypeSpecifier(cm, new PixelInterleavedSampleModel(dataType, 1, 1, stride, stride, offsets));
    }

    public static ImageTypeSpecifier createBanded(ColorSpace space, int[] banks, int[] offsets, int dataType,
                                                  boolean alpha, boolean premultiplied) {
        if(space == null) throw new IllegalArgumentException("colorSpace == null!");
        if(banks == null) throw new IllegalArgumentException("bankIndices == null!");
        if(offsets == null) throw new IllegalArgumentException("bandOffsets == null!");
        if(banks.length != offsets.length) throw new IllegalArgumentException("bankIndices.length != bandOffsets.length!");
        checkType(dataType);
        return new ImageTypeSpecifier(model(space, offsets.length, dataType, alpha, premultiplied),
                                      new BandedSampleModel(dataType, 1, 1, 1, banks, offsets));
    }

    private static void checkType(int type) {
        if(type < DataBuffer.TYPE_BYTE || type > DataBuffer.TYPE_DOUBLE) throw new IllegalArgumentException("Bad value for dataType!");
    }

    private static void check(int bits, int dataType) {
        if(bits != 1 && bits != 2 && bits != 4 && bits != 8 && bits != 16) throw new IllegalArgumentException("Bad value for bits!");
        if(dataType != DataBuffer.TYPE_BYTE && dataType != DataBuffer.TYPE_SHORT && dataType != DataBuffer.TYPE_USHORT)
            throw new IllegalArgumentException("Bad value for dataType!");
        if(bits > 8 && dataType == DataBuffer.TYPE_BYTE) throw new IllegalArgumentException("Too many bits for dataType!");
    }

    public static ImageTypeSpecifier createGrayscale(int bits, int dataType, boolean signed) {
        check(bits, dataType);
        if(bits == 8 && dataType == DataBuffer.TYPE_BYTE) return createFromBufferedImageType(BufferedImage.TYPE_BYTE_GRAY);
        if(bits > 8)
            return createInterleaved(ColorSpace.getInstance(ColorSpace.CS_GRAY), new int[] { 0 }, dataType, false, false);
        int n = 1 << bits;
        byte[] grey = new byte[n];
        for(int i = 0; i < n; i++) grey[i] = (byte)(i * 255 / (n - 1));
        return createIndexed(grey, grey, grey, null, bits, dataType);
    }

    public static ImageTypeSpecifier createGrayscale(int bits, int dataType, boolean signed, boolean premultiplied) {
        check(bits, dataType);
        return createInterleaved(ColorSpace.getInstance(ColorSpace.CS_GRAY), new int[] { 0, 1 }, dataType, true, premultiplied);
    }

    public static ImageTypeSpecifier createIndexed(byte[] red, byte[] green, byte[] blue, byte[] alpha, int bits, int dataType) {
        if(red == null || green == null || blue == null) throw new IllegalArgumentException("LUT is null!");
        check(bits, dataType);
        int n = 1 << bits;
        if(red.length != n || green.length != n || blue.length != n || alpha != null && alpha.length != n)
            throw new IllegalArgumentException("LUT has improper length!");
        IndexColorModel cm = alpha == null ? new IndexColorModel(bits, n, red, green, blue) :
                                             new IndexColorModel(bits, n, red, green, blue, alpha);
        SampleModel sm = bits < 8 ? (SampleModel)new MultiPixelPackedSampleModel(dataType, 1, 1, bits) :
                                    new PixelInterleavedSampleModel(dataType, 1, 1, 1, 1, new int[] { 0 });
        return new ImageTypeSpecifier(cm, sm);
    }

    public static ImageTypeSpecifier createFromBufferedImageType(int type) {
        if(type < BufferedImage.TYPE_INT_RGB || type > BufferedImage.TYPE_BYTE_INDEXED)
            throw new IllegalArgumentException(type == BufferedImage.TYPE_CUSTOM ? "Cannot create from TYPE_CUSTOM!" : "Invalid BufferedImage type!");
        return new ImageTypeSpecifier(new BufferedImage(1, 1, type));
    }

    public static ImageTypeSpecifier createFromRenderedImage(RenderedImage image) {
        return new ImageTypeSpecifier(image);
    }

    /* ----- what is in it ----- */

    public int getBufferedImageType() {
        if(type < 0) type = createBufferedImage(1, 1).getType();
        return type;
    }

    public int getNumComponents() {
        return colorModel.getNumComponents();
    }

    public int getNumBands() {
        return sampleModel.getNumBands();
    }

    public int getBitsPerBand(int band) {
        if(band < 0 || band >= getNumBands()) throw new IllegalArgumentException("band out of range!");
        return sampleModel.getSampleSize(band);
    }

    public SampleModel getSampleModel() {
        return sampleModel;
    }

    private static void check(int width, int height, int bands) {
        if((long)width * height > Integer.MAX_VALUE) throw new IllegalArgumentException("width*height > Integer.MAX_VALUE!");
        if((long)width * height * bands > Integer.MAX_VALUE) throw new IllegalArgumentException("Array size > Integer.MAX_VALUE!");
    }

    public SampleModel getSampleModel(int width, int height) {
        check(width, height, 1);
        return sampleModel.createCompatibleSampleModel(width, height);
    }

    public ColorModel getColorModel() {
        return colorModel;
    }

    public BufferedImage createBufferedImage(int width, int height) {
        check(width, height, getNumBands());
        return new BufferedImage(colorModel, Raster.createWritableRaster(getSampleModel(width, height), null),
                                 colorModel.isAlphaPremultiplied(), new Hashtable());
    }

    public boolean equals(Object o) {
        if(!(o instanceof ImageTypeSpecifier)) return false;
        ImageTypeSpecifier t = (ImageTypeSpecifier)o;
        return colorModel.equals(t.colorModel) && sampleModel.equals(t.sampleModel);
    }

    public int hashCode() {
        return 9 * colorModel.hashCode() + 14 * sampleModel.hashCode();
    }
}

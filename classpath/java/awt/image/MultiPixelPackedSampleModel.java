/*
 * MultiPixelPackedSampleModel.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.image;

/**
 * Several pixels of one band in each element, the first one in the upper
 * bits. That of GNU Classpath had them the other way round, and its short
 * constructor always failed.
 */
public class MultiPixelPackedSampleModel extends SampleModel {
    private final int bits, scan, first, elementBits, mask;

    public MultiPixelPackedSampleModel(int dataType, int w, int h, int numberOfBits) {
        this(dataType, w, h, numberOfBits, 0, 0, true);
    }

    public MultiPixelPackedSampleModel(int dataType, int w, int h, int numberOfBits, int scanlineStride, int dataBitOffset) {
        this(dataType, w, h, numberOfBits, scanlineStride, dataBitOffset, false);
    }

    private MultiPixelPackedSampleModel(int type, int w, int h, int bits, int scan, int first, boolean small) {
        super(type, w, h, 1);
        if(type != DataBuffer.TYPE_BYTE && type != DataBuffer.TYPE_USHORT && type != DataBuffer.TYPE_INT)
            throw new IllegalArgumentException("Unsupported data type " + type);
        elementBits = DataBuffer.getDataTypeSize(type);
        if(bits < 1 || bits > elementBits || (bits & bits - 1) != 0) throw new RasterFormatException("Unsupported number of bits " + bits);
        this.bits = bits;
        this.first = first;
        this.scan = small ? (w * bits + elementBits - 1) / elementBits : scan;
        mask = bits == 32 ? -1 : (1 << bits) - 1;
    }

    public SampleModel createCompatibleSampleModel(int w, int h) {
        return new MultiPixelPackedSampleModel(dataType, w, h, bits);
    }

    public DataBuffer createDataBuffer() {
        int size = scan * height + (first + elementBits - 1) / elementBits;
        return dataType == DataBuffer.TYPE_BYTE ? new DataBufferByte(size) :
               dataType == DataBuffer.TYPE_USHORT ? (DataBuffer)new DataBufferUShort(size) : new DataBufferInt(size);
    }

    public int getNumDataElements() {
        return 1;
    }

    public int[] getSampleSize() {
        return new int[] { bits };
    }

    public int getSampleSize(int band) {
        return bits;
    }

    public int getOffset(int x, int y) {
        return y * scan + (x * bits + first) / elementBits;
    }

    public int getBitOffset(int x) {
        return (x * bits + first) % elementBits;
    }

    public int getScanlineStride() {
        return scan;
    }

    public int getPixelBitStride() {
        return bits;
    }

    public int getDataBitOffset() {
        return first;
    }

    public int getTransferType() {
        return bits > 16 ? DataBuffer.TYPE_INT : bits > 8 ? DataBuffer.TYPE_USHORT : DataBuffer.TYPE_BYTE;
    }

    public SampleModel createSubsetSampleModel(int[] bands) {
        if(bands != null && bands.length != 1) throw new RasterFormatException("MultiPixelPackedSampleModel has only one band.");
        return createCompatibleSampleModel(width, height);
    }

    private void check(int x, int y, int band) {
        if(x < 0 || y < 0 || x >= width || y >= height || band != 0) throw new ArrayIndexOutOfBoundsException("Coordinate out of bounds!");
    }

    public int getSample(int x, int y, int b, DataBuffer data) {
        check(x, y, b);
        int bit = x * bits + first;
        return data.getElem(y * scan + bit / elementBits) >>> elementBits - bits - bit % elementBits & mask;
    }

    public void setSample(int x, int y, int b, int s, DataBuffer data) {
        check(x, y, b);
        int bit = x * bits + first, at = y * scan + bit / elementBits, shift = elementBits - bits - bit % elementBits;
        data.setElem(at, data.getElem(at) & ~(mask << shift) | (s & mask) << shift);
    }

    public Object getDataElements(int x, int y, Object o, DataBuffer data) {
        int s = getSample(x, y, 0, data);
        switch(getTransferType()) {
            case DataBuffer.TYPE_BYTE:
                byte[] b = o == null ? new byte[1] : (byte[])o;
                b[0] = (byte)s;
                return b;
            case DataBuffer.TYPE_USHORT:
                short[] c = o == null ? new short[1] : (short[])o;
                c[0] = (short)s;
                return c;
            default:
                int[] i = o == null ? new int[1] : (int[])o;
                i[0] = s;
                return i;
        }
    }

    public void setDataElements(int x, int y, Object o, DataBuffer data) {
        int type = getTransferType();
        setSample(x, y, 0, type == DataBuffer.TYPE_BYTE ? ((byte[])o)[0] : type == DataBuffer.TYPE_USHORT ? ((short[])o)[0] : ((int[])o)[0], data);
    }

    public int[] getPixel(int x, int y, int[] pixel, DataBuffer data) {
        if(pixel == null) pixel = new int[1];
        pixel[0] = getSample(x, y, 0, data);
        return pixel;
    }

    public void setPixel(int x, int y, int[] pixel, DataBuffer data) {
        setSample(x, y, 0, pixel[0], data);
    }

    public boolean equals(Object o) {
        if(o == null || o.getClass() != getClass()) return false;
        MultiPixelPackedSampleModel m = (MultiPixelPackedSampleModel)o;
        return width == m.width && height == m.height && dataType == m.dataType && bits == m.bits && scan == m.scan && first == m.first;
    }

    public int hashCode() {
        return (((width * 31 + height) * 31 + bits) * 31 + scan) * 31 + first;
    }
}

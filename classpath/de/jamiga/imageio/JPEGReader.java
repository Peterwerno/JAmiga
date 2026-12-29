/*
 * JPEGReader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.io.IOException;
import javax.imageio.IIOException;
import javax.imageio.metadata.IIOMetadata;
import javax.imageio.metadata.IIOMetadataNode;
import javax.imageio.plugins.jpeg.JPEGHuffmanTable;
import javax.imageio.plugins.jpeg.JPEGImageReadParam;
import javax.imageio.plugins.jpeg.JPEGQTable;
import javax.imageio.spi.ImageReaderSpi;

/** JPEG, also progressive, with the decoder of the AWT; no CMYK */
final class JPEGReader extends Reader {
    private int width, height, components;

    JPEGReader(ImageReaderSpi spi) {
        super(spi);
    }

    public javax.imageio.ImageReadParam getDefaultReadParam() {
        return new JPEGImageReadParam();
    }

    /** The next marker at this place or behind it */
    private int marker(int at) throws IOException {
        while(get(at) != 255 || get(at + 1) == 255 || get(at + 1) == 0) at++;
        return at;
    }

    private static boolean isFrame(int type) {
        return type >= 0xC0 && type <= 0xCF && type != 0xC4 && type != 0xC8 && type != 0xCC;
    }

    void parse() throws IOException {
        if(!Formats.is(Formats.JPEG, data, length)) throw new IIOException("Not a JPEG file: starts with 0x" +
            Integer.toHexString(get(0)) + " 0x" + Integer.toHexString(get(1)));
        for(int at = marker(2);; at = marker(at + 2 + big16(at + 2))) {
            int type = get(at + 1);
            if(type == 0xDA || type == 0xD9) throw new IIOException("No frame header before the image data");
            if(!isFrame(type)) continue;
            height = big16(at + 5);
            width = big16(at + 7);
            components = get(at + 9);
            checkSize(width, height);
            return;
        }
    }

    int width(int index) {
        return width;
    }

    int height(int index) {
        return height;
    }

    int kind(int index) {
        return components == 1 ? GREY : RGB;
    }

    void decode(int index, Rows rows) throws IOException {
        if(components != 1 && components != 3) throw new IIOException("Unsupported Image Type");
        if(!Native.decode(data, length, kind(index), rows)) throw new IIOException("jamint.library is not there");
    }

    /* ----- metadata ----- */

    /** (the order of the coefficients in the file) */
    static final int[] ZIGZAG = {
        0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
        35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
    };

    IIOMetadata metadata(int index) throws IOException {
        Meta m = new Meta(Meta.JPEG, false);
        IIOMetadataNode variety = Meta.add(m.root, "JPEGvariety", null), markers = Meta.add(m.root, "markerSequence", null);
        try {
            for(int at = marker(2); get(at + 1) != 0xD9;) {
                int type = get(at + 1), n = type >= 0xD0 && type <= 0xD8 ? 0 : big16(at + 2);
                if(n > 0) segment(variety, markers, type, at + 4, at + 2 + n);
                at = marker(at + 2 + n);
            }
        }
        catch(IIOException e) {
            warn("Unexpected end of file");
        }
        return m.done();
    }

    private void segment(IIOMetadataNode variety, IIOMetadataNode markers, int type, int at, int to) throws IOException {
        IIOMetadataNode n;
        if(type == 0xE0 && to - at >= 14 && big32(at) == 0x4A464946 && !variety.hasChildNodes()) {
            Meta.add(variety, "app0JFIF", "majorVersion=" + get(at + 5) + "|minorVersion=" + get(at + 6) + "|resUnits=" + get(at + 7) +
                "|Xdensity=" + big16(at + 8) + "|Ydensity=" + big16(at + 10) + "|thumbWidth=" + get(at + 12) + "|thumbHeight=" + get(at + 13));
        }
        else if(type == 0xEE && to - at >= 12 && big32(at) == 0x41646F62)
            Meta.add(markers, "app14Adobe", "version=" + big16(at + 5) + "|flags0=" + big16(at + 7) + "|flags1=" + big16(at + 9) +
                "|transform=" + get(at + 11));
        else if(type == 0xDB) {
            n = Meta.add(markers, "dqt", null);
            while(at < to) {
                int b = get(at++), wide = b >> 4;
                int[] table = new int[64];
                for(int i = 0; i < 64; i++, at += 1 + wide) table[ZIGZAG[i]] = wide == 0 ? get(at) : big16(at);
                Meta.add(n, "dqtable", "elementPrecision=" + wide + "|qtableId=" + (b & 15)).setUserObject(new JPEGQTable(table));
            }
        }
        else if(type == 0xC4) {
            n = Meta.add(markers, "dht", null);
            while(at < to) {
                int b = get(at++), count = 0;
                short[] lengths = new short[16];
                for(int i = 0; i < 16; i++) count += lengths[i] = (short)get(at++);
                short[] values = new short[count];
                for(int i = 0; i < count; i++) values[i] = (short)get(at++);
                Meta.add(n, "dhtable", "class=" + (b >> 4) + "|htableId=" + (b & 15)).setUserObject(new JPEGHuffmanTable(lengths, values));
            }
        }
        else if(type == 0xDD) Meta.add(markers, "dri", "interval=" + big16(at));
        else if(isFrame(type)) {
            int count = get(at + 5);
            n = Meta.add(markers, "sof", "process=" + (type - 0xC0) + "|samplePrecision=" + get(at) + "|numLines=" + big16(at + 1) +
                "|samplesPerLine=" + big16(at + 3) + "|numFrameComponents=" + count);
            for(int i = 0, k = at + 6; i < count; i++, k += 3) Meta.add(n, "componentSpec", "componentId=" + get(k) + "|HsamplingFactor=" +
                (get(k + 1) >> 4) + "|VsamplingFactor=" + (get(k + 1) & 15) + "|QtableSelector=" + get(k + 2));
        }
        else if(type == 0xDA) {
            int count = get(at), k = at + 1 + 2 * count;
            n = Meta.add(markers, "sos", "numScanComponents=" + count + "|startSpectralSelection=" + get(k) + "|endSpectralSelection=" + get(k + 1) +
                "|approxHigh=" + (get(k + 2) >> 4) + "|approxLow=" + (get(k + 2) & 15));
            for(int i = 0; i < count; i++) Meta.add(n, "scanComponentSpec", "componentSelector=" + get(at + 1 + 2 * i) + "|dcHuffTable=" +
                (get(at + 2 + 2 * i) >> 4) + "|acHuffTable=" + (get(at + 2 + 2 * i) & 15));
        }
        else {
            get(to - 1);
            byte[] b = new byte[to - at];
            System.arraycopy(data, at, b, 0, b.length);
            if(type == 0xFE) {
                n = Meta.add(markers, "com", null);
                n.setAttribute("comment", new String(b, "ISO-8859-1"));
            }
            else n = Meta.add(markers, "unknown", "MarkerTag=" + type);
            n.setUserObject(b);
        }
    }
}

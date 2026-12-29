/*
 * ILBMReader.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.io.IOException;
import javax.imageio.IIOException;
import javax.imageio.spi.ImageReaderSpi;

/** The Amiga's own pictures (also HAM and 24 bit), with the decoder of the AWT */
final class ILBMReader extends Reader {
    private int width, height;
    private boolean transparent;

    ILBMReader(ImageReaderSpi spi) {
        super(spi);
    }

    void parse() throws IOException {
        if(!Formats.is(Formats.ILBM, data, length)) throw new IIOException("Not an IFF ILBM file");
        for(int at = 12; at + 8 <= length;) {
            int n = big32(at + 4);
            if(big32(at) == 0x424D4844) {               // BMHD
                width = big16(at + 8);
                height = big16(at + 10);
                // A mask or a transparent colour
                transparent = get(at + 17) == 1 || get(at + 17) == 2;
                checkSize(width, height);
                return;
            }
            if(n < 0 || n > length) break;
            at += 8 + (n + 1 & ~1);
        }
        throw new IIOException("No BMHD chunk");
    }

    int width(int index) {
        return width;
    }

    int height(int index) {
        return height;
    }

    int kind(int index) {
        return transparent ? RGBA : RGB;
    }

    void decode(int index, Rows rows) throws IOException {
        if(!Native.decode(data, length, kind(index), rows)) throw new IIOException("jamint.library is not there");
    }
}

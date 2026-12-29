/*
 * Native.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.io.IOException;
import javax.imageio.IIOException;
import de.jamiga.intuition.BitMap;

/** The decoders in C, which the AWT has for its images (jamiga/jamint/imgdecode.c) */
final class Native {
    private static boolean missing;

    private Native() {}

    /**
     * Decodes a whole file, only the part that is wanted
     *
     * @param kind (int) what the picture has, as in Reader
     * @return false when there are no decoders (jamint.library)
     */
    static boolean decode(byte[] data, int length, int kind, Rows rows) throws IOException {
        if(missing) return false;
        byte[] b = rows.array();
        int[] box;
        int size = 0;
        if(b != null) box = rows.box();
        else {
            // The rows as they are in the file, then on to the image
            int w = rows.to.width, h = rows.to.height;
            size = kind;
            b = new byte[w * h * size];
            box = new int[] { rows.from.x, rows.from.y, rows.stepX, rows.stepY, w, h, w * size, size,
                size == 1 ? -1 : 0, size == 1 ? 0 : 1, size == 1 ? -1 : 2, size == 4 ? 3 : -1 };
        }
        int result;
        try {
            result = BitMap.decodeBytes(data, length, b, box);
        }
        catch(LinkageError e) {
            missing = true;
            return false;
        }
        if(result == BitMap.NO_MEMORY) throw new OutOfMemoryError("Image");
        if(result != BitMap.OK) throw new IIOException("Damaged picture, or of a kind that is not supported");
        if(size > 0) for(int y = 0; y < rows.to.height; y++) rows.packed(y, b, y * rows.to.width * size);
        return true;
    }
}

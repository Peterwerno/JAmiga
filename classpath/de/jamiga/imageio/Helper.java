/*
 * Helper.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.imageio;

import java.awt.Rectangle;
import java.awt.image.BufferedImage;
import javax.imageio.*;

/** Opens the protected methods of ImageReader to this package */
abstract class Helper extends ImageReader {
    private Helper() {
        super(null);
    }

    static void regions(ImageReadParam param, int w, int h, BufferedImage image, Rectangle from, Rectangle to) {
        computeRegions(param, w, h, image, from, to);
    }

    static Rectangle source(ImageReadParam param, int w, int h) {
        return getSourceRegion(param, w, h);
    }
}

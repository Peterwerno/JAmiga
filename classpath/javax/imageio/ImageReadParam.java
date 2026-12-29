/*
 * ImageReadParam.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio;

import java.awt.Dimension;
import java.awt.image.BufferedImage;

/** Which part of a picture to read, and into which image */
public class ImageReadParam extends IIOParam {
    protected boolean canSetSourceRenderSize;
    protected Dimension sourceRenderSize;
    protected BufferedImage destination;
    protected int[] destinationBands;
    protected int minProgressivePass;
    protected int numProgressivePasses = Integer.MAX_VALUE;

    public ImageReadParam() {}

    public void setDestinationType(ImageTypeSpecifier type) {
        if(destination != null) throw new IllegalStateException("Destination already set!");
        super.setDestinationType(type);
        destination = null;
    }

    public void setDestination(BufferedImage image) {
        destination = image;
    }

    public BufferedImage getDestination() {
        return destination;
    }

    public void setDestinationBands(int[] bands) {
        destinationBands = bands(bands);
    }

    public int[] getDestinationBands() {
        return destinationBands == null ? null : (int[])destinationBands.clone();
    }

    public boolean canSetSourceRenderSize() {
        return canSetSourceRenderSize;
    }

    public void setSourceRenderSize(Dimension size) throws UnsupportedOperationException {
        if(!canSetSourceRenderSize) throw new UnsupportedOperationException("Can't set source render size!");
        if(size == null) sourceRenderSize = null;
        else {
            if(size.width <= 0 || size.height <= 0) throw new IllegalArgumentException("width or height <= 0!");
            sourceRenderSize = new Dimension(size);
        }
    }

    public Dimension getSourceRenderSize() {
        return sourceRenderSize == null ? null : new Dimension(sourceRenderSize);
    }

    public void setSourceProgressivePasses(int min, int n) {
        if(min < 0) throw new IllegalArgumentException("minPass < 0!");
        if(n <= 0) throw new IllegalArgumentException("numPasses <= 0!");
        if(n != Integer.MAX_VALUE && (min + n - 1 & 0x80000000) != 0)
            throw new IllegalArgumentException("minPass + numPasses - 1 > INTEGER.MAX_VALUE!");
        minProgressivePass = min;
        numProgressivePasses = n;
    }

    public int getSourceMinProgressivePass() {
        return minProgressivePass;
    }

    public int getSourceMaxProgressivePass() {
        return numProgressivePasses == Integer.MAX_VALUE ? Integer.MAX_VALUE : minProgressivePass + numProgressivePasses - 1;
    }

    public int getSourceNumProgressivePasses() {
        return numProgressivePasses;
    }
}

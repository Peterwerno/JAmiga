/*
 * IIOParam.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio;

import java.awt.Point;
import java.awt.Rectangle;

/** Which part of a picture to read or write, and how */
public abstract class IIOParam {
    protected Rectangle sourceRegion;
    protected int sourceXSubsampling = 1;
    protected int sourceYSubsampling = 1;
    protected int subsamplingXOffset;
    protected int subsamplingYOffset;
    protected int[] sourceBands;
    protected ImageTypeSpecifier destinationType;
    protected Point destinationOffset = new Point(0, 0);
    protected IIOParamController defaultController;
    protected IIOParamController controller;

    protected IIOParam() {
        controller = defaultController;
    }

    /** Is there a pixel left? */
    private static void check(Rectangle r, int stepX, int stepY, int x, int y) {
        if(r != null && (r.width <= x || r.height <= y))
            throw new IllegalStateException("Subsampling offset is outside of the source region!");
    }

    public void setSourceRegion(Rectangle r) {
        if(r == null) {
            sourceRegion = null;
            return;
        }
        if(r.x < 0) throw new IllegalArgumentException("sourceRegion.x < 0!");
        if(r.y < 0) throw new IllegalArgumentException("sourceRegion.y < 0!");
        if(r.width <= 0) throw new IllegalArgumentException("sourceRegion.width <= 0!");
        if(r.height <= 0) throw new IllegalArgumentException("sourceRegion.height <= 0!");
        check(r, sourceXSubsampling, sourceYSubsampling, subsamplingXOffset, subsamplingYOffset);
        sourceRegion = new Rectangle(r);
    }

    public Rectangle getSourceRegion() {
        return sourceRegion == null ? null : new Rectangle(sourceRegion);
    }

    public void setSourceSubsampling(int stepX, int stepY, int offsetX, int offsetY) {
        if(stepX <= 0) throw new IllegalArgumentException("sourceXSubsampling <= 0!");
        if(stepY <= 0) throw new IllegalArgumentException("sourceYSubsampling <= 0!");
        if(offsetX < 0 || offsetX >= stepX) throw new IllegalArgumentException("subsamplingXOffset out of range!");
        if(offsetY < 0 || offsetY >= stepY) throw new IllegalArgumentException("subsamplingYOffset out of range!");
        check(sourceRegion, stepX, stepY, offsetX, offsetY);
        sourceXSubsampling = stepX;
        sourceYSubsampling = stepY;
        subsamplingXOffset = offsetX;
        subsamplingYOffset = offsetY;
    }

    public int getSourceXSubsampling() {
        return sourceXSubsampling;
    }

    public int getSourceYSubsampling() {
        return sourceYSubsampling;
    }

    public int getSubsamplingXOffset() {
        return subsamplingXOffset;
    }

    public int getSubsamplingYOffset() {
        return subsamplingYOffset;
    }

    static int[] bands(int[] bands) {
        if(bands == null) return null;
        for(int i = 0; i < bands.length; i++) {
            if(bands[i] < 0) throw new IllegalArgumentException("Band value < 0!");
            for(int k = 0; k < i; k++) if(bands[k] == bands[i]) throw new IllegalArgumentException("Duplicate band value!");
        }
        return (int[])bands.clone();
    }

    public void setSourceBands(int[] bands) {
        sourceBands = bands(bands);
    }

    public int[] getSourceBands() {
        return sourceBands == null ? null : (int[])sourceBands.clone();
    }

    public void setDestinationType(ImageTypeSpecifier type) {
        destinationType = type;
    }

    public ImageTypeSpecifier getDestinationType() {
        return destinationType;
    }

    public void setDestinationOffset(Point offset) {
        if(offset == null) throw new IllegalArgumentException("destinationOffset == null!");
        destinationOffset = new Point(offset);
    }

    public Point getDestinationOffset() {
        return new Point(destinationOffset);
    }

    public void setController(IIOParamController c) {
        controller = c;
    }

    public IIOParamController getController() {
        return controller;
    }

    public IIOParamController getDefaultController() {
        return defaultController;
    }

    public boolean hasController() {
        return controller != null;
    }

    public boolean activateController() {
        if(!hasController()) throw new IllegalStateException("hasController() == false!");
        return getController().activate(this);
    }
}

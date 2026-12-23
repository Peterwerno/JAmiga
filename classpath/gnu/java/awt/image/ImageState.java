/*
 * ImageState.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package gnu.java.awt.image;

/**
 * Keeps the pixels of a BufferedImage in step with the copy that the
 * toolkit draws, and that a program draws into with createGraphics()
 */
public final class ImageState {
    /** The name that BufferedImage.getProperty() returns this object for */
    public static final String NAME = "gnu.java.awt.image.ImageState";

    /** The copy of the toolkit, null until it is needed */
    public Copy copy;
    /** Something was written into the pixels that the copy may not have */
    public boolean written;
    /** The program has the raster: it can write at any time without telling */
    public boolean shared;

    public interface Copy {
        /** Puts what was drawn since the last time into the pixels */
        void read();
    }

    /** Before a program looks at the pixels */
    public void read() {
        if(copy != null) copy.read();
    }

    /** Before a program changes the pixels */
    public void write() {
        if(copy != null) copy.read();
        written = true;
    }

    /** Before a program gets the raster */
    public void share() {
        write();
        shared = true;
    }
}

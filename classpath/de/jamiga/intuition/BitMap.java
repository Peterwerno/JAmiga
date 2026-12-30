/*
 * BitMap.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition;

/**
 * A picture in the colours of the Workbench screen (or in true colours, when
 * it has more than 256), for java.awt.Image: from
 * a file, from the pixels of a Java program, or one to draw into
 * ("offscreen"). See jamiga/jamint/de_jamiga_int_BitMap.c.
 */
public class BitMap implements Drawable {
    /** Pointer to the native structure, 0 after close() */
    private int ptr;
    private final int width, height;
    /** Only when offscreen */
    private RastPort rastPort;
    /** The memory it takes, about */
    private int bytes;

    /** Results of decode() */
    public static final int OK = 1, ERROR = 0, NO_MEMORY = 3;

    static {
        System.loadLibrary("jamint");
    }

    /**
     * Makes an empty picture
     *
     * @param width (int)
     * @param height (int)
     * @param offscreen (boolean) a program can draw into it
     * @throws OutOfMemoryError
     */
    public BitMap(int width, int height, boolean offscreen) {
        this(width, height, offscreen, false);
    }

    /**
     * Makes an empty picture
     *
     * @param masked (boolean) an offscreen one that can have transparent
     *                         parts; all of it is transparent at first
     */
    public BitMap(int width, int height, boolean offscreen, boolean masked) {
        this.width = width;
        this.height = height;
        bytes = bytes(width, height, masked);
        reserve(bytes);
        for(int i = 0; ptr == 0; i++) {
            ptr = offscreen ? nativeCreateOffscreen(width, height, masked) : nativeCreate(width, height);
            if(ptr != 0) break;
            // The garbage collector does not know how much memory pictures
            // take. It frees an object with a finalizer in its third round.
            if(i == 3) {
                release();
                throw new OutOfMemoryError("Image " + width + " x " + height);
            }
            System.gc();
            System.runFinalization();
        }
        if(offscreen) {
            try {
                rastPort = new RastPort(nativeRastPort(ptr, false), this);
                if(masked) rastPort.setMask(new RastPort(nativeRastPort(ptr, true), this));
            }
            catch(IntuitionException e) {}
        }
    }

    /** The memory that a picture takes, about */
    public static int bytes(int width, int height, boolean masked) {
        if(isTrueColour()) return 4 * width * height;
        return (width + 15 >> 3) * height * (masked ? depth() + 1 : depth());
    }

    /** What pictures have taken since the last collection */
    private static int taken;
    private static final int LIMIT = 256 * 1024;

    private static void reserve(int n) {
        synchronized(BitMap.class) {
            taken += n;
            if(taken < LIMIT) return;
            taken = 0;
        }
        System.gc();
    }

    private void release() {
        synchronized(BitMap.class) {
            if(taken > bytes) taken -= bytes;
            else taken = 0;
        }
        bytes = 0;
    }

    /** How many commands of a DrawList need it, and whether close() waits for them */
    private int uses;
    private boolean closing;

    /** It is not freed until unuse(); returns the pointer for the list, 0: closed */
    synchronized int use() {
        if(ptr != 0) uses++;
        return ptr;
    }

    synchronized void unuse() {
        if(--uses == 0 && closing) close();
    }

    /** Frees the memory. Nothing is drawn after that. */
    public void close() {
        if(rastPort != null) rastPort.close();
        synchronized(this) {
            if(ptr == 0) return;
            if(uses > 0) {
                closing = true;
                return;
            }
            nativeFree(ptr);
            ptr = 0;
            release();
        }
    }

    protected void finalize() throws Throwable {
        super.finalize();
        close();
    }

    public int getWidth() {
        return width;
    }

    public int getHeight() {
        return height;
    }

    /** For drawing into it, null when it is not offscreen */
    public RastPort getRastPort() {
        return rastPort;
    }

    public ViewPort getViewPort() {
        return Screen.workbenchScreen.getViewPort();
    }

    /* ----- filling it ----- */

    /**
     * Finds out the size of a picture file (GIF, PNG, JPEG, IFF ILBM)
     *
     * @param data (byte[]) the file
     * @param length (int) its length
     * @return width and height, null when it is something else
     */
    public static int[] size(byte[] data, int length) {
        int[] size = new int[2];
        return nativeSize(data, length, size) ? size : null;
    }

    /**
     * Loads a file, scaled to the size of this picture
     *
     * @param smooth (boolean) take mean values when it gets smaller
     * @param pixels (int[]) receives the colours of the file as well
     *        (0xAARRGGBB, one for each of its pixels), null: not needed
     * @return OK, ERROR or NO_MEMORY
     */
    public synchronized int decode(byte[] data, int length, boolean smooth, int[] pixels) {
        return ptr == 0 ? ERROR : nativeDecode(ptr, data, length, smooth, pixels);
    }

    /** The colours of a file (0xAARRGGBB), null when it is damaged */
    public static int[] decodePixels(byte[] data, int length, int width, int height) {
        int[] pixels = new int[width * height];
        return nativeDecodePixels(data, length, pixels, width, height) ? pixels : null;
    }

    /**
     * Puts a part of a picture file into an array of a program, for
     * javax.imageio
     *
     * @param out (byte[]) receives one byte for each part of the colour
     * @param box (int[]) the first column and row that are wanted, the
     *        distance to the next ones, how many columns and rows, from one
     *        row to the next in out, from one pixel to the next, and where
     *        red, green (also for grey), blue and alpha of the first pixel
     *        are, -1: not wanted
     * @return OK, ERROR or NO_MEMORY
     */
    public static int decodeBytes(byte[] data, int length, byte[] out, int[] box) {
        return nativeDecodeBytes(data, length, out, box);
    }

    /** How many bytes of memory the Amiga has left */
    public static int available() {
        return nativeAvailable();
    }

    /**
     * Counts the frames of a GIF
     *
     * @param info (int[]) receives how often they are shown (0: for ever)
     *             and whether nextFrame() needs "saved" (not 0)
     * @return their number, 0 when it is not a GIF
     */
    public static int frames(byte[] data, int length, int[] info) {
        return nativeFrames(data, length, info);
    }

    /** The size of "state", and what is in it after nextFrame() */
    public static final int STATE = 11, DELAY = 1, X1 = 2, Y1 = 3, X2 = 4, Y2 = 5;

    /**
     * Draws the next frame of a GIF over the one before
     *
     * @param state (int[]) all 0 before the first frame. DELAY: how long the
     *        frame is shown (1/100 s), X1 to Y2: what has changed (X2 and
     *        Y2 are the first pixel after it)
     * @param canvas (int[]) receives the colours, 0xAARRGGBB
     * @param saved (int[]) of the same size, or null, see frames()
     * @return OK, ERROR (no more frames) or NO_MEMORY
     */
    public static int nextFrame(byte[] data, int length, int[] state, int[] canvas, int[] saved, int width, int height) {
        return nativeNextFrame(data, length, state, canvas, saved, width, height);
    }

    /** Copies another picture of the same size; neither is offscreen */
    public boolean copy(BitMap from) {
        // (only the thread for animations locks two of them)
        synchronized(this) {
            synchronized(from) {
                return ptr != 0 && from.ptr != 0 && nativeCopy(ptr, from.ptr);
            }
        }
    }

    /**
     * Prepares for setPixels()
     *
     * @param width (int) the size of the pixels that will come: they are
     * @param height (int) scaled to the size of this picture
     */
    public synchronized boolean start(int width, int height, boolean smooth) {
        return ptr != 0 && nativeStart(ptr, width, height, smooth);
    }

    public synchronized void setPixels(int x, int y, int w, int h, int[] colours, int offset, int scan) {
        if(ptr != 0) nativePixels(ptr, x, y, w, h, colours, null, null, offset, scan);
    }

    public synchronized void setPixels(int x, int y, int w, int h, byte[] indices, int[] palette, int offset, int scan) {
        if(ptr != 0) nativePixels(ptr, x, y, w, h, null, indices, palette, offset, scan);
    }

    /** All pixels are there */
    public synchronized void finish() {
        if(ptr != 0) nativeFinish(ptr);
    }

    /* ----- reading it ----- */

    /** The colours as they are on the screen, null: no memory */
    public synchronized int[] getPixels() {
        if(ptr == 0) return null;
        int[] pixels = new int[width * height];
        return nativeGetPixels(ptr, pixels) ? pixels : null;
    }

    private static int trueColour;

    /** Whether pictures keep their colours: the screen has more than 256 */
    public static boolean isTrueColour() {
        if(trueColour == 0) trueColour = nativeTrueColour() ? 1 : -1;
        return trueColour > 0;
    }

    private static int depth;

    /** The number of bitplanes of the Workbench screen */
    public static int depth() {
        if(depth == 0) depth = Math.max(1, getScreenColours(new int[256]));
        return depth;
    }

    /**
     * Returns the colours of the Workbench screen
     *
     * @param colours (int[]) receives up to 256 colours
     * @return the number of bitplanes
     */
    public static int getScreenColours(int[] colours) {
        return nativeScreenColours(colours);
    }

    /* ----- called by RastPort ----- */

    /** What it is drawn into: pixels, the mask of an offscreen picture, or the pixels of one with a mask */
    static final int PIXELS = 0, SHAPE = 1, MASKED = 2;

    synchronized void draw(int rastPortPtr, int sx, int sy, int dx, int dy, int w, int h, int mode) {
        if(ptr != 0) nativeDraw(ptr, rastPortPtr, sx, sy, dx, dy, w, h, mode);
    }

    synchronized void drawScaled(int rastPortPtr, int[] box, int mode) {
        if(ptr != 0) nativeDrawScaled(ptr, rastPortPtr, box, mode);
    }

    private static native int nativeCreate(int width, int height);
    private static native int nativeCreateOffscreen(int width, int height, boolean masked);
    private static native void nativeFree(int ptr);
    private static native int nativeRastPort(int ptr, boolean mask);
    private static native int nativeDecodeBytes(byte[] data, int length, byte[] out, int[] box);
    private static native boolean nativeSize(byte[] data, int length, int[] size);
    private static native int nativeDecode(int ptr, byte[] data, int length, boolean smooth, int[] pixels);
    private static native boolean nativeDecodePixels(byte[] data, int length, int[] pixels, int width, int height);
    private static native int nativeAvailable();
    private static native int nativeFrames(byte[] data, int length, int[] info);
    private static native int nativeNextFrame(byte[] data, int length, int[] state, int[] canvas, int[] saved, int width, int height);
    private static native boolean nativeCopy(int ptr, int from);
    private static native boolean nativeStart(int ptr, int width, int height, boolean smooth);
    private static native void nativeFinish(int ptr);
    private static native void nativePixels(int ptr, int x, int y, int w, int h, int[] colours, byte[] indices, int[] palette, int offset, int scan);
    private static native void nativeDraw(int ptr, int rastPortPtr, int sx, int sy, int dx, int dy, int w, int h, int mode);
    private static native void nativeDrawScaled(int ptr, int rastPortPtr, int[] box, int mode);
    private static native boolean nativeGetPixels(int ptr, int[] pixels);
    private static native boolean nativeTrueColour();
    private static native int nativeScreenColours(int[] colours);
}

/*
 * Input.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition;

/**
 * Moves the mouse, presses keys and reads the Workbench screen, for
 * java.awt.Robot. All goes through input.device, so other programs get it
 * too, just as if the user did it. See jamiga/jamint/de_jamiga_int_Input.c.
 */
public final class Input {
    /** Codes for the buttons of the mouse */
    public static final int LEFT = 0x68, RIGHT = 0x69, MIDDLE = 0x6A;
    /** Added to a code: released */
    public static final int UP = 0x80;
    /** Qualifiers for the buttons and the keys of the numeric pad */
    public static final int Q_LEFT = 0x4000, Q_RIGHT = 0x2000, Q_MIDDLE = 0x1000, Q_NUMERIC = 0x0100;

    static {
        System.loadLibrary("jamint");
    }

    private Input() {}

    /**
     * Moves the mouse to a place on the Workbench screen
     *
     * @param qualifier (int) keys and buttons that are down
     * @return false: it is only near that place
     */
    public static boolean move(int x, int y, int qualifier) {
        return nativeMove(x, y, qualifier);
    }

    /** Presses a button of the mouse, or releases it (code + UP) */
    public static boolean button(int code, int qualifier) {
        return nativeSend(false, code, qualifier);
    }

    /** Presses a key, or releases it (raw code + UP) */
    public static boolean key(int code, int qualifier) {
        return nativeSend(true, code, qualifier);
    }

    /**
     * Finds the key with a character on the keyboard of the user
     *
     * @return the raw code, plus 65536 times the qualifiers that must be
     *         down for this character; -1 when no key has it
     */
    public static int findKey(char c) {
        return c > 255 ? -1 : nativeFindKey(c);
    }

    /** Tells if a window has messages that nobody has read yet */
    public static boolean isPending(Window w) {
        synchronized(w) {
            return nativePending(w.windowPtr);
        }
    }

    /**
     * Reads a part of the Workbench screen, with all windows on it
     *
     * @param pixels (int[]) receives w * h times 0xFFRRGGBB
     * @return false when that is not possible
     */
    public static boolean readScreen(int x, int y, int w, int h, int[] pixels) {
        if(pixels.length < w * h) throw new IllegalArgumentException();
        return nativeReadScreen(x, y, w, h, pixels);
    }

    private static native boolean nativeMove(int x, int y, int qualifier);
    private static native boolean nativeSend(boolean key, int code, int qualifier);
    private static native int nativeFindKey(int c);
    private static native boolean nativePending(int window);
    private static native boolean nativeReadScreen(int x, int y, int w, int h, int[] pixels);
}

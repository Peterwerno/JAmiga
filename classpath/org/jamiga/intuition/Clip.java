/*
 * Clip.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition;

/**
 * Text in the Amiga's clipboard, which all programs share (unit 0 of
 * clipboard.device)
 */
public final class Clip {
    static {
        System.loadLibrary("jamint");
    }

    /** The text and its number when there is no clipboard.device */
    private static String own;
    private static int ownNumber;

    private Clip() {}

    /**
     * Puts a text into the clipboard
     *
     * @param text (String)
     * @return the number of this clip, see current()
     */
    public static synchronized int write(String text) {
        own = null;
        int n = nativeWrite(text);
        if(n != 0) return n;
        own = text;
        return --ownNumber;
    }

    /** The text in the clipboard, null when there is none */
    public static synchronized String read() {
        return own != null ? own : nativeRead();
    }

    /** The number of the clip in the clipboard; each new one has another */
    public static synchronized int current() {
        return own != null ? ownNumber : nativeCurrent();
    }

    private static native int nativeWrite(String text);
    private static native String nativeRead();
    private static native int nativeCurrent();
}

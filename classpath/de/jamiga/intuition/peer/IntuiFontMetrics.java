/*
 * IntuiFontMetrics.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import de.jamiga.io.Latin;
import java.awt.*;

/**
 * The sizes of a font (see Face)
 */
public class IntuiFontMetrics extends FontMetrics {
    /** Height, baseline and widths of the characters */
    private final int[] m;

    /** The font that windows have, for all that does not follow the program's fonts */
    private static IntuiFontMetrics system;

    public IntuiFontMetrics(java.awt.Font font) {
        super(font);
        Face face = IntuiFontPeer.face(font);
        m = face == null ? de.jamiga.intuition.Font.getDefaultMetrics() : face.metrics;
    }

    static IntuiFontMetrics system() {
        if(system == null) system = new IntuiFontMetrics(null);
        return system;
    }

    /** Height of a line */
    int height() {
        return m[0];
    }

    /** From the top of a line to its baseline (where drawString() draws) */
    int baseline() {
        return m[1];
    }

    int width(char c) {
        return m[2 + (c < 256 ? c : Latin.map(c))];
    }

    /** The width of a text */
    int width(String s) {
        return width(m, s);
    }

    static int width(int[] m, String s) {
        char[] chars = s.toCharArray();
        int w = 0;
        for(int i = chars.length; --i >= 0; ) {
            char c = chars[i];
            w += m[2 + (c < 256 ? c : Latin.map(c))];
        }
        return w;
    }

    /** The width of each character of a text */
    int[] widths(String s) {
        char[] chars = s.toCharArray();
        int[] w = new int[chars.length];
        for(int i = w.length; --i >= 0; ) {
            char c = chars[i];
            w[i] = m[2 + (c < 256 ? c : Latin.map(c))];
        }
        return w;
    }

    public int getAscent() {
        return baseline();
    }

    public int getDescent() {
        return height() - baseline();
    }

    public int getLeading() {
        return 0;
    }

    public int charWidth(char c) {
        return width(c);
    }

    public int charWidth(int c) {
        return width((char)c);
    }

    public int stringWidth(String s) {
        return width(s);
    }

    public int charsWidth(char[] data, int off, int len) {
        int w = 0;
        for(int i = 0; i < len; i++) w += width(data[off + i]);
        return w;
    }

    public int bytesWidth(byte[] data, int off, int len) {
        int w = 0;
        for(int i = 0; i < len; i++) w += width((char)(data[off + i] & 0xFF));
        return w;
    }

    public int getMaxAdvance() {
        int w = 0;
        for(int i = 2; i < m.length; i++) if(m[i] > w) w = m[i];
        return w;
    }

    public int[] getWidths() {
        int[] w = new int[256];
        System.arraycopy(m, 2, w, 0, 256);
        return w;
    }
}

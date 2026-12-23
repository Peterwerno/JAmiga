/*
 * IntuiFontMetrics.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;

/**
 * The sizes of the font that windows draw with. Other fonts are not
 * supported yet: every AWT font has these sizes.
 */
public class IntuiFontMetrics extends FontMetrics {
    public IntuiFontMetrics(java.awt.Font font) {
        super(font);
    }

    /** Height of a line */
    static int height() {
        return org.jamiga.intuition.Font.getDefaultMetrics()[0];
    }

    /** From the top of a line to its baseline (where drawString() draws) */
    static int baseline() {
        return org.jamiga.intuition.Font.getDefaultMetrics()[1];
    }

    static int width(char c) {
        return org.jamiga.intuition.Font.getDefaultMetrics()[2 + (c < 256 ? c : '?')];
    }

    /** The width of a text */
    static int width(String s) {
        int[] m = org.jamiga.intuition.Font.getDefaultMetrics();
        char[] chars = s.toCharArray();
        int w = 0;
        for(int i = chars.length; --i >= 0; ) {
            char c = chars[i];
            w += m[2 + (c < 256 ? c : '?')];
        }
        return w;
    }

    /** The width of each character of a text */
    static int[] widths(String s) {
        int[] m = org.jamiga.intuition.Font.getDefaultMetrics();
        char[] chars = s.toCharArray();
        int[] w = new int[chars.length];
        for(int i = w.length; --i >= 0; ) {
            char c = chars[i];
            w[i] = m[2 + (c < 256 ? c : '?')];
        }
        return w;
    }

    public int getAscent() {
        return baseline() + 1;
    }

    public int getDescent() {
        return height() - baseline() - 1;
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
        int[] m = org.jamiga.intuition.Font.getDefaultMetrics();
        int w = 0;
        for(int i = 2; i < m.length; i++) if(m[i] > w) w = m[i];
        return w;
    }

    public int[] getWidths() {
        int[] w = new int[256];
        System.arraycopy(org.jamiga.intuition.Font.getDefaultMetrics(), 2, w, 0, 256);
        return w;
    }
}

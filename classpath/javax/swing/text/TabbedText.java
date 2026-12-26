/*
 * TabbedText.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.swing.text;

import java.awt.FontMetrics;
import java.awt.Graphics;

/**
 * Measures and draws the pieces of a styled text for GlyphView. Tabs are
 * rare: what lies between them is measured and drawn in one go.
 */
final class TabbedText {
    private TabbedText() {}

    /** Returns the end of a tab that starts at x */
    private static int tab(FontMetrics fm, int x, TabExpander e, int pos) {
        return e == null ? x + fm.charWidth(' ') : (int)e.nextTabStop(x, pos);
    }

    /**
     * Returns the width of a text
     *
     * @param s (Segment) the text
     * @param fm (FontMetrics) of its font
     * @param x (int) where it starts, for the tabs
     * @param e (TabExpander) knows the tabs, or null
     * @param p0 (int) the position of the text in the document
     */
    static int width(Segment s, FontMetrics fm, int x, TabExpander e, int p0) {
        char[] a = s.array;
        int end = s.offset + s.count, start = s.offset, w = x;
        for(int i = start; i < end; i++) {
            char c = a[i];
            if(c != '\t' && c != '\n' && c != '\r') continue;
            if(i > start) w += fm.charsWidth(a, start, i - start);
            if(c == '\t') w = tab(fm, w, e, p0 + i - s.offset);
            start = i + 1;
        }
        if(end > start) w += fm.charsWidth(a, start, end - start);
        return w - x;
    }

    /** Draws a text; y is its base line. The parameters are those of width(). */
    static void draw(Segment s, FontMetrics fm, int x, int y, Graphics g, TabExpander e, int p0) {
        char[] a = s.array;
        int end = s.offset + s.count, start = s.offset;
        for(int i = start; i < end; i++) {
            char c = a[i];
            if(c != '\t' && c != '\n' && c != '\r') continue;
            if(i > start) {
                g.drawChars(a, start, i - start, x, y);
                x += fm.charsWidth(a, start, i - start);
            }
            if(c == '\t') x = tab(fm, x, e, p0 + i - s.offset);
            start = i + 1;
        }
        if(end > start) g.drawChars(a, start, end - start, x, y);
    }

    /**
     * Returns the number of characters that fit between x0 and x
     *
     * @param round (boolean) true: also one of which more than a half fits
     */
    static int fitting(Segment s, FontMetrics fm, int x0, int x, TabExpander e, int p0, boolean round) {
        char[] a = s.array;
        for(int i = 0; i < s.count; i++) {
            char c = a[s.offset + i];
            int next = c == '\t' ? tab(fm, x0, e, p0 + i) : c == '\n' || c == '\r' ? x0 : x0 + fm.charWidth(c);
            if(round ? x < (x0 + next + 1) / 2 : x < next) return i;
            x0 = next;
        }
        return s.count;
    }

    /** Returns the width of the longest word, the least width that a text needs */
    static int longestWord(Segment s, FontMetrics fm) {
        char[] a = s.array;
        int end = s.offset + s.count, start = s.offset, longest = 0;
        for(int i = start; i <= end; i++) {
            if(i < end && a[i] > ' ') continue;
            if(i > start) longest = Math.max(longest, fm.charsWidth(a, start, i - start));
            start = i + 1;
        }
        return longest;
    }
}

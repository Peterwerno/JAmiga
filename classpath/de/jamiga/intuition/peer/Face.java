/*
 * Face.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.util.Hashtable;
import de.jamiga.intuition.Font;

/**
 * The Amiga font that a java.awt.Font is drawn with. No Face at all (null)
 * stands for the default font of the system, which windows have anyway. It
 * is used for sizes of about 12 points; the other sizes are in proportion to
 * it, as letters 12 pixels high would be too large on a screen that has only
 * 200 or 256 lines.
 */
final class Face {
    /** The font, null: the default font in another style */
    final Font font;
    /** Font.FONT_STYLE_BOLD and FONT_STYLE_ITALIC */
    final int style;
    /** Height, baseline and widths of the characters */
    final int[] metrics;

    private static final String[] SANS = { "helvetica", "CGTriumvirate", "arial", "opal" };
    private static final String[] SERIF = { "times", "CGTimes", "garnet" };
    private static final String[] FIXED = { "courier", "ttcourier", "LetterGothic", "topaz" };

    /** Name and height to the Face in plain style; NONE where there is no such font */
    private static final Hashtable plain = new Hashtable();
    private static final Object NONE = new Object();

    private Face(Font font, int style, int[] metrics) {
        this.font = font;
        this.style = style;
        this.metrics = metrics;
    }

    /**
     * Finds the font for a name, a style and a size
     *
     * @param name (String) a font of Java or of the Amiga
     * @param javaStyle (int) java.awt.Font.BOLD, ITALIC
     * @param size (int) in points
     * @return the Face, null: the default font as it is
     */
    static synchronized Face find(String name, int javaStyle, int size) {
        int[] normal = Font.getDefaultMetrics();
        int height = Math.max(5, (size * normal[0] + 6) / 12);
        // Nothing smaller than topaz 8, it could not be read
        if(size <= 13 && (size >= 10 || normal[0] <= 9)) height = normal[0];

        int style = ((javaStyle & java.awt.Font.BOLD) != 0 ? Font.FONT_STYLE_BOLD : 0) |
                    ((javaStyle & java.awt.Font.ITALIC) != 0 ? Font.FONT_STYLE_ITALIC : 0);
        String[] family = SANS;
        boolean known = true;
        if(name.equalsIgnoreCase("Monospaced") || name.equalsIgnoreCase("DialogInput") || name.equalsIgnoreCase("Courier New")) family = FIXED;
        else if(name.equalsIgnoreCase("Serif") || name.equalsIgnoreCase("Times New Roman") || name.equalsIgnoreCase("TimesRoman")) family = SERIF;
        else known = name.equalsIgnoreCase("Dialog") || name.equalsIgnoreCase("SansSerif") || name.equalsIgnoreCase("Default");

        Face face = known ? null : open(name, height);
        if(face == null) {
            if(height == normal[0] && (family != FIXED || isFixed(normal)))
                return style == 0 ? null : new Face(null, style, normal);
            for(int i = 0; face == null && i < family.length; i++) face = open(family[i], height);
            // A letter of the right size is better than one in the right style
            for(int i = 0; face == null && i < SANS.length; i++) face = open(SANS[i], height);
            if(face == null) face = open("topaz", height);
            if(face == null) face = new Face(null, 0, normal);
        }
        return style == 0 ? face : new Face(face.font, style, face.metrics);
    }

    /** Opens a font from the disk or the ROM */
    private static Face open(String name, int height) {
        String key = name + height;
        Object o = plain.get(key);
        if(o == null) {
            o = NONE;
            String file = name.toLowerCase(java.util.Locale.ENGLISH).endsWith(".font") ? name : name + ".font";
            Font f = Font.open(file, height, true);
            if(f != null) {
                int[] m = f.getMetrics();
                if(Math.abs(m[0] - height) * 4 > height) {
                    // No size near enough: let the Amiga change one
                    Font scaled = Font.open(file, height, false);
                    if(scaled != null) {
                        f.close();
                        f = scaled;
                        m = f.getMetrics();
                    }
                }
                if(f.isColorFont()) f.close();
                else o = new Face(f, 0, m);
            }
            plain.put(key, o);
        }
        return o == NONE ? null : (Face)o;
    }

    /** Do all letters have the same width? */
    private static boolean isFixed(int[] m) {
        return m[2 + 'i'] == m[2 + 'W'] && m[2 + '.'] == m[2 + 'm'];
    }
}

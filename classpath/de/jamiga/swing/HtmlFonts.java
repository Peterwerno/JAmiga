/*
 * HtmlFonts.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Toolkit;
import java.util.HashMap;

/**
 * The fonts of styled text. Each piece of a text asks for its font and for
 * the metrics many times while a page is laid out, so there is only one
 * object for each of them.
 */
public final class HtmlFonts {
    private HtmlFonts() {}

    /** Name of the family to the fonts, by style and size */
    private static final HashMap families = new HashMap();
    /** The fonts used last and their metrics; found by identity */
    private static final Font[] fonts = new Font[16];
    private static final FontMetrics[] metrics = new FontMetrics[16];
    private static int next;

    public static synchronized Font get(String family, int style, int size) {
        HashMap sizes = (HashMap)families.get(family);
        if(sizes == null) families.put(family, sizes = new HashMap());
        Integer key = new Integer(size * 4 + (style & 3));
        Font f = (Font)sizes.get(key);
        if(f == null) sizes.put(key, f = new Font(family, style, size));
        return f;
    }

    public static synchronized FontMetrics metrics(Font f) {
        for(int i = 0; i < fonts.length; i++) if(fonts[i] == f) return metrics[i];
        FontMetrics m = Toolkit.getDefaultToolkit().getFontMetrics(f);
        fonts[next] = f;
        metrics[next] = m;
        next = (next + 1) & 15;
        return m;
    }
}

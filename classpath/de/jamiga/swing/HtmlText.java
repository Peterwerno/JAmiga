/*
 * HtmlText.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import java.util.Vector;

/**
 * Labels, buttons and tool tips whose text starts with &lt;html&gt;: mostly
 * a way to get several lines or something bold. The lines, bold, slanted,
 * underlined and the common characters are supported, everything else is left out. (The
 * HTML classes of Swing need several seconds to load.)
 */
public final class HtmlText {
    private static final int BOLD = 1, ITALIC = 2, UNDERLINE = 4;     // the first two as in Font

    /** The last text; the same one is often asked for several times */
    private static HtmlText last;

    private final String source;
    /** For each line, pieces of text with their styles in turn */
    private final Vector lines = new Vector();
    private Vector line = new Vector();
    private final StringBuffer piece = new StringBuffer();
    private int style;

    /** Tells if a text is meant as HTML */
    public static boolean is(String text) {
        return text != null && text.length() > 5 && text.charAt(0) == '<' && text.regionMatches(true, 0, "<html", 0, 5);
    }

    /** Returns the lines of a text for which is() is true */
    public static synchronized HtmlText get(String text) {
        if(last == null || !last.source.equals(text)) last = new HtmlText(text);
        return last;
    }

    private HtmlText(String s) {
        source = s;
        int n = s.length();
        boolean hidden = false;
        for(int i = 0; i < n; i++) {
            char c = s.charAt(i);
            if(c == '<') {
                int end = s.indexOf('>', i);
                if(end < 0) end = n;
                int e = i + 1;
                while(e < end && (Character.isLetterOrDigit(s.charAt(e)) || s.charAt(e) == '/')) e++;
                String tag = s.substring(i + 1, e).toLowerCase(java.util.Locale.ENGLISH);
                if(tag.equals("head") || tag.equals("style") || tag.equals("title")) hidden = true;
                else if(tag.equals("/head") || tag.equals("/style") || tag.equals("/title")) hidden = false;
                else tag(tag);
                i = end;
            }
            else if(hidden) continue;
            else if(c == '&') {
                int end = s.indexOf(';', i);
                if(end < 0 || end > i + 8) piece.append(c);
                else {
                    piece.append(character(s.substring(i + 1, end)));
                    i = end;
                }
            }
            else if(c <= ' ') {
                // any number of spaces and line ends is one space
                int l = piece.length();
                if(l > 0 ? piece.charAt(l - 1) != ' ' : line.size() > 0) piece.append(' ');
            }
            else piece.append(c);
        }
        newLine(false);
        if(lines.size() == 0) lines.addElement(line);
    }

    private void tag(String t) {
        if(t.equals("br") || t.equals("br/")) newLine(true);
        else if(t.equals("p") || t.equals("/p") || t.equals("div") || t.equals("/div") || t.equals("tr") || t.equals("/tr") ||
                t.equals("ul") || t.equals("/ul") || t.equals("ol") || t.equals("/ol") || t.equals("center") || t.equals("/center"))
            newLine(false);
        else if(t.equals("li")) {
            newLine(false);
            piece.append("- ");
        }
        else if(t.equals("/td") || t.equals("/th")) piece.append("  ");
        else if(t.equals("b") || t.equals("strong")) style(style | BOLD);
        else if(t.equals("/b") || t.equals("/strong")) style(style & ~BOLD);
        else if(t.equals("i") || t.equals("em")) style(style | ITALIC);
        else if(t.equals("/i") || t.equals("/em")) style(style & ~ITALIC);
        else if(t.equals("u")) style(style | UNDERLINE);
        else if(t.equals("/u")) style(style & ~UNDERLINE);
        else if(t.length() == 2 && t.charAt(0) == 'h' && Character.isDigit(t.charAt(1))) {
            newLine(false);
            style(style | BOLD);
        }
        else if(t.length() == 3 && t.startsWith("/h") && Character.isDigit(t.charAt(2))) {
            newLine(false);
            style(style & ~BOLD);
        }
    }

    private void style(int next) {
        endPiece();
        style = next;
    }

    private void endPiece() {
        if(piece.length() == 0) return;
        line.addElement(piece.toString());
        line.addElement(new Integer(style));
        piece.setLength(0);
    }

    private void newLine(boolean always) {
        endPiece();
        if(!always && line.size() == 0) return;
        lines.addElement(line);
        line = new Vector();
    }

    private static String character(String name) {
        if(name.equals("lt")) return "<";
        if(name.equals("gt")) return ">";
        if(name.equals("amp")) return "&";
        if(name.equals("quot")) return "\"";
        if(name.equals("nbsp")) return "\u00a0";
        if(name.equals("copy")) return "\u00a9";
        if(name.equals("szlig")) return "\u00df";
        if(name.length() == 4 && name.endsWith("uml")) {
            int i = "AOUaou".indexOf(name.charAt(0));
            if(i >= 0) return String.valueOf("\u00c4\u00d6\u00dc\u00e4\u00f6\u00fc".charAt(i));
        }
        if(name.length() > 1 && name.charAt(0) == '#') {
            try {
                boolean hex = name.charAt(1) == 'x';
                return String.valueOf((char)Integer.parseInt(name.substring(hex ? 2 : 1), hex ? 16 : 10));
            }
            catch(NumberFormatException e) {}
        }
        return "&" + name + ";";
    }

    public int getWidth(FontMetrics fm) {
        int max = 0;
        for(int i = 0; i < lines.size(); i++) {
            Vector l = (Vector)lines.elementAt(i);
            int w = 0;
            for(int k = 0; k < l.size(); k += 2) w += width(fm, l, k);
            if(w > max) max = w;
        }
        return max;
    }

    private static int width(FontMetrics fm, Vector l, int k) {
        // bold letters are a pixel wider
        return fm.stringWidth((String)l.elementAt(k)) + (((Integer)l.elementAt(k + 1)).intValue() & BOLD);
    }

    public int getHeight(FontMetrics fm) {
        return lines.size() * fm.getHeight();
    }

    /** Draws the text in the colour of g; x and y are the upper left corner */
    public void paint(Graphics g, FontMetrics fm, int x, int y) {
        Font plain = fm.getFont();
        int current = 0;
        y += fm.getAscent();
        for(int i = 0; i < lines.size(); i++) {
            Vector l = (Vector)lines.elementAt(i);
            int a = x;
            for(int k = 0; k < l.size(); k += 2) {
                String s = (String)l.elementAt(k);
                int st = ((Integer)l.elementAt(k + 1)).intValue(), w = width(fm, l, k);
                int face = st & (BOLD | ITALIC);
                if(face != current) g.setFont(face == 0 ? plain : plain.deriveFont(face));
                current = face;
                g.drawString(s, a, y);
                if((st & UNDERLINE) != 0) g.fillRect(a, y + 1, w, 1);
                a += w;
            }
            y += fm.getHeight();
        }
        if(current != 0) g.setFont(plain);
    }
}

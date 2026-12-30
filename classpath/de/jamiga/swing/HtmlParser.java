/*
 * HtmlParser.java - reads HTML for javax.swing.text.html
 *
 * Copyright (C) 2026 Peter Werno <pwerno@gmx.de>
 *
 * This library is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or (at
 * your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public
 * License for more details.
 */

package de.jamiga.swing;

import java.io.IOException;
import java.io.Reader;
import java.util.ArrayList;
import java.util.HashMap;
import javax.swing.text.MutableAttributeSet;
import javax.swing.text.SimpleAttributeSet;
import javax.swing.text.html.HTML;
import javax.swing.text.html.HTMLEditorKit;

/**
 * A small parser for HTML. That of GNU Classpath builds the whole DTD of
 * HTML 4 first and looks into it for each tag: half a minute on an A1200 for
 * the first page, and 20 seconds more for each page of 2 KB. This one knows
 * only what a browser needs to: which tags have no end, which ones end others,
 * and where spaces count. It calls the callback with tags that are always
 * properly nested, whatever the page looks like.
 */
public class HtmlParser extends HTMLEditorKit.Parser {
    /* What a tag is */
    /** Has no end tag */
    private static final int EMPTY = 1;
    /** Starts on a line of its own: spaces around it do not count */
    private static final int BLOCK = 2;
    /** A block that ends an open paragraph */
    private static final int ENDS_P = 4;
    /** Belongs into the head */
    private static final int HEAD = 8;
    /** Only changes the look of the text */
    private static final int STYLE = 16;
    /** Tags inside do not end those outside */
    private static final int BORDER = 32;
    /** Something in the line that is not text */
    private static final int THING = 64;
    /** Left out, but not what is in it */
    private static final int IGNORED = 128;

    private static final String[] KINDS = {
        "br", "1", "hr", "7", "img", "65", "input", "65", "basefont", "1", "area", "1", "param", "1",
        "frame", "3", "isindex", "7", "meta", "9", "link", "9", "base", "9",
        "title", "8", "style", "8", "script", "8",
        "html", "34", "head", "34", "body", "34", "frameset", "34", "noframes", "34",
        "p", "6", "h1", "6", "h2", "6", "h3", "6", "h4", "6", "h5", "6", "h6", "6",
        "ul", "6", "ol", "6", "dl", "6", "dir", "6", "menu", "6", "pre", "6", "div", "6", "center", "6",
        "blockquote", "6", "form", "6", "address", "6", "li", "6", "dt", "6", "dd", "6",
        "table", "38", "caption", "38", "tr", "6", "td", "38", "th", "38",
        "option", "2", "select", "64", "textarea", "64", "object", "64", "applet", "64", "map", "0",
        "a", "16", "b", "16", "big", "16", "cite", "16", "code", "16", "dfn", "16", "em", "16", "font", "16",
        "i", "16", "kbd", "16", "s", "16", "samp", "16", "small", "16", "strike", "16", "strong", "16",
        "sub", "16", "sup", "16", "tt", "16", "u", "16", "var", "16"
    };

    /** The characters with a name from 160 on */
    private static final String LATIN = "nbsp iexcl cent pound curren yen brvbar sect uml copy ordf laquo not shy reg macr "
        + "deg plusmn sup2 sup3 acute micro para middot cedil sup1 ordm raquo frac14 frac12 frac34 iquest "
        + "Agrave Aacute Acirc Atilde Auml Aring AElig Ccedil Egrave Eacute Ecirc Euml Igrave Iacute Icirc Iuml "
        + "ETH Ntilde Ograve Oacute Ocirc Otilde Ouml times Oslash Ugrave Uacute Ucirc Uuml Yacute THORN szlig "
        + "agrave aacute acirc atilde auml aring aelig ccedil egrave eacute ecirc euml igrave iacute icirc iuml "
        + "eth ntilde ograve oacute ocirc otilde ouml divide oslash ugrave uacute ucirc uuml yacute thorn yuml ";
    private static final String[] OTHERS = {
        "amp", "&", "lt", "<", "gt", ">", "quot", "\"", "apos", "'", "euro", "\u20ac",
        "ndash", "\u2013", "mdash", "\u2014", "lsquo", "\u2018", "rsquo", "\u2019", "sbquo", "\u201a",
        "ldquo", "\u201c", "rdquo", "\u201d", "bdquo", "\u201e", "bull", "\u2022", "hellip", "\u2026",
        "trade", "\u2122", "larr", "\u2190", "uarr", "\u2191", "rarr", "\u2192", "darr", "\u2193",
        "minus", "\u2212", "ensp", "\u2002", "emsp", "\u2003", "thinsp", "\u2009", "OElig", "\u0152",
        "oelig", "\u0153", "Scaron", "\u0160", "scaron", "\u0161", "Yuml", "\u0178", "lsaquo", "\u2039", "rsaquo", "\u203a"
    };
    /** 0x80 to 0x9f as Windows has them; many pages use these numbers */
    private static final String WINDOWS = "\u20ac\u0081\u201a\u0192\u201e\u2026\u2020\u2021\u02c6\u2030\u0160\u2039\u0152\u008d\u017d\u008f"
        + "\u0090\u2018\u2019\u201c\u201d\u2022\u2013\u2014\u02dc\u2122\u0161\u203a\u0153\u009d\u017e\u0178";

    /** Name to Tag */
    private static HashMap tags;
    /** Name to Character, made for the first entity that is not in OTHERS */
    private static HashMap entities;

    private static class Tag {
        final HTML.Tag html;
        final int kind;

        Tag(HTML.Tag html, int kind) {
            this.html = html;
            this.kind = kind;
        }
    }

    /** One page being read */
    private static class Page {
        final HTMLEditorKit.ParserCallback out;
        char[] b = new char[4096];
        int end;
        int pos;
        /** The open tags (Tag), the innermost one last */
        final ArrayList open = new ArrayList();
        /** Their attributes */
        final ArrayList openAttributes = new ArrayList();
        /** Styles that ended with a block and go on in the next one */
        final ArrayList again = new ArrayList();
        /** A space that is only written when something follows in the line */
        boolean space;
        /** Nothing in this line yet */
        boolean lineStart = true;
        /** Whether there was one */
        boolean head, body;
        final StringBuffer text = new StringBuffer();
        /** Text that waits for a space or more text behind it */
        final StringBuffer held = new StringBuffer();
        int heldPos;

        Page(Reader r, HTMLEditorKit.ParserCallback out) throws IOException {
            this.out = out;
            int n;
            while((n = r.read(b, end, b.length - end)) >= 0) {
                end += n;
                if(end == b.length) {
                    char[] more = new char[end * 2];
                    System.arraycopy(b, 0, more, 0, end);
                    b = more;
                }
            }
        }

        /* ----- what goes out ----- */

        void writeText() {
            if(held.length() == 0) return;
            char[] c = chars(held);
            held.setLength(0);
            out.handleText(c, heldPos);
        }

        void start(Tag t, MutableAttributeSet a) {
            open.add(t);
            if(t.html == HTML.Tag.HEAD) head = true;
            // The callback may change its set
            openAttributes.add((t.kind & STYLE) != 0 ? a.copyAttributes() : null);
            writeText();
            out.handleStartTag(t.html, a, pos);
        }

        void implied(String name) {
            SimpleAttributeSet a = new SimpleAttributeSet();
            a.addAttribute(HTMLEditorKit.ParserCallback.IMPLIED, Boolean.TRUE);
            start(tag(name), a);
        }

        Tag top() {
            return open.isEmpty() ? null : (Tag)open.get(open.size() - 1);
        }

        /** Ends the open tags down to number i; styles go on after a block */
        void endTo(int i, boolean keepStyles) {
            for(int n = open.size() - 1; n >= i; n--) {
                Tag t = (Tag)open.remove(n);
                Object a = openAttributes.remove(n);
                if(keepStyles && (t.kind & STYLE) != 0 && n > i) {
                    again.add(0, a);
                    again.add(0, t);
                }
                if((t.kind & BLOCK) != 0) newLine();
                writeText();
                out.handleEndTag(t.html, pos);
            }
        }

        void newLine() {
            space = false;
            lineStart = true;
        }

        /**
         * Finds an open tag: one of the names, but not outside of the tag
         * "border" (null: any table cell and the like)
         */
        int find(HTML.Tag a, HTML.Tag b, HTML.Tag border) {
            for(int i = open.size() - 1; i >= 0; i--) {
                Tag t = (Tag)open.get(i);
                if(t.html == a || t.html == b) return i;
                if(border == null ? (t.kind & BORDER) != 0 : t.html == border) return -1;
            }
            return -1;
        }

        void endIfOpen(HTML.Tag a, HTML.Tag b, HTML.Tag border) {
            int i = find(a, b, border);
            if(i >= 0) endTo(i, border == null);
        }

        void ensureHead() {
            if(open.isEmpty()) implied("html");
            if(!body && !head) implied("head");
        }

        void ensureBody() {
            if(body) return;
            ensureHead();
            endTo(1, false);
            body = true;
            implied("body");
        }

        /** Directly in a table or a row there is nothing but cells */
        void ensureCell() {
            for(int i = open.size() - 1; i >= 0; i--) {
                Tag t = (Tag)open.get(i);
                if((t.kind & STYLE) != 0) continue;
                if(t.html == HTML.Tag.TABLE) implied("tr");
                else if(t.html != HTML.Tag.TR) return;
                implied("td");
                return;
            }
        }

        void continueStyles() {
            while(!again.isEmpty()) {
                Tag t = (Tag)again.remove(0);
                start(t, (MutableAttributeSet)((javax.swing.text.AttributeSet)again.remove(0)).copyAttributes());
            }
        }

        void flushSpace() {
            if(space && !lineStart) held.append(' ');
            space = false;
        }

        /** Text between two tags; spaces and line ends become one space */
        void text(int from, int to) {
            int i = from;
            while(i < to && b[i] <= ' ') i++;
            if(i > from) space = true;
            if(i == to) return;
            ensureBody();
            ensureCell();
            continueStyles();
            StringBuffer text = held;
            if(text.length() == 0) heldPos = from;
            if(space && !lineStart) text.append(' ');
            space = false;
            while(i < to) {
                char c = b[i];
                if(c <= ' ') {
                    space = true;
                    i++;
                    continue;
                }
                if(space) {
                    text.append(' ');
                    space = false;
                }
                if(c == '&') i = entity(i, to, text, false);
                else {
                    // As many characters at once as possible
                    int n = i + 1;
                    while(n < to && b[n] > ' ' && b[n] != '&') n++;
                    text.append(b, i, n - i);
                    i = n;
                }
            }
            lineStart = false;
        }

        /** Text in which spaces and line ends count */
        void exactText(int from, int to) {
            text.setLength(0);
            for(int i = from; i < to;) {
                char c = b[i];
                if(c == '&') {
                    i = entity(i, to, text, false);
                    continue;
                }
                i++;
                if(c == '\r') {
                    if(i < to && b[i] == '\n') continue;
                    c = '\n';
                }
                text.append(c);
            }
            writeText();
            if(text.length() > 0) out.handleText(chars(text), from);
        }

        static char[] chars(StringBuffer s) {
            char[] c = new char[s.length()];
            s.getChars(0, c.length, c, 0);
            return c;
        }

        /**
         * Decodes the entity at i, returns the position after it. In an
         * address "&copy=1" is no entity.
         */
        int entity(int i, int to, StringBuffer s, boolean attribute) {
            int n = i + 1;
            if(n < to && b[n] == '#') {
                n++;
                int radix = 10, value = 0;
                if(n < to && (b[n] == 'x' || b[n] == 'X')) {
                    radix = 16;
                    n++;
                }
                int first = n, d;
                while(n < to && (d = Character.digit(b[n], radix)) >= 0) {
                    if(value < 0x110000) value = value * radix + d;
                    n++;
                }
                if(n > first) {
                    if(value >= 0x80 && value < 0xa0) value = WINDOWS.charAt(value - 0x80);
                    if(value >= 0x10000 && value < 0x110000) {
                        value -= 0x10000;
                        s.append((char)(0xd800 + (value >> 10))).append((char)(0xdc00 + (value & 0x3ff)));
                    }
                    else s.append(value == 0 || value > 0xffff ? '?' : (char)value);
                    return n < to && b[n] == ';' ? n + 1 : n;
                }
            }
            else {
                while(n < to && n - i < 10 && (b[n] >= 'a' && b[n] <= 'z' || b[n] >= 'A' && b[n] <= 'Z' || b[n] >= '0' && b[n] <= '9')) n++;
                Character c = attribute && (n == to || b[n] != ';') ? null : HtmlParser.entity(new String(b, i + 1, n - i - 1));
                if(c != null) {
                    s.append(c.charValue());
                    return n < to && b[n] == ';' ? n + 1 : n;
                }
            }
            s.append('&');
            return i + 1;
        }

        /* ----- what comes in ----- */

        int indexOf(char c, int from) {
            while(from < end && b[from] != c) from++;
            return from;
        }

        /** Finds "</name" */
        int endTag(String name, int from) {
            int n = name.length();
            for(int i = from; i + n + 1 < end; i++) {
                if(b[i] != '<' || b[i + 1] != '/') continue;
                int k = 0;
                while(k < n && Character.toLowerCase(b[i + 2 + k]) == name.charAt(k)) k++;
                if(k == n) return i;
            }
            return end;
        }

        void parse() {
            while(pos < end) {
                int start = pos;
                // A "<" without a letter after it is text
                int i = start;
                while((i = indexOf('<', i)) < end) {
                    char c = i + 1 < end ? b[i + 1] : ' ';
                    if(c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '/' || c == '!' || c == '?') break;
                    i++;
                }
                if(i > start) {
                    if(find(HTML.Tag.PRE, null, null) >= 0) {
                        continueStyles();
                        // The line end before </pre> is not a line of its own
                        int to = i;
                        if(i + 5 < end && b[i + 1] == '/' && Character.toLowerCase(b[i + 2]) == 'p' && b[to - 1] == '\n') to--;
                        if(to > start && to < i && b[to - 1] == '\r') to--;
                        exactText(start, to);
                    }
                    else text(start, i);
                }
                if(i >= end) break;
                pos = i;
                char c = b[i + 1];
                if(c == '!' || c == '?') comment();
                else if(c == '/') endTag();
                else startTag();
            }
            pos = end;
            ensureBody();
            endTo(0, false);
        }

        void comment() {
            if(pos + 3 < end && b[pos + 2] == '-' && b[pos + 3] == '-') {
                int i = pos + 4;
                while(i < end && !(b[i] == '>' && b[i - 1] == '-' && b[i - 2] == '-')) i++;
                if(i < end) {
                    int from = pos + 4;
                    char[] c = new char[Math.max(0, i - 2 - from)];
                    System.arraycopy(b, from, c, 0, c.length);
                    writeText();
                    out.handleComment(c, pos);
                    pos = i + 1;
                    return;
                }
            }
            pos = Math.min(end, indexOf('>', pos) + 1);
        }

        String name() {
            int from = pos;
            while(pos < end && b[pos] > ' ' && b[pos] != '>' && b[pos] != '/' && b[pos] != '=') pos++;
            return new String(b, from, pos - from).toLowerCase(java.util.Locale.ENGLISH);
        }

        void skipSpace() {
            while(pos < end && b[pos] <= ' ') pos++;
        }

        /** Reads up to the ">", which is skipped too */
        SimpleAttributeSet attributes() {
            SimpleAttributeSet a = new SimpleAttributeSet();
            while(true) {
                while(pos < end && (b[pos] <= ' ' || b[pos] == '/' || b[pos] == '=')) pos++;
                if(pos >= end) return a;
                if(b[pos] == '>') {
                    pos++;
                    return a;
                }
                String name = name();
                skipSpace();
                String value = HTML.NULL_ATTRIBUTE_VALUE;
                if(pos < end && b[pos] == '=') {
                    pos++;
                    skipSpace();
                    int from = pos;
                    if(pos < end && (b[pos] == '"' || b[pos] == '\'')) {
                        from++;
                        pos = indexOf(b[pos], from);
                        value = value(from, pos);
                        if(pos < end) pos++;
                    }
                    else {
                        while(pos < end && b[pos] > ' ' && b[pos] != '>') pos++;
                        value = value(from, pos);
                    }
                }
                Object key = HTML.getAttributeKey(name);
                if(key == null) key = name;
                if(!a.isDefined(key)) a.addAttribute(key, value);
            }
        }

        String value(int from, int to) {
            int i = from;
            while(i < to && b[i] != '&') i++;
            if(i == to) return new String(b, from, to - from);
            text.setLength(0);
            for(i = from; i < to;) {
                if(b[i] == '&') i = entity(i, to, text, true);
                else text.append(b[i++]);
            }
            return text.toString();
        }

        void endTag() {
            pos += 2;
            Tag t = tag(name());
            pos = Math.min(end, indexOf('>', pos) + 1);
            // The end of the page comes at the end
            if(t == null || (t.kind & (EMPTY | IGNORED)) != 0 || t.html == HTML.Tag.HTML || t.html == HTML.Tag.BODY) return;
            if((t.kind & STYLE) != 0) {
                for(int i = again.size() - 2; i >= 0; i -= 2) {
                    if(((Tag)again.get(i)).html == t.html) {
                        again.remove(i);
                        again.remove(i);
                        return;
                    }
                }
            }
            int i = t.html == HTML.Tag.TR || (t.kind & BORDER) != 0 ?
                find(t.html, null, t.html == HTML.Tag.TABLE ? HTML.Tag.BODY : HTML.Tag.TABLE) : find(t.html, null, null);
            if(i < 0) return;
            // <b><i></b></i>: the inner one goes on
            if((t.kind & STYLE) != 0) {
                boolean only = true;
                for(int n = open.size() - 1; n > i; n--) only &= (((Tag)open.get(n)).kind & STYLE) != 0;
                endTo(i, only);
                if(only) continueStyles();
            }
            else {
                endTo(i, (t.kind & BORDER) == 0);
                if((t.kind & THING) != 0) lineStart = false;
            }
        }

        void startTag() {
            int start = pos++;
            String name = name();
            Tag t = tag(name);
            SimpleAttributeSet a = attributes();
            if(t == null || (t.kind & IGNORED) != 0) {
                // The next row does not belong to the last one of the head
                if(name.equals("tbody") || name.equals("tfoot")) endIfOpen(HTML.Tag.TR, null, HTML.Tag.TABLE);
                return;
            }
            HTML.Tag h = t.html;
            if(h == HTML.Tag.HTML) {
                if(open.isEmpty()) start(t, a);
                return;
            }
            if(h == HTML.Tag.HEAD) {
                if(open.isEmpty()) implied("html");
                if(!head && !body) start(t, a);
                return;
            }
            if(h == HTML.Tag.BODY || (h == HTML.Tag.FRAMESET && !body)) {
                if(body) return;
                ensureHead();
                endTo(1, false);
                body = true;
                start(t, a);
                newLine();
                return;
            }
            if((t.kind & HEAD) != 0) {
                ensureHead();
                if((t.kind & EMPTY) != 0) {
                    writeText();
                    out.handleSimpleTag(h, a, start);
                    return;
                }
                // The text up to the end tag is no HTML
                int to = endTag(name, pos);
                start(t, a);
                if(h == HTML.Tag.TITLE) exactText(pos, to);
                else if(h == HTML.Tag.STYLE) styleSheet(pos, to);
                pos = Math.min(end, indexOf('>', to) + 1);
                endTo(open.size() - 1, false);
                return;
            }

            ensureBody();
            // What this tag ends
            if((t.kind & ENDS_P) != 0) endIfOpen(HTML.Tag.P, null, null);
            if(h == HTML.Tag.LI) {
                int list = Math.max(find(HTML.Tag.UL, HTML.Tag.OL, null), find(HTML.Tag.DIR, HTML.Tag.MENU, null));
                int li = find(h, null, null);
                if(li > list) endTo(li, true);
            }
            else if(h == HTML.Tag.DT || h == HTML.Tag.DD) endIfOpen(HTML.Tag.DT, HTML.Tag.DD, HTML.Tag.DL);
            else if(h == HTML.Tag.OPTION) endIfOpen(h, null, HTML.Tag.SELECT);
            else if(h == HTML.Tag.A) {
                endIfOpen(h, null, null);
                continueStyles();
            }
            else if(h == HTML.Tag.TR || h == HTML.Tag.TD || h == HTML.Tag.TH) {
                int table = find(HTML.Tag.TABLE, null, HTML.Tag.BODY);
                if(table < 0) return;
                again.clear();
                if(h == HTML.Tag.TR) endTo(table + 1, false);
                else {
                    int tr = find(HTML.Tag.TR, null, HTML.Tag.TABLE);
                    if(tr < 0) {
                        endTo(table + 1, false);
                        implied("tr");
                        tr = open.size() - 1;
                    }
                    endTo(tr + 1, false);
                }
            }
            else if(h == HTML.Tag.CAPTION) {
                if(top().html != HTML.Tag.TABLE) return;
            }
            else if(h == HTML.Tag.FORM) {
                // Between table and row: the document has no place for it
                if(top().html == HTML.Tag.TABLE || top().html == HTML.Tag.TR) return;
            }
            else ensureCell();

            if((t.kind & BLOCK) != 0) newLine();
            else {
                continueStyles();
                if(h == HTML.Tag.BR) space = false;
                else flushSpace();
            }
            if((t.kind & EMPTY) != 0) {
                writeText();
                out.handleSimpleTag(h, a, start);
                if(h == HTML.Tag.BR) newLine();
                else if((t.kind & BLOCK) == 0) lineStart = false;
                return;
            }
            start(t, a);
            if(h == HTML.Tag.TEXTAREA) {
                int to = endTag(name, pos);
                if(pos < to && b[pos] == '\r') pos++;
                if(pos < to && b[pos] == '\n') pos++;
                exactText(pos, to);
                pos = to;
            }
            else if(h == HTML.Tag.PRE) {
                if(pos < end && b[pos] == '\r') pos++;
                if(pos < end && b[pos] == '\n') pos++;
            }
        }

        /** Without the comment around it, for browsers that did not know it */
        void styleSheet(int from, int to) {
            while(from < to && b[from] <= ' ') from++;
            while(to > from && b[to - 1] <= ' ') to--;
            if(to - from >= 4 && b[from] == '<' && b[from + 1] == '!') from += 4;
            if(to - from >= 3 && b[to - 1] == '>' && b[to - 2] == '-') to -= 3;
            if(to > from) out.handleText(new String(b, from, to - from).toCharArray(), from);
        }
    }

    static synchronized Tag tag(String name) {
        if(tags == null) {
            tags = new HashMap(200);
            for(int i = 0; i < KINDS.length; i += 2) {
                HTML.Tag h = HTML.getTag(KINDS[i]);
                if(h != null) tags.put(KINDS[i], new Tag(h, Integer.parseInt(KINDS[i + 1])));
            }
        }
        return (Tag)tags.get(name);
    }

    static synchronized Character entity(String name) {
        for(int i = 0; i < 10; i += 2) if(OTHERS[i].equals(name)) return new Character(OTHERS[i + 1].charAt(0));
        if(entities == null) {
            entities = new HashMap(300);
            for(int i = 0; i < OTHERS.length; i += 2) entities.put(OTHERS[i], new Character(OTHERS[i + 1].charAt(0)));
            char c = 160;
            for(int from = 0, to; (to = LATIN.indexOf(' ', from)) >= 0; from = to + 1) {
                entities.put(LATIN.substring(from, to), new Character(c++));
            }
        }
        return (Character)entities.get(name);
    }

    public void parse(Reader r, HTMLEditorKit.ParserCallback callback, boolean ignoreCharSet) throws IOException {
        new Page(r, callback).parse();
        callback.handleEndOfLineString("\n");
    }

    /** Signs that no font of the Amiga has, as others that look alike */
    public static char[] display(char[] text) {
        int i = 0;
        while(i < text.length && text[i] < 256) i++;
        if(i == text.length) return text;
        StringBuffer s = new StringBuffer(text.length + 8);
        for(i = 0; i < text.length; i++) {
            char c = text[i];
            if(c < 256) s.append(c);
            else if(c >= '\u2010' && c <= '\u2015' || c == '\u2212') s.append('-');
            else if(c >= '\u2018' && c <= '\u201b' || c == '\u2032') s.append('\'');
            else if(c >= '\u201c' && c <= '\u201f' || c == '\u2033') s.append('"');
            else if(c >= '\u2000' && c <= '\u200a') s.append(' ');
            else if(c >= '\u200b' && c <= '\u200f' || c == '\ufeff') continue;
            else if(c == '\u2022' || c == '\u25cf' || c == '\u25aa') s.append('\u00b7');
            else if(c == '\u2026') s.append("...");
            else if(c == '\u20ac') s.append("EUR");
            else if(c == '\u2122') s.append("(TM)");
            else if(c == '\u2190' || c == '\u2039') s.append('<');
            else if(c == '\u2192' || c == '\u203a') s.append('>');
            else s.append(c);
        }
        char[] result = new char[s.length()];
        s.getChars(0, result.length, result, 0);
        return result;
    }
}

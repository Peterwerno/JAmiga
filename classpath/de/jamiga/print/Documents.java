/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package de.jamiga.print;

import java.awt.Font;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.Image;
import java.awt.MediaTracker;
import java.awt.Toolkit;
import java.awt.geom.AffineTransform;
import java.awt.print.PageFormat;
import java.awt.print.Pageable;
import java.awt.print.Printable;
import java.awt.print.PrinterException;
import java.io.ByteArrayOutputStream;
import java.io.CharArrayReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.ByteArrayInputStream;
import java.io.Reader;
import java.io.StringReader;
import java.net.URL;
import java.util.Vector;
import javax.print.Doc;
import javax.print.DocFlavor;

/** What javax.print can get to print: pages, texts, pictures and finished PostScript */
final class Documents {
    /** One of these three */
    Pageable pages;
    String text;
    byte[] postScript;

    private static byte[] read(InputStream in) throws IOException {
        try {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] b = new byte[4096];
            int n;
            while((n = in.read(b)) >= 0) out.write(b, 0, n);
            return out.toByteArray();
        }
        finally {
            in.close();
        }
    }

    private static String read(Reader in) throws IOException {
        try {
            StringBuffer s = new StringBuffer();
            char[] c = new char[2048];
            int n;
            while((n = in.read(c)) >= 0) s.append(c, 0, n);
            return s.toString();
        }
        finally {
            in.close();
        }
    }

    Documents(Doc doc, Settings settings, PageFormat usual) throws IOException, PrinterException {
        DocFlavor flavor = doc.getDocFlavor();
        Object data = doc.getPrintData();
        String type = flavor.getMediaType() + "/" + flavor.getMediaSubtype(), kind = flavor.getRepresentationClassName();
        if(data instanceof Pageable && kind.equals("java.awt.print.Pageable")) pages = (Pageable)data;
        else if(data instanceof Printable && kind.equals("java.awt.print.Printable")) pages = new Pages((Printable)data, settings.page(usual), Pageable.UNKNOWN_NUMBER_OF_PAGES);
        else if(data instanceof String) text = (String)data;
        else if(data instanceof char[]) text = read(new CharArrayReader((char[])data));
        else if(data instanceof Reader) text = read((Reader)data);
        else {
            byte[] b;
            if(data instanceof byte[]) b = (byte[])data;
            else if(data instanceof InputStream) b = read((InputStream)data);
            else if(data instanceof URL) b = read(((URL)data).openStream());
            else throw new IOException("Cannot print " + data);
            if(type.equals("application/octet-stream")) {
                int first = b.length < 4 ? 0 : (b[0] & 255) << 8 | b[1] & 255;
                type = first == 0x2521 ? "application/postscript" : first == 0x4749 || first == 0x8950 || first == 0xFFD8 ? "image/" : "text/plain";
            }
            if(type.equals("application/postscript")) postScript = b;
            else if(type.startsWith("image/")) pages = new Pages(new Picture(b), settings.page(usual), 1);
            else {
                String set = flavor.getParameter("charset");
                text = read(set == null ? new InputStreamReader(new ByteArrayInputStream(b)) : new InputStreamReader(new ByteArrayInputStream(b), set));
            }
        }
        if(text != null) {
            Text t = new Text(text, settings.page(usual));
            pages = new Pages(t, t.format, t.pages.size());
        }
    }

    /** All pages alike, as when a program gives only a Printable */
    static final class Pages implements Pageable {
        private final Printable printable;
        private final PageFormat format;
        private final int count;

        Pages(Printable printable, PageFormat format, int count) {
            this.printable = printable;
            this.format = format;
            this.count = count;
        }

        public int getNumberOfPages() {
            return count;
        }

        public PageFormat getPageFormat(int page) {
            return format;
        }

        public Printable getPrintable(int page) {
            return printable;
        }
    }

    /** A picture in the middle, smaller if it does not fit */
    private static final class Picture implements Printable {
        private final Image image;

        Picture(byte[] data) throws IOException {
            image = Toolkit.getDefaultToolkit().createImage(data);
            MediaTracker t = new MediaTracker(new java.awt.Container());
            t.addImage(image, 0);
            try {
                t.waitForID(0);
            }
            catch(InterruptedException e) {
                Thread.currentThread().interrupt();
            }
            if(t.isErrorID(0) || image.getWidth(null) <= 0) throw new IOException("This picture cannot be read");
        }

        public int print(Graphics g, PageFormat f, int page) {
            if(page > 0) return NO_SUCH_PAGE;
            double w = image.getWidth(null), h = image.getHeight(null);
            double scale = Math.min(1, Math.min(f.getImageableWidth() / w, f.getImageableHeight() / h));
            AffineTransform t = AffineTransform.getTranslateInstance(f.getImageableX() + (f.getImageableWidth() - w * scale) / 2,
                f.getImageableY() + (f.getImageableHeight() - h * scale) / 2);
            t.scale(scale, scale);
            ((Graphics2D)g).drawImage(image, t, null);
            return PAGE_EXISTS;
        }
    }

    /** A text in a typewriter font */
    private static final class Text implements Printable {
        private static final int SIZE = 10, LINE = 12, TAB = 8;

        final PageFormat format;
        /** Of Vectors with the lines */
        final Vector pages = new Vector();
        private final int columns, rows;
        private Vector page;

        Text(String s, PageFormat format) {
            this.format = format;
            columns = Math.max(1, (int)(format.getImageableWidth() / (SIZE * 0.6)));
            rows = Math.max(1, (int)(format.getImageableHeight() / LINE));
            page = new Vector();
            pages.addElement(page);
            StringBuffer b = new StringBuffer();
            for(int i = 0; i < s.length(); i++) {
                char c = s.charAt(i);
                if(c == '\r') {
                    if(i + 1 < s.length() && s.charAt(i + 1) == '\n') continue;
                    c = '\n';
                }
                if(c == '\t') do put(b, ' '); while(b.length() % TAB != 0);
                else if(c == '\n') line(b);
                else if(c == '\f') {
                    if(b.length() > 0) line(b);
                    page = new Vector();
                    pages.addElement(page);
                }
                else if(c >= ' ') put(b, c);
            }
            if(b.length() > 0) line(b);
            if(pages.size() > 1 && page.isEmpty()) pages.removeElementAt(pages.size() - 1);
        }

        private void put(StringBuffer b, char c) {
            if(b.length() == columns) line(b);
            b.append(c);
        }

        private void line(StringBuffer b) {
            if(page.size() == rows) {
                page = new Vector();
                pages.addElement(page);
            }
            page.addElement(b.toString());
            b.setLength(0);
        }

        public int print(Graphics g, PageFormat f, int number) {
            if(number >= pages.size()) return NO_SUCH_PAGE;
            Vector p = (Vector)pages.elementAt(number);
            g.setFont(new Font("Monospaced", Font.PLAIN, SIZE));
            for(int i = 0; i < p.size(); i++)
                ((Graphics2D)g).drawString((String)p.elementAt(i), (float)f.getImageableX(), (float)f.getImageableY() + SIZE + i * LINE);
            return PAGE_EXISTS;
        }
    }
}

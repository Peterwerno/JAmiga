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

import java.awt.geom.AffineTransform;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.Vector;
import java.util.zip.Deflater;
import java.util.zip.DeflaterOutputStream;

/** Pages as a PDF file (version 1.4). */
final class PdfFile extends PageFile {
    private static final String[] WORDS = {
        "m\n", "l\n", "c\n", "h\n", "f\n", "f*\n", "S\n", "W n\n", "W* n\n", "q\n", "Q\n", "w ", "J ", "j ", "M ", "d\n", "re\n"
    };

    private final OutputStream out;
    private int position;
    /** Where each object begins, the first has the number 1 */
    private final Vector offsets = new Vector();
    private final Vector pages = new Vector();
    private final String title;

    private final PdfFonts fonts = new PdfFonts(this);
    /** The number of the object for each transparency that was used */
    private final int[] alphas = new int[256];
    /** Only the pictures of this page */
    private final Vector pictures = new Vector();

    private ByteArrayOutputStream content;
    private DeflaterOutputStream packed;
    private final Deflater deflater = new Deflater(3);
    private double width, height;

    /** 1: the catalog, 2: the pages */
    PdfFile(OutputStream out, String title) throws IOException {
        this.out = out;
        this.title = title;
        offsets.addElement(null);
        offsets.addElement(null);
        put("%PDF-1.4\n%\u00E4\u00F6\u00FC\u00DF\n");
    }

    String word(int what) {
        return WORDS[what];
    }

    private void put(String s) throws IOException {
        put(s.getBytes("ISO-8859-1"));
    }

    private void put(byte[] d) throws IOException {
        out.write(d);
        position += d.length;
    }

    /** The number for a new object, which begins here or is written later */
    int object() {
        offsets.addElement(new Integer(position));
        return offsets.size();
    }

    void object(int number, String s) throws IOException {
        offsets.setElementAt(new Integer(position), number - 1);
        put(number + " 0 obj\n" + s + "\nendobj\n");
    }

    int stream(String entries, byte[] data) throws IOException {
        int n = object();
        put(n + " 0 obj\n<< " + entries + " /Filter /FlateDecode /Length " + data.length + " >>\nstream\n");
        put(data);
        put("\nendstream\nendobj\n");
        return n;
    }

    void begin(double width, double height) throws IOException {
        this.width = width;
        this.height = height;
        content = new ByteArrayOutputStream(4096);
        // (one for all pages: it needs much memory)
        deflater.reset();
        packed = new DeflaterOutputStream(content, deflater);
        pictures.removeAllElements();
        reset();
        b.append("0.1 0 0 -0.1 0 ");
        number(height, 4).b.append("cm\n");
    }

    void write(byte[] data, int length) throws IOException {
        packed.write(data, 0, length);
    }

    void end() throws IOException {
        uncut();
        flush();
        packed.finish();
        if(error != null) throw error;
        int n = stream("", content.toByteArray());
        content = null;
        packed = null;
        StringBuffer s = new StringBuffer("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 ");
        s.append((float)width).append(' ').append((float)height).append("]\n/Contents ").append(n).append(" 0 R /Resources <<\n/Font <<");
        fonts.list(s);
        s.append(" >>\n/ExtGState <<");
        for(int i = 0; i < 256; i++) if(alphas[i] != 0) s.append(" /A").append(i).append(' ').append(alphas[i]).append(" 0 R");
        s.append(" >>\n/XObject <<");
        for(int i = 0; i < pictures.size(); i++) s.append(" /P").append(pictures.elementAt(i)).append(' ').append(pictures.elementAt(i)).append(" 0 R");
        int page = object();
        object(page, s.append(" >> >> >>").toString());
        pages.addElement(new Integer(page));
    }

    void finish() throws IOException {
        fonts.finish();
        StringBuffer s = new StringBuffer("<< /Type /Pages /Kids [");
        for(int i = 0; i < pages.size(); i++) s.append(i % 12 == 11 ? '\n' : ' ').append(pages.elementAt(i)).append(" 0 R");
        object(2, s.append(" ] /Count ").append(pages.size()).append(" >>").toString());
        object(1, "<< /Type /Catalog /Pages 2 0 R >>");
        b.setLength(0);
        b.append("<< /Producer (JAmiga)");
        if(title != null) {
            // (titles in other letters are left out, not wrong)
            boolean known = true;
            for(int i = 0; i < title.length(); i++) known &= title.charAt(i) >= ' ' && title.charAt(i) < 256;
            if(known) {
                b.append(" /Title ");
                quote(title, 0, title.length());
            }
        }
        int info = object();
        object(info, b.append(" >>").toString());
        b.setLength(0);
        int start = position, n = offsets.size() + 1;
        s = new StringBuffer("xref\n0 " + n + "\n0000000000 65535 f \n");
        for(int i = 0; i < n - 1; i++) {
            String o = offsets.elementAt(i).toString();
            s.append("0000000000".substring(o.length())).append(o).append(" 00000 n \n");
        }
        s.append("trailer\n<< /Size ").append(n).append(" /Root 1 0 R /Info ").append(info).append(" 0 R >>\nstartxref\n")
            .append(start).append("\n%%EOF\n");
        put(s.toString());
        out.flush();
    }

    private int alpha = 255;

    void state(boolean restored) {
        alpha = 255;
    }

    void color(int argb) {
        int a = argb >>> 24, red = argb >> 16 & 255, green = argb >> 8 & 255, blue = argb & 255;
        if(a != alpha) alpha(a);
        if(red == green && green == blue) {
            number(red / 255.0, 4).b.append("g ");
            number(red / 255.0, 4).b.append("G\n");
            return;
        }
        for(int i = 0; i < 2; i++)
            number(red / 255.0, 4).number(green / 255.0, 4).number(blue / 255.0, 4).b.append(i == 0 ? "rg " : "RG\n");
    }

    private void alpha(int a) {
        alpha = a;
        if(alphas[a] == 0) try {
            // (the page itself is written later)
            int n = object();
            String v = String.valueOf(Math.round(a / 0.255) / 1000f);
            object(n, "<< /ca " + v + " /CA " + v + " >>");
            alphas[a] = n;
        }
        catch(IOException e) {
            if(error == null) error = e;
            return;
        }
        b.append("/A").append(a).append(" gs\n");
    }

    void letters(int font, String s, AffineTransform t, float[] x) throws IOException {
        fonts.text(font, s, t, x);
    }

    void picture(Picture p, AffineTransform t) throws IOException {
        String size = "/Type /XObject /Subtype /Image /Width " + p.width + " /Height " + p.height + " /BitsPerComponent 8 ";
        String entries = "";
        if(!p.opaque) {
            Bytes data = new Bytes();
            byte[] row = new byte[p.width];
            for(int y = 0, i = 0; y < p.height; y++) {
                for(int x = 0; x < p.width; x++) row[x] = (byte)(p.pixels[i++] >>> 24);
                data.write(row);
            }
            entries = "/SMask " + stream(size + "/ColorSpace /DeviceGray", data.finished()) + " 0 R ";
        }
        boolean grey = isGrey(p);
        Bytes data = new Bytes();
        byte[] row = new byte[grey ? p.width : 3 * p.width];
        for(int y = 0; y < p.height; y++) {
            row(p, y, grey, row);
            data.write(row);
        }
        int n = stream(size + entries + (grey ? "/ColorSpace /DeviceGray" : "/ColorSpace /DeviceRGB"), data.finished());
        pictures.addElement(new Integer(n));
        if(alpha != 255) alpha(255);
        // A picture is one unit wide and high, and begins at the bottom
        AffineTransform m = new AffineTransform(t);
        m.translate(0, p.height);
        m.scale(p.width, -p.height);
        b.append("q ");
        number(m.getScaleX(), 4).number(m.getShearY(), 4).number(m.getShearX(), 4).number(m.getScaleY(), 4)
            .number(m.getTranslateX(), 1).number(m.getTranslateY(), 1).b.append("cm /P").append(n).append(" Do Q\n");
    }

    private static final class Bytes extends DeflaterOutputStream {
        Bytes() {
            super(new ByteArrayOutputStream(8192), new Deflater(3), 2048);
        }

        byte[] finished() throws IOException {
            finish();
            return ((ByteArrayOutputStream)out).toByteArray();
        }
    }
}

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

import java.awt.print.PageFormat;
import java.awt.print.Paper;
import java.io.File;
import java.util.Vector;
import javax.print.DocFlavor;
import javax.print.attribute.Attribute;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.HashAttributeSet;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.CopiesSupported;
import javax.print.attribute.standard.Destination;
import javax.print.attribute.standard.Fidelity;
import javax.print.attribute.standard.JobName;
import javax.print.attribute.standard.Media;
import javax.print.attribute.standard.MediaPrintableArea;
import javax.print.attribute.standard.MediaSizeName;
import javax.print.attribute.standard.OrientationRequested;
import javax.print.attribute.standard.PageRanges;
import javax.print.attribute.standard.PrintQuality;
import javax.print.attribute.standard.RequestingUserName;
import javax.print.attribute.standard.SheetCollate;

/** What our print services can print, and which attributes they know */
final class Abilities {
    private static final MediaSizeName[] PAPER = {
        MediaSizeName.ISO_A4, MediaSizeName.ISO_A3, MediaSizeName.ISO_A5, MediaSizeName.ISO_A6, MediaSizeName.ISO_B5,
        MediaSizeName.NA_LETTER, MediaSizeName.NA_LEGAL, MediaSizeName.EXECUTIVE
    };
    private static final OrientationRequested[] WAYS = {
        OrientationRequested.PORTRAIT, OrientationRequested.LANDSCAPE, OrientationRequested.REVERSE_LANDSCAPE
    };
    private static final int MOST_COPIES = 999;

    private final boolean postScript, stream;
    private final MediaSizeName paper;

    /**
     * @param postScript finished PostScript can be printed, too
     * @param stream there is no choice of the file
     */
    Abilities(boolean postScript, boolean stream, MediaSizeName paper) {
        this.postScript = postScript;
        this.stream = stream;
        this.paper = paper;
    }

    DocFlavor[] flavors() {
        Vector v = new Vector();
        v.addElement(DocFlavor.SERVICE_FORMATTED.PAGEABLE);
        v.addElement(DocFlavor.SERVICE_FORMATTED.PRINTABLE);
        String[] types = { "image/gif", "image/jpeg", "image/png", "text/plain; charset=" + DocFlavor.hostEncoding, "text/plain; charset=utf-8",
            "text/plain; charset=utf-16", "text/plain; charset=utf-16be", "text/plain; charset=utf-16le", "text/plain; charset=us-ascii",
            "application/octet-stream", "application/postscript" };
        for(int i = 0; i < types.length - (postScript ? 0 : 1); i++) {
            v.addElement(new DocFlavor.BYTE_ARRAY(types[i]));
            v.addElement(new DocFlavor.INPUT_STREAM(types[i]));
            v.addElement(new DocFlavor.URL(types[i]));
        }
        v.addElement(DocFlavor.CHAR_ARRAY.TEXT_PLAIN);
        v.addElement(DocFlavor.STRING.TEXT_PLAIN);
        v.addElement(DocFlavor.READER.TEXT_PLAIN);
        DocFlavor[] f = new DocFlavor[v.size()];
        v.copyInto(f);
        return f;
    }

    boolean supports(DocFlavor f) {
        if(f == null) throw new NullPointerException("flavor");
        DocFlavor[] all = flavors();
        for(int i = 0; i < all.length; i++) if(all[i].equals(f)) return true;
        // Texts in every character set that there is
        String s = f.getParameter("charset"), c = f.getRepresentationClassName();
        if(s == null || !f.getMediaType().equals("text") || !f.getMediaSubtype().equals("plain")) return false;
        if(!c.equals("[B") && !c.equals("java.io.InputStream") && !c.equals("java.net.URL")) return false;
        try {
            return "a".getBytes(s).length > 0;
        }
        catch(java.io.UnsupportedEncodingException e) {
            return false;
        }
    }

    Class[] categories() {
        Vector v = new Vector();
        v.addElement(Copies.class);
        v.addElement(SheetCollate.class);
        v.addElement(PageRanges.class);
        v.addElement(Media.class);
        v.addElement(MediaPrintableArea.class);
        v.addElement(OrientationRequested.class);
        v.addElement(PrintQuality.class);
        v.addElement(JobName.class);
        v.addElement(RequestingUserName.class);
        v.addElement(Fidelity.class);
        if(!stream) v.addElement(Destination.class);
        Class[] c = new Class[v.size()];
        v.copyInto(c);
        return c;
    }

    boolean supports(Class category) {
        if(category == null) throw new NullPointerException("category");
        if(!Attribute.class.isAssignableFrom(category)) throw new IllegalArgumentException(category + " is not an Attribute");
        Class[] c = categories();
        for(int i = 0; i < c.length; i++) if(c[i] == category) return true;
        return false;
    }

    private MediaPrintableArea area(AttributeSet set) {
        Object m = set == null ? null : set.get(Media.class);
        float[] p = Settings.points(m instanceof MediaSizeName ? (MediaSizeName)m : paper);
        return new MediaPrintableArea(0.25f, 0.25f, p[0] / 72 - 0.5f, p[1] / 72 - 0.5f, MediaPrintableArea.INCH);
    }

    Object standard(Class category) {
        if(!supports(category)) return null;
        if(category == Copies.class) return new Copies(1);
        if(category == SheetCollate.class) return SheetCollate.COLLATED;
        if(category == PageRanges.class) return new PageRanges(1, Integer.MAX_VALUE);
        if(category == Media.class) return paper;
        if(category == MediaPrintableArea.class) return area(null);
        if(category == OrientationRequested.class) return OrientationRequested.PORTRAIT;
        if(category == PrintQuality.class) return PrintQuality.NORMAL;
        if(category == JobName.class) return new JobName("Java Printing", null);
        if(category == RequestingUserName.class) return new RequestingUserName(user(), null);
        if(category == Fidelity.class) return Fidelity.FIDELITY_FALSE;
        return new Destination(new File("out.ps").toURI());
    }

    static String user() {
        String s = System.getProperty("user.name");
        return s == null ? "" : s;
    }

    Object values(Class category, DocFlavor flavor, AttributeSet set) {
        if(flavor != null && !supports(flavor)) throw new IllegalArgumentException(flavor + " is an unsupported flavor");
        if(!supports(category)) return null;
        if(category == Copies.class) return new CopiesSupported(1, MOST_COPIES);
        if(category == SheetCollate.class) return new SheetCollate[] { SheetCollate.UNCOLLATED, SheetCollate.COLLATED };
        if(category == PageRanges.class) return new PageRanges[] { new PageRanges(1, Integer.MAX_VALUE) };
        if(category == Media.class) {
            Vector v = new Vector();
            v.addElement(paper);
            for(int i = 0; i < PAPER.length; i++) if(!PAPER[i].equals(paper)) v.addElement(PAPER[i]);
            MediaSizeName[] m = new MediaSizeName[v.size()];
            v.copyInto(m);
            return m;
        }
        if(category == MediaPrintableArea.class) return new MediaPrintableArea[] { area(set) };
        if(category == OrientationRequested.class) return WAYS.clone();
        if(category == PrintQuality.class) return new PrintQuality[] { PrintQuality.DRAFT, PrintQuality.NORMAL, PrintQuality.HIGH };
        if(category == Fidelity.class) return new Fidelity[] { Fidelity.FIDELITY_FALSE, Fidelity.FIDELITY_TRUE };
        return standard(category);
    }

    boolean supports(Attribute a, DocFlavor flavor, AttributeSet set) {
        if(a == null) throw new NullPointerException("attribute");
        if(flavor != null && !supports(flavor)) throw new IllegalArgumentException(flavor + " is an unsupported flavor");
        if(!supports(a.getCategory())) return false;
        if(a instanceof Copies) return ((Copies)a).getValue() <= MOST_COPIES;
        if(a instanceof Destination) return "file".equals(((Destination)a).getURI().getScheme());
        if(a instanceof OrientationRequested) return !a.equals(OrientationRequested.REVERSE_PORTRAIT);
        if(a instanceof Media) return a instanceof MediaSizeName && javax.print.attribute.standard.MediaSize.getMediaSizeForName((MediaSizeName)a) != null;
        return true;
    }

    AttributeSet unsupported(DocFlavor flavor, AttributeSet set) {
        if(flavor != null && !supports(flavor)) throw new IllegalArgumentException("flavor " + flavor + " is not supported");
        if(set == null) return null;
        HashAttributeSet wrong = new HashAttributeSet();
        Attribute[] a = set.toArray();
        for(int i = 0; i < a.length; i++) if(!supports(a[i], flavor, set)) wrong.add(a[i]);
        return wrong.isEmpty() ? null : wrong;
    }

    /** The page with an area that printers can reach: not less than a quarter of an inch from the edges */
    static PageFormat reach(PageFormat page) {
        PageFormat f = (PageFormat)page.clone();
        Paper p = f.getPaper();
        if(!(p.getWidth() > 36) || !(p.getHeight() > 36)) p = Printers.page(Printers.usualPaper()).getPaper();
        double x = Math.min(Math.max(18, p.getImageableX()), p.getWidth() - 19), y = Math.min(Math.max(18, p.getImageableY()), p.getHeight() - 19);
        double right = Math.min(p.getImageableX() + p.getImageableWidth(), p.getWidth() - 18);
        double bottom = Math.min(p.getImageableY() + p.getImageableHeight(), p.getHeight() - 18);
        if(right <= x) right = p.getWidth() - 18;
        if(bottom <= y) bottom = p.getHeight() - 18;
        p.setImageableArea(x, y, right - x, bottom - y);
        f.setPaper(p);
        return f;
    }
}

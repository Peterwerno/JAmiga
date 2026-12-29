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
import java.net.URI;
import java.util.Vector;
import javax.print.attribute.Attribute;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.ResolutionSyntax;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.Destination;
import javax.print.attribute.standard.DocumentName;
import javax.print.attribute.standard.JobName;
import javax.print.attribute.standard.Media;
import javax.print.attribute.standard.MediaPrintableArea;
import javax.print.attribute.standard.MediaSize;
import javax.print.attribute.standard.MediaSizeName;
import javax.print.attribute.standard.OrientationRequested;
import javax.print.attribute.standard.PageRanges;
import javax.print.attribute.standard.PrintQuality;
import javax.print.attribute.standard.PrinterResolution;
import javax.print.attribute.standard.SheetCollate;

/** What the attributes of a job say about how to print it */
final class Settings {
    int copies = 1;
    /** Page 1 to the last one, then again; otherwise every page several times */
    boolean collate = true;
    /** From, to; null: all */
    private int[][] ranges;
    String name;
    /** The file for the pages, or null: the printer */
    File file;
    /** Not more dots per inch than this */
    int resolution = 360;

    private OrientationRequested orientation;
    private MediaSizeName paper;
    private MediaPrintableArea area;

    /** @param sets the later ones win */
    Settings(AttributeSet[] sets) throws PrintFailure {
        for(int i = 0; i < sets.length; i++) if(sets[i] != null) {
            Attribute[] all = sets[i].toArray();
            for(int k = 0; k < all.length; k++) {
                Attribute a = all[k];
                if(a instanceof Copies) copies = ((Copies)a).getValue();
                else if(a instanceof SheetCollate) collate = a.equals(SheetCollate.COLLATED);
                else if(a instanceof PageRanges) ranges = ((PageRanges)a).getMembers();
                else if(a instanceof JobName) name = ((JobName)a).getValue();
                else if(a instanceof DocumentName && name == null) name = ((DocumentName)a).getValue();
                else if(a instanceof OrientationRequested) orientation = (OrientationRequested)a;
                else if(a instanceof MediaSizeName) paper = (MediaSizeName)a;
                else if(a instanceof MediaPrintableArea) area = (MediaPrintableArea)a;
                else if(a instanceof PrinterResolution) {
                    PrinterResolution r = (PrinterResolution)a;
                    resolution = Math.max(r.getCrossFeedResolution(ResolutionSyntax.DPI), r.getFeedResolution(ResolutionSyntax.DPI));
                }
                else if(a instanceof PrintQuality)
                    resolution = a.equals(PrintQuality.DRAFT) ? 150 : a.equals(PrintQuality.HIGH) ? 720 : 360;
                else if(a instanceof Destination) file = file(((Destination)a).getURI());
            }
        }
        // For tests: everything goes there
        String s = System.getProperty("de.jamiga.print.file");
        if(s != null && file == null) file = new File(s);
        if(name == null) name = "Java Printing";
    }

    private static File file(URI uri) throws PrintFailure {
        if(!"file".equals(uri.getScheme())) throw new PrintFailure("Cannot print to " + uri, uri);
        try {
            return new File(uri);
        }
        catch(IllegalArgumentException e) {
            throw new PrintFailure("Cannot print to " + uri, uri);
        }
    }

    /** @param page the first one is 1 */
    boolean contains(int page) {
        if(ranges == null) return true;
        for(int i = 0; i < ranges.length; i++) if(page >= ranges[i][0] && page <= ranges[i][1]) return true;
        return false;
    }

    /** Nothing is wanted after this page (the first one is 1) */
    boolean isPast(int page) {
        if(ranges == null) return false;
        for(int i = 0; i < ranges.length; i++) if(page <= ranges[i][1]) return false;
        return true;
    }

    /** Width and height of a kind of paper in points */
    static float[] points(MediaSizeName name) {
        MediaSize s = name == null ? null : MediaSize.getMediaSizeForName(name);
        if(s == null) s = MediaSize.ISO.A4;
        float x = s.getX(MediaSize.INCH) * 72, y = s.getY(MediaSize.INCH) * 72;
        return new float[] { x, y };
    }

    /** The page with what the attributes want differently */
    PageFormat page(PageFormat page) {
        if(orientation == null && paper == null && area == null) return page;
        PageFormat f = (PageFormat)page.clone();
        if(paper != null) {
            Paper old = f.getPaper(), p = Printers.page(paper).getPaper();
            if(Math.abs(old.getWidth() - p.getWidth()) > 2 || Math.abs(old.getHeight() - p.getHeight()) > 2) f.setPaper(p);
        }
        if(area != null) {
            Paper p = f.getPaper();
            double inch = 72.0 / 25400;
            p.setImageableArea(area.getX(1) * inch, area.getY(1) * inch, area.getWidth(1) * inch, area.getHeight(1) * inch);
            f.setPaper(p);
        }
        if(orientation != null) f.setOrientation(orientation(orientation));
        return f;
    }

    static int orientation(OrientationRequested o) {
        return OrientationRequested.LANDSCAPE.equals(o) ? PageFormat.LANDSCAPE :
            OrientationRequested.REVERSE_LANDSCAPE.equals(o) ? PageFormat.REVERSE_LANDSCAPE : PageFormat.PORTRAIT;
    }

    static OrientationRequested orientation(int o) {
        return o == PageFormat.LANDSCAPE ? OrientationRequested.LANDSCAPE :
            o == PageFormat.REVERSE_LANDSCAPE ? OrientationRequested.REVERSE_LANDSCAPE : OrientationRequested.PORTRAIT;
    }

    /** A page as attributes: Media, OrientationRequested and MediaPrintableArea */
    static Attribute[] attributes(PageFormat f) {
        Paper p = f.getPaper();
        Vector v = new Vector();
        MediaSizeName m = MediaSize.findMedia((float)(p.getWidth() / 72), (float)(p.getHeight() / 72), MediaSize.INCH);
        if(m != null) v.addElement(m);
        v.addElement(orientation(f.getOrientation()));
        if(p.getImageableWidth() > 0 && p.getImageableHeight() > 0) v.addElement(new MediaPrintableArea(
            (float)Math.max(0, p.getImageableX() / 72), (float)Math.max(0, p.getImageableY() / 72),
            (float)(p.getImageableWidth() / 72), (float)(p.getImageableHeight() / 72), MediaPrintableArea.INCH));
        Attribute[] a = new Attribute[v.size()];
        v.copyInto(a);
        return a;
    }
}

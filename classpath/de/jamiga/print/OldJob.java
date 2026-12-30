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

import java.awt.Dimension;
import java.awt.Frame;
import java.awt.Graphics;
import java.awt.JobAttributes;
import java.awt.PageAttributes;
import java.awt.PrintGraphics;
import java.awt.PrintJob;
import java.awt.geom.AffineTransform;
import java.awt.print.PageFormat;
import java.awt.print.Pageable;
import java.awt.print.Printable;
import java.awt.print.PrinterException;
import java.io.File;
import java.util.Properties;
import java.util.Vector;
import javax.print.PrintService;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.HashPrintRequestAttributeSet;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.Destination;
import javax.print.attribute.standard.JobName;
import javax.print.attribute.standard.PageRanges;
import javax.print.attribute.standard.SheetCollate;

/**
 * Printing as in Java 1.1 (Toolkit.getPrintJob()): the program draws one page
 * after the other, and end() prints them. Public for the toolkit only, which
 * finds it by name.
 */
public final class OldJob extends PrintJob {
    private static final int DPI = 72;
    /** Curves and thin lines are kept in tenths of points */
    private static final int FINE = 10;

    private final PrintService service;
    private final HashPrintRequestAttributeSet attributes;
    private final PageFormat format;
    private final boolean lastFirst;
    /** Of Recordings */
    private final Vector pages = new Vector();
    private boolean ended;

    private OldJob(PrintService service, HashPrintRequestAttributeSet attributes, PageFormat format, boolean lastFirst) {
        this.service = service;
        this.attributes = attributes;
        this.format = format;
        this.lastFirst = lastFirst;
    }

    /** @return null: the user does not want to print */
    public static PrintJob get(Frame frame, String title, Properties p) {
        if(frame == null) throw new NullPointerException("frame must not be null");
        HashPrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        String copies = null, file = null, way = null, order = null;
        if(p != null) {
            copies = p.getProperty("awt.print.numCopies");
            way = p.getProperty("awt.print.orientation");
            order = p.getProperty("awt.print.pageOrder");
            if("file".equalsIgnoreCase(p.getProperty("awt.print.destination"))) file = p.getProperty("awt.print.fileName");
        }
        if(copies != null) try {
            a.add(new Copies(Integer.parseInt(copies.trim())));
        }
        catch(IllegalArgumentException e) {
        }
        if(file != null) a.add(new Destination(new File(file).toURI()));
        OldJob job = ask(title, a, "landscape".equalsIgnoreCase(way), "last".equalsIgnoreCase(order), true);
        // What the user has chosen
        if(job != null && p != null) {
            Copies c = (Copies)a.get(Copies.class);
            Destination d = (Destination)a.get(Destination.class);
            p.setProperty("awt.print.numCopies", "" + (c == null ? 1 : c.getValue()));
            p.setProperty("awt.print.destination", d == null ? "printer" : "file");
            if(d != null) p.setProperty("awt.print.fileName", d.getURI().getPath());
        }
        return job;
    }

    /** @return null: the user does not want to print */
    public static PrintJob get(Frame frame, String title, JobAttributes j, PageAttributes p) {
        if(frame == null && (j == null || j.getDialog() == JobAttributes.DialogType.NATIVE || j.getDialog() == JobAttributes.DialogType.COMMON))
            throw new NullPointerException("frame must not be null");
        HashPrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        boolean ask = true;
        if(j != null) {
            a.add(new Copies(j.getCopies()));
            a.add(j.getMultipleDocumentHandling() == JobAttributes.MultipleDocumentHandlingType.SEPARATE_DOCUMENTS_COLLATED_COPIES
                ? SheetCollate.COLLATED : SheetCollate.UNCOLLATED);
            if(j.getDestination() == JobAttributes.DestinationType.FILE)
                a.add(new Destination(new File(j.getFileName() == null ? "out.ps" : j.getFileName()).toURI()));
            if(j.getDefaultSelection() == JobAttributes.DefaultSelectionType.RANGE) a.add(new PageRanges(j.getPageRanges()));
            ask = j.getDialog() != JobAttributes.DialogType.NONE;
        }
        OldJob job = ask(title, a, p != null && p.getOrientationRequested() == PageAttributes.OrientationRequestedType.LANDSCAPE, false, ask);
        if(job != null && j != null) {
            Copies c = (Copies)a.get(Copies.class);
            if(c != null) j.setCopies(c.getValue());
            Destination d = (Destination)a.get(Destination.class);
            j.setDestination(d == null ? JobAttributes.DestinationType.PRINTER : JobAttributes.DestinationType.FILE);
            if(d != null) j.setFileName(new File(d.getURI()).getPath());
        }
        return job;
    }

    private static OldJob ask(String title, HashPrintRequestAttributeSet a, boolean landscape, boolean lastFirst, boolean dialog) {
        AmigaPrinterJob j = new AmigaPrinterJob();
        if(title != null) a.add(new JobName(title, null));
        if(dialog && !j.printDialog(a)) return null;
        PageFormat f = j.defaultPage();
        if(landscape) f.setOrientation(PageFormat.LANDSCAPE);
        // Programs keep a margin of their own: the origin is the corner of the paper
        java.awt.print.Paper p = f.getPaper();
        p.setImageableArea(0, 0, p.getWidth(), p.getHeight());
        f.setPaper(p);
        return new OldJob(j.getPrintService(), a, f, lastFirst);
    }

    private static final class Page extends PageGraphics implements PrintGraphics {
        private final PrintJob job;

        Page(Recording list, PrintJob job) {
            super(list, AffineTransform.getScaleInstance(FINE, FINE), null, null);
            this.job = job;
        }

        public PrintJob getPrintJob() {
            return job;
        }
    }

    public synchronized Graphics getGraphics() {
        if(ended) return null;
        Recording list = new Recording(4000000);
        pages.addElement(list);
        return new Page(list, this);
    }

    public Dimension getPageDimension() {
        return new Dimension((int)format.getWidth(), (int)format.getHeight());
    }

    public int getPageResolution() {
        return DPI;
    }

    public boolean lastPageFirst() {
        return lastFirst;
    }

    public synchronized void end() {
        if(ended) return;
        ended = true;
        if(pages.isEmpty()) return;
        try {
            Settings s = new Settings(new AttributeSet[] { attributes });
            Printable p = new Printable() {
                public int print(Graphics g, PageFormat f, int page) {
                    if(page >= pages.size()) return NO_SUCH_PAGE;
                    PageGraphics to = (PageGraphics)g;
                    AffineTransform t = to.toPaper();
                    t.scale(1.0 / FINE, 1.0 / FINE);
                    ((Recording)pages.elementAt(page)).play(to.out, t);
                    return PAGE_EXISTS;
                }
            };
            new Spooler(null).print(new Documents.Pages(p, format, pages.size()), s,
                service instanceof AmigaPrinter ? ((AmigaPrinter)service).printer : null);
        }
        catch(PrinterException e) {
            // There is no way to tell the program
            System.err.println(e);
        }
        finally {
            pages.removeAllElements();
        }
    }
}

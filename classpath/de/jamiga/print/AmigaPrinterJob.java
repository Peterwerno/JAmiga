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

import java.awt.GraphicsEnvironment;
import java.awt.HeadlessException;
import java.awt.print.PageFormat;
import java.awt.print.Pageable;
import java.awt.print.Printable;
import java.awt.print.PrinterException;
import java.awt.print.PrinterJob;
import java.io.IOException;
import java.awt.print.PrinterIOException;
import javax.print.DocFlavor;
import javax.print.PrintException;
import javax.print.PrintService;
import javax.print.PrintServiceLookup;
import javax.print.SimpleDoc;
import javax.print.attribute.Attribute;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.HashPrintRequestAttributeSet;
import javax.print.attribute.PrintRequestAttributeSet;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.JobName;
import javax.print.attribute.standard.Media;
import javax.print.attribute.standard.MediaSizeName;
import javax.print.attribute.standard.PageRanges;

/** Prints pages that a program draws. Public for PrinterJob only. */
public final class AmigaPrinterJob extends PrinterJob {
    private Pageable pages;
    private PrintService service;
    private int copies = 1;
    private String name = "Java Printing";
    /** What the user has chosen in the dialog, as far as there is no method for it */
    private Attribute[] chosen = new Attribute[0];
    private Spooler spooler;
    private boolean cancelled;

    private MediaSizeName paper() {
        PrintService s = getPrintService();
        Object m = s == null ? null : s.getDefaultAttributeValue(Media.class);
        return m instanceof MediaSizeName ? (MediaSizeName)m : Printers.usualPaper();
    }

    public PrintService getPrintService() {
        if(service == null) service = PrintServiceLookup.lookupDefaultPrintService();
        return service;
    }

    public void setPrintService(PrintService s) throws PrinterException {
        if(s == null) throw new PrinterException("Service cannot be null");
        if(!s.isDocFlavorSupported(DocFlavor.SERVICE_FORMATTED.PAGEABLE)) throw new PrinterException("Not a 2D print service: " + s);
        service = s;
    }

    public void setPrintable(Printable p) {
        setPrintable(p, defaultPage());
    }

    public void setPrintable(Printable p, PageFormat f) {
        pages = p == null ? null : new Documents.Pages(p, f == null ? defaultPage() : f, Pageable.UNKNOWN_NUMBER_OF_PAGES);
    }

    public void setPageable(Pageable p) {
        if(p == null) throw new NullPointerException("pageable");
        pages = p;
    }

    public PageFormat defaultPage() {
        return Printers.page(paper());
    }

    public PageFormat defaultPage(PageFormat page) {
        PageFormat f = (PageFormat)page.clone();
        f.setPaper(Printers.page(paper()).getPaper());
        return f;
    }

    public PageFormat validatePage(PageFormat page) {
        return Abilities.reach(page);
    }

    private static void check() throws HeadlessException {
        if(GraphicsEnvironment.isHeadless()) throw new HeadlessException();
    }

    public PageFormat pageDialog(PageFormat page) throws HeadlessException {
        check();
        PageFormat f = new PageDialog(page).ask();
        return f == null ? page : f;
    }

    /** @return null: cancelled */
    public PageFormat pageDialog(PrintRequestAttributeSet attributes) throws HeadlessException {
        check();
        PageFormat f;
        try {
            f = new Settings(new AttributeSet[] { attributes }).page(defaultPage());
        }
        catch(PrintFailure e) {
            f = defaultPage();
        }
        f = new PageDialog(f).ask();
        if(f != null) {
            Attribute[] a = Settings.attributes(f);
            for(int i = 0; i < a.length; i++) attributes.add(a[i]);
        }
        return f;
    }

    public boolean printDialog() throws HeadlessException {
        HashPrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        for(int i = 0; i < chosen.length; i++) a.add(chosen[i]);
        a.add(new Copies(copies));
        // The user sees how many pages there are
        int n = pages == null ? Pageable.UNKNOWN_NUMBER_OF_PAGES : pages.getNumberOfPages();
        if(n > 0 && !a.containsKey(PageRanges.class)) a.add(new PageRanges(1, n));
        if(!printDialog(a)) return false;
        copies = ((Copies)a.get(Copies.class)).getValue();
        a.remove(Copies.class);
        chosen = a.toArray();
        return true;
    }

    public boolean printDialog(PrintRequestAttributeSet attributes) throws HeadlessException {
        if(attributes == null) throw new NullPointerException("attributes");
        check();
        PrintService[] all = lookupPrintServices();
        PrintService s = getPrintService();
        int first = 0;
        while(first < all.length && !all[first].equals(s)) first++;
        if(first == all.length) {
            first = 0;
            if(s != null) {
                PrintService[] more = new PrintService[all.length + 1];
                System.arraycopy(all, 0, more, 1, all.length);
                more[0] = s;
                all = more;
            }
        }
        if(!attributes.containsKey(Copies.class)) attributes.add(new Copies(copies));
        PrintDialog d = new PrintDialog(all, first, attributes);
        s = d.ask(-1, -1);
        if(s != null) service = s;
        return d.isAccepted();
    }

    public void print() throws PrinterException {
        print(null);
    }

    public void print(PrintRequestAttributeSet attributes) throws PrinterException {
        HashPrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        if(attributes == null) for(int i = 0; i < chosen.length; i++) a.add(chosen[i]);
        else a.addAll(attributes);
        if(!a.containsKey(Copies.class)) a.add(new Copies(copies));
        if(!a.containsKey(JobName.class)) a.add(new JobName(name, null));
        if(pages == null) throw new PrinterException("No page to print");
        Settings s = new Settings(new AttributeSet[] { a });
        PrintService to = getPrintService();
        Pageable what = pages;
        if(attributes != null && what instanceof Documents.Pages)
            what = new Documents.Pages(what.getPrintable(0), s.page(what.getPageFormat(0)), what.getNumberOfPages());
        Spooler sp;
        synchronized(this) {
            cancelled = false;
            sp = spooler = new Spooler(this);
        }
        try {
            if(to instanceof FileService) {
                FileService f = (FileService)to;
                sp.print(what, s, new Target.ToFile(Spooler.file(f.getOutputStream(), s.name, f.isPdf())));
            }
            else if(to == null || to instanceof AmigaPrinter || s.file != null)
                sp.print(what, s, to instanceof AmigaPrinter ? ((AmigaPrinter)to).printer : null);
            else to.createPrintJob().print(new SimpleDoc(what, DocFlavor.SERVICE_FORMATTED.PAGEABLE, null), a);
        }
        catch(IOException e) {
            throw new PrinterIOException(e);
        }
        catch(PrintException e) {
            if(e.getCause() instanceof PrinterException) throw (PrinterException)e.getCause();
            throw (PrinterException)new PrinterException(e.getMessage()).initCause(e);
        }
        finally {
            synchronized(this) {
                spooler = null;
            }
        }
    }

    public void setCopies(int copies) {
        this.copies = copies;
    }

    public int getCopies() {
        return copies;
    }

    public String getUserName() {
        return Abilities.user();
    }

    public void setJobName(String name) {
        if(name == null) throw new NullPointerException();
        this.name = name;
    }

    public String getJobName() {
        return name;
    }

    public synchronized void cancel() {
        if(spooler != null) {
            cancelled = true;
            spooler.cancel();
        }
    }

    public synchronized boolean isCancelled() {
        return cancelled && spooler != null;
    }
}

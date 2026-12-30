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

import java.awt.Graphics;
import java.awt.geom.AffineTransform;
import java.awt.geom.Rectangle2D;
import java.awt.print.PageFormat;
import java.awt.print.Pageable;
import java.awt.print.Printable;
import java.awt.print.PrinterAbortException;
import java.awt.print.PrinterException;
import java.awt.print.PrinterIOException;
import java.awt.print.PrinterJob;
import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;

/** Prints all pages of a document. It is done when print() returns. */
final class Spooler {
    private final PrinterJob job;
    private Target target;
    private volatile boolean cancelled;

    /** @param job what the graphics of the pages tell, or null */
    Spooler(PrinterJob job) {
        this.job = job;
    }

    /** From any thread */
    synchronized void cancel() {
        cancelled = true;
        if(target != null) target.abort();
    }

    boolean isCancelled() {
        return cancelled;
    }

    private void check() throws PrinterException {
        if(cancelled) throw new PrinterAbortException("Printing was cancelled");
    }

    private synchronized void set(Target t) {
        target = t;
    }

    static PageFile file(OutputStream out, String name, boolean pdf) throws IOException {
        return pdf ? (PageFile)new PdfFile(out, name) : new PostScriptFile(out, name);
    }

    /** Prints on a printer, or to the file that the settings name */
    void print(Pageable pages, Settings settings, Printers printer) throws PrinterException {
        if(settings.file != null) {
            File f = settings.file;
            try {
                OutputStream out = new BufferedOutputStream(new FileOutputStream(f), 8192);
                boolean done = false;
                try {
                    print(pages, settings, new Target.ToFile(file(out, settings.name, f.getName().toLowerCase(java.util.Locale.ENGLISH).endsWith(".pdf"))));
                    done = true;
                }
                finally {
                    try {
                        out.close();
                    }
                    finally {
                        // (half a file is of no use)
                        if(!done) f.delete();
                    }
                }
            }
            catch(IOException e) {
                throw new PrinterIOException(e);
            }
            return;
        }
        if(printer == null) throw new PrinterException("No print service found.");
        check();
        print(pages, settings, printer.isPostScript()
            ? (Target)new Target.ToPostScript(new Device(printer), settings.name)
            : new Target.ToPrinter(new Device(printer.unit), settings.resolution));
    }

    void print(Pageable pages, Settings settings, Target to) throws PrinterException {
        try {
            set(to);
            for(int copy = 0; copy < (settings.collate ? settings.copies : 1); copy++) {
                int n = pages.getNumberOfPages();
                for(int i = 0; (n == Pageable.UNKNOWN_NUMBER_OF_PAGES || i < n) && !settings.isPast(i + 1); i++) {
                    boolean there = true;
                    // (isPast() ends it after the last page that is wanted)
                    if(!settings.contains(i + 1)) continue;
                    Page p = new Page(pages, i);
                    // As with the JDK a program is asked for each page before it is drawn.
                    // Some (jEdit) count on it: the first call may belong to the page before
                    if(!p.draw(Output.NOTHING, new AffineTransform())) break;
                    for(int k = 0; k < (settings.collate ? 1 : settings.copies) && there; k++) {
                        check();
                        there = to.page(p, p.format);
                    }
                    if(!there) break;
                }
            }
            check();
            to.finish();
        }
        catch(Device.DeviceError e) {
            throw e.error;
        }
        catch(IOException e) {
            throw new PrinterIOException(e);
        }
        finally {
            set(null);
            to.close();
        }
    }

    private final class Page implements Target.Drawing {
        private final Printable printable;
        final PageFormat format;
        private final int number;

        Page(Pageable pages, int number) {
            format = pages.getPageFormat(number);
            printable = pages.getPrintable(number);
            this.number = number;
        }

        public boolean draw(Output out, AffineTransform base) throws PrinterException {
            check();
            AffineTransform t = new AffineTransform(base);
            t.concatenate(new AffineTransform(format.getMatrix()));
            Graphics g = new PageGraphics(out, t, new Rectangle2D.Double(format.getImageableX(), format.getImageableY(),
                format.getImageableWidth(), format.getImageableHeight()), job);
            try {
                return printable.print(g, (PageFormat)format.clone(), number) == Printable.PAGE_EXISTS;
            }
            finally {
                g.dispose();
            }
        }
    }
}

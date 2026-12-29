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
import java.awt.print.PrinterAbortException;
import java.awt.print.PrinterException;
import java.io.BufferedOutputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.Vector;
import javax.print.CancelablePrintJob;
import javax.print.Doc;
import javax.print.DocFlavor;
import javax.print.FlavorException;
import javax.print.PrintException;
import javax.print.PrintService;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.AttributeSetUtilities;
import javax.print.attribute.HashPrintJobAttributeSet;
import javax.print.attribute.PrintJobAttributeSet;
import javax.print.attribute.PrintRequestAttributeSet;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.Fidelity;
import javax.print.attribute.standard.JobName;
import javax.print.attribute.standard.Media;
import javax.print.attribute.standard.MediaSizeName;
import javax.print.event.PrintJobAttributeListener;
import javax.print.event.PrintJobEvent;
import javax.print.event.PrintJobListener;

/** Prints one document of javax.print. All is done when print() returns. */
final class Job implements CancelablePrintJob {
    private final PrintService service;
    private final Spooler spooler;
    private final Vector listeners = new Vector();
    private boolean used;
    private PrintJobAttributeSet attributes = new HashPrintJobAttributeSet();
    /** While text or finished PostScript goes to it */
    private Device device;

    Job(PrintService service, java.awt.print.PrinterJob job) {
        this.service = service;
        spooler = new Spooler(job);
    }

    public PrintService getPrintService() {
        return service;
    }

    public synchronized PrintJobAttributeSet getAttributes() {
        return AttributeSetUtilities.unmodifiableView(attributes);
    }

    public void addPrintJobListener(PrintJobListener l) {
        if(l != null) listeners.addElement(l);
    }

    public void removePrintJobListener(PrintJobListener l) {
        listeners.removeElement(l);
    }

    // (the attributes do not change while it prints)

    public void addPrintJobAttributeListener(PrintJobAttributeListener listener, PrintJobAttributeSet attributes) {
    }

    public void removePrintJobAttributeListener(PrintJobAttributeListener listener) {
    }

    private void tell(int what) {
        PrintJobEvent e = new PrintJobEvent(this, what);
        Vector v = (Vector)listeners.clone();
        for(int i = 0; i < v.size(); i++) {
            PrintJobListener l = (PrintJobListener)v.elementAt(i);
            switch(what) {
                case PrintJobEvent.DATA_TRANSFER_COMPLETE:
                    l.printDataTransferCompleted(e);
                    break;
                case PrintJobEvent.JOB_COMPLETE:
                    l.printJobCompleted(e);
                    break;
                case PrintJobEvent.JOB_CANCELED:
                    l.printJobCanceled(e);
                    break;
                case PrintJobEvent.JOB_FAILED:
                    l.printJobFailed(e);
                    break;
                default:
                    l.printJobNoMoreEvents(e);
            }
        }
    }

    public void cancel() throws PrintException {
        synchronized(this) {
            if(!used) throw new PrintException("Job is not yet submitted.");
            if(device != null) device.abort();
        }
        spooler.cancel();
    }

    /** A PrintException that tells the flavor */
    private static final class WrongFlavor extends PrintException implements FlavorException {
        private final DocFlavor flavor;

        WrongFlavor(DocFlavor flavor) {
            super("invalid flavor");
            this.flavor = flavor;
        }

        public DocFlavor[] getUnsupportedFlavors() {
            return new DocFlavor[] { flavor };
        }
    }

    public void print(Doc doc, PrintRequestAttributeSet request) throws PrintException {
        synchronized(this) {
            if(used) throw new PrintException("already printing");
            used = true;
        }
        int end = PrintJobEvent.JOB_FAILED;
        try {
            if(!service.isDocFlavorSupported(doc.getDocFlavor())) throw new WrongFlavor(doc.getDocFlavor());
            if(request != null && request.containsValue(Fidelity.FIDELITY_TRUE) && service.getUnsupportedAttributes(doc.getDocFlavor(), request) != null)
                throw new PrintException("Unsupported attributes");
            Settings s = new Settings(new AttributeSet[] { doc.getAttributes(), request });
            synchronized(this) {
                attributes.add(new JobName(s.name, null));
                attributes.add(new Copies(s.copies));
            }
            print(doc, s);
            tell(PrintJobEvent.DATA_TRANSFER_COMPLETE);
            end = PrintJobEvent.JOB_COMPLETE;
        }
        catch(PrintFailure e) {
            throw new PrintFailure.Wrong(e);
        }
        catch(PrinterAbortException e) {
            end = PrintJobEvent.JOB_CANCELED;
            throw new PrintException(e);
        }
        catch(PrinterException e) {
            throw new PrintException(e);
        }
        catch(IOException e) {
            throw new PrintException(e);
        }
        finally {
            tell(end);
            if(end != PrintJobEvent.JOB_COMPLETE) tell(PrintJobEvent.NO_MORE_EVENTS);
        }
    }

    private synchronized void set(Device d) {
        device = d;
    }

    private void print(Doc doc, Settings s) throws PrinterException, IOException {
        Printers p = service instanceof AmigaPrinter ? ((AmigaPrinter)service).printer : null;
        Object paper = service.getDefaultAttributeValue(Media.class);
        PageFormat usual = Printers.page(paper instanceof MediaSizeName ? (MediaSizeName)paper : Printers.usualPaper());
        Documents d = new Documents(doc, s, usual);
        if(p == null) {
            FileService f = (FileService)service;
            spooler.print(d.pages, s, new Target.ToFile(Spooler.file(f.getOutputStream(), s.name, f.isPdf())));
        }
        else if(d.postScript != null) {
            if(s.file != null) {
                OutputStream out = new BufferedOutputStream(new FileOutputStream(s.file));
                try {
                    out.write(d.postScript);
                }
                finally {
                    out.close();
                }
            }
            else if(!p.isPostScript()) throw new PrinterException("This printer does not understand PostScript");
            else send(p, d.postScript, s.copies, true);
        }
        // Printers have a font of their own for texts
        else if(d.text != null && s.file == null && !p.isPostScript()) {
            String t = d.text;
            if(!t.endsWith("\f")) t += t.endsWith("\n") ? "\f" : "\n\f";
            send(p, t.getBytes("ISO-8859-1"), s.copies, false);
        }
        else spooler.print(d.pages, s, p);
    }

    private void send(Printers p, byte[] data, int copies, boolean raw) throws PrinterException {
        Device d = raw && p.isPostScript() ? new Device(p) : new Device(p.unit);
        try {
            set(d);
            byte[] b = new byte[Math.min(4096, data.length)];
            for(int i = 0; i < copies; i++)
                for(int at = 0; at < data.length; at += b.length) {
                    if(spooler.isCancelled()) throw new PrinterAbortException("Printing was cancelled");
                    int n = Math.min(b.length, data.length - at);
                    System.arraycopy(data, at, b, 0, n);
                    d.write(b, n, raw);
                }
        }
        finally {
            set(null);
            d.close();
        }
    }
}

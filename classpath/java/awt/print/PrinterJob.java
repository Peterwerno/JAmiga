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

package java.awt.print;

import java.awt.HeadlessException;
import javax.print.DocFlavor;
import javax.print.PrintService;
import javax.print.PrintServiceLookup;
import javax.print.StreamPrintServiceFactory;
import javax.print.attribute.PrintRequestAttributeSet;

/** Prints pages that a program draws */
public abstract class PrinterJob {
    public PrinterJob() {
    }

    public static PrinterJob getPrinterJob() {
        SecurityManager s = System.getSecurityManager();
        if(s != null) s.checkPrintJobAccess();
        String name = System.getProperty("java.awt.printerjob", "de.jamiga.print.AmigaPrinterJob");
        try {
            return (PrinterJob)Class.forName(name).newInstance();
        }
        catch(Exception e) {
            throw new Error("PrinterJob: " + e);
        }
    }

    /** The printers that can print a Pageable */
    public static PrintService[] lookupPrintServices() {
        return PrintServiceLookup.lookupPrintServices(DocFlavor.SERVICE_FORMATTED.PAGEABLE, null);
    }

    public static StreamPrintServiceFactory[] lookupStreamPrintServices(String mimeType) {
        return StreamPrintServiceFactory.lookupStreamPrintServiceFactories(DocFlavor.SERVICE_FORMATTED.PAGEABLE, mimeType);
    }

    public PrintService getPrintService() {
        return null;
    }

    public void setPrintService(PrintService service) throws PrinterException {
        throw new PrinterException("Setting a service is not supported on this class");
    }

    public abstract void setPrintable(Printable painter);

    public abstract void setPrintable(Printable painter, PageFormat format);

    public abstract void setPageable(Pageable document) throws NullPointerException;

    public abstract boolean printDialog() throws HeadlessException;

    public boolean printDialog(PrintRequestAttributeSet attributes) throws HeadlessException {
        if(attributes == null) throw new NullPointerException("attributes");
        return printDialog();
    }

    public abstract PageFormat pageDialog(PageFormat page) throws HeadlessException;

    public PageFormat pageDialog(PrintRequestAttributeSet attributes) throws HeadlessException {
        if(attributes == null) throw new NullPointerException("attributes");
        return pageDialog(defaultPage());
    }

    public abstract PageFormat defaultPage(PageFormat page);

    public PageFormat defaultPage() {
        return defaultPage(new PageFormat());
    }

    public abstract PageFormat validatePage(PageFormat page);

    public abstract void print() throws PrinterException;

    public void print(PrintRequestAttributeSet attributes) throws PrinterException {
        print();
    }

    public abstract void setCopies(int copies);

    public abstract int getCopies();

    public abstract String getUserName();

    public abstract void setJobName(String jobName);

    public abstract String getJobName();

    public abstract void cancel();

    public abstract boolean isCancelled();
}

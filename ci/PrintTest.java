import java.awt.*;
import java.awt.font.*;
import java.awt.geom.*;
import java.awt.print.*;
import java.io.*;
import java.util.*;
import javax.print.*;
import javax.print.attribute.*;
import javax.print.attribute.standard.*;
import javax.print.event.*;

/**
 * Tests printing without a printer. Prints the same as the JDK, up to the
 * line "OWN": what follows is only for JAmiga.
 * PrintTest compare: compares with PrintTest.txt (from the JDK) next to it.
 */
public class PrintTest {
    static PrintWriter out;
    static int failed;

    static void p(String s) {
        out.println(s);
    }

    /** With a few digits: float and double are not computed alike everywhere */
    static String n(double d) {
        long l = Math.round(d * 100);
        return l / 100 + "." + Math.abs(l % 100) / 10 + Math.abs(l % 10);
    }

    static void format(String s, PageFormat f) {
        StringBuffer b = new StringBuffer(s + ": " + f.getOrientation() + " " + n(f.getWidth()) + "x" + n(f.getHeight()) + " " + n(f.getImageableX()) + "," + n(f.getImageableY())
            + " " + n(f.getImageableWidth()) + "x" + n(f.getImageableHeight()) + " [");
        double[] m = f.getMatrix();
        for(int i = 0; i < m.length; i++) b.append(n(m[i])).append(i == m.length - 1 ? "]" : " ");
        p(b.toString());
    }

    static void pageFormats() {
        PageFormat f = new PageFormat();
        format("new", f);
        Paper q = f.getPaper();
        q.setSize(595, 842);
        q.setImageableArea(30, 40, 500, 700);
        format("paper is a copy", f);
        f.setPaper(q);
        q.setSize(1, 1);
        for(int i = 0; i < 3; i++) {
            f.setOrientation(i);
            format("way " + i, f);
        }
        PageFormat c = (PageFormat)f.clone();
        c.setOrientation(PageFormat.PORTRAIT);
        q = c.getPaper();
        q.setSize(100, 200);
        c.setPaper(q);
        format("clone", c);
        format("original", f);
        try {
            f.setOrientation(3);
            p("wrong");
        }
        catch(IllegalArgumentException e) {
            p("no way 3");
        }
        Book b = new Book();
        b.append(new Page(1), f);
        b.append(new Page(2), c, 3);
        p("book " + b.getNumberOfPages());
        try {
            b.getPageFormat(4);
            p("wrong");
        }
        catch(IndexOutOfBoundsException e) {
            p("book has no page 4");
        }
    }

    static class Page implements Printable {
        int pages;
        int calls;
        String seen = "";

        Page(int pages) {
            this.pages = pages;
        }

        public int print(Graphics g, PageFormat f, int page) throws PrinterException {
            if(page >= pages) return NO_SUCH_PAGE;
            // (it may be asked more than once for a page)
            if(!seen.endsWith(page + ";")) seen += page + ";";
            calls++;
            g.setFont(new Font("SansSerif", Font.PLAIN, 12));
            g.drawString("Page " + (page + 1), (int)f.getImageableX() + 10, (int)f.getImageableY() + 20);
            g.drawRect((int)f.getImageableX(), (int)f.getImageableY(), 100, 50);
            return PAGE_EXISTS;
        }
    }

    static void attributes() {
        PrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        a.add(new Copies(2));
        a.add(MediaSizeName.ISO_A4);
        a.add(OrientationRequested.LANDSCAPE);
        a.add(new PageRanges("1-3,7"));
        a.add(new JobName("Test", null));
        a.add(Sides.DUPLEX);
        Attribute[] all = a.toArray();
        String[] s = new String[all.length];
        for(int i = 0; i < s.length; i++) s[i] = all[i].getName() + "=" + all[i] + " " + all[i].getCategory().getName();
        Arrays.sort(s);
        for(int i = 0; i < s.length; i++) p(s[i]);
        PageRanges r = (PageRanges)a.get(PageRanges.class);
        p(r.contains(2) + " " + r.contains(5) + " " + r.next(3) + " " + r.next(7));
        MediaSize m = MediaSize.getMediaSizeForName(MediaSizeName.ISO_A4);
        p(m.toString(MediaSize.MM, "mm") + " " + MediaSize.findMedia(8.5f, 11, MediaSize.INCH) + " " + MediaSize.findMedia(210, 297, MediaSize.MM));
        MediaPrintableArea p = new MediaPrintableArea(10, 20, 100, 200, MediaPrintableArea.MM);
        p(p.toString(MediaPrintableArea.MM, "mm") + " " + n(p.getX(MediaPrintableArea.INCH)));
        PrinterResolution d = new PrinterResolution(300, 600, ResolutionSyntax.DPI);
        p(d.toString(ResolutionSyntax.DPI, "dpi"));
        try {
            new Copies(0);
            p("wrong");
        }
        catch(IllegalArgumentException e) {
            p("no copies: exception");
        }
    }

    static void flavors() {
        DocFlavor f = new DocFlavor.INPUT_STREAM("Text/Plain; charset=UTF-8");
        p(f + " | " + f.getMediaType() + " " + f.getMediaSubtype() + " " + f.getParameter("Charset"));
        p("" + f.equals(DocFlavor.INPUT_STREAM.TEXT_PLAIN_UTF_8) + (f.hashCode() == DocFlavor.INPUT_STREAM.TEXT_PLAIN_UTF_8.hashCode()));
        p("" + DocFlavor.SERVICE_FORMATTED.PRINTABLE);
        p("" + DocFlavor.STRING.TEXT_PLAIN);
        p("" + DocFlavor.BYTE_ARRAY.PNG.equals(DocFlavor.INPUT_STREAM.PNG));
        try {
            Doc d = new SimpleDoc("abc", DocFlavor.STRING.TEXT_PLAIN, null);
            p("" + (d.getReaderForText().read() == 'a') + d.getStreamForBytes() + d.getAttributes());
            d = new SimpleDoc(new Page(1), DocFlavor.SERVICE_FORMATTED.PRINTABLE, null);
            p(d.getPrintData().getClass().getName());
        }
        catch(IOException e) {
            p("" + e);
        }
        try {
            new SimpleDoc("abc", DocFlavor.BYTE_ARRAY.PNG, null);
            p("wrong");
        }
        catch(IllegalArgumentException e) {
            p("a String is no byte[]");
        }
    }

    static StreamPrintService stream(OutputStream to, String type) {
        StreamPrintServiceFactory[] f = StreamPrintServiceFactory.lookupStreamPrintServiceFactories(DocFlavor.SERVICE_FORMATTED.PRINTABLE, type);
        return f.length == 0 ? null : f[0].getPrintService(to);
    }

    static int count(ByteArrayOutputStream b, String what) throws IOException {
        String s = b.toString("ISO-8859-1");
        int n = 0;
        for(int at = 0; (at = s.indexOf(what, at)) >= 0; at++) n++;
        return n;
    }

    static class Listener extends PrintJobAdapter {
        String s = "";

        public void printDataTransferCompleted(PrintJobEvent e) {
            s += " transferred";
        }

        public void printJobCompleted(PrintJobEvent e) {
            s += " completed";
        }

        public void printJobFailed(PrintJobEvent e) {
            s += " failed";
        }

        public void printJobCanceled(PrintJobEvent e) {
            s += " cancelled";
        }
    }

    static void streams() throws Exception {
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        StreamPrintService s = stream(b, "application/postscript");
        p(s.getName() + " " + s.getOutputFormat() + " " + (s.getOutputStream() == b) + s.isDisposed());
        p("" + s.isDocFlavorSupported(DocFlavor.SERVICE_FORMATTED.PAGEABLE) + s.isDocFlavorSupported(DocFlavor.BYTE_ARRAY.PNG)
            + s.isAttributeCategorySupported(Copies.class) + s.isAttributeCategorySupported(PageRanges.class) + s.isAttributeCategorySupported(Finishings.class));
        p("" + s.getDefaultAttributeValue(Copies.class) + " " + s.getDefaultAttributeValue(OrientationRequested.class));
        DocPrintJob j = s.createPrintJob();
        p("" + (j.getPrintService() == s) + (j instanceof CancelablePrintJob));
        Page g = new Page(3);
        j.print(new SimpleDoc(g, DocFlavor.SERVICE_FORMATTED.PRINTABLE, null), null);
        p(g.seen + " " + (b.size() > 100) + " " + b.toString("ISO-8859-1").startsWith("%!PS-Adobe-3.0"));
        try {
            j.print(new SimpleDoc(g, DocFlavor.SERVICE_FORMATTED.PRINTABLE, null), null);
            p("wrong");
        }
        catch(PrintException e) {
            p("a job prints once");
        }
        // Through a PrinterJob
        b = new ByteArrayOutputStream();
        PrinterJob job = PrinterJob.getPrinterJob();
        job.setPrintService(stream(b, "application/postscript"));
        p(job.getCopies() + " " + job.getJobName() + " " + job.isCancelled());
        final PageFormat[] seen = new PageFormat[2];
        Book book = new Book();
        PageFormat f = new PageFormat();
        f.setOrientation(PageFormat.LANDSCAPE);
        for(int i = 0; i < 2; i++) book.append(new Printable() {
            public int print(Graphics g, PageFormat f, int page) {
                seen[page] = f;
                Graphics2D g2 = (Graphics2D)g;
                AffineTransform t = g2.getTransform();
                g2.translate(10, 10);
                g2.setTransform(t);
                Rectangle r = g2.getClipBounds();
                // (the JDK rounds in another way)
                if(Math.abs(r.x - 72) > 1 || Math.abs(r.y - 72) > 1 || Math.abs(r.width - f.getImageableWidth()) > 1
                    || Math.abs(r.height - f.getImageableHeight()) > 1) p("clip " + r);
                g.drawLine(100, 100, 200, 200);
                return PAGE_EXISTS;
            }
        }, i == 0 ? new PageFormat() : f);
        job.setPageable(book);
        job.print();
        format("printed", seen[0]);
        format("printed", seen[1]);
        // An exception of the program
        job = PrinterJob.getPrinterJob();
        job.setPrintService(stream(new ByteArrayOutputStream(), "application/postscript"));
        job.setPrintable(new Printable() {
            public int print(Graphics g, PageFormat f, int page) throws PrinterException {
                throw new PrinterException("stop");
            }
        });
        try {
            job.print();
            p("wrong");
        }
        catch(PrinterException e) {
            p("" + e.getMessage());
        }
        f = new PageFormat();
        job = PrinterJob.getPrinterJob();
        job.setPrintService(stream(new ByteArrayOutputStream(), "application/postscript"));
        try {
            PrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
            Page q = new Page(5);
            job.setPrintable(q);
            a.add(new PageRanges(2, 3));
            job.print(a);
            p("range " + q.seen);
        }
        catch(PrinterException e) {
            p("" + e);
        }
    }

    static void check(String what, boolean ok) {
        if(!ok) failed++;
        p((ok ? "ok   " : "FAIL ") + what);
    }

    static void own() throws Exception {
        // (Helvetica and Times of the printer with Java 1.4, the DejaVu of the screen with Java 17)
        boolean old = System.getProperty("java.version").startsWith("1.");
        final int sans = old ? 878 : 1001, serifs = old ? 797 : 1017;
        ByteArrayOutputStream b = new ByteArrayOutputStream();
        StreamPrintService s = stream(b, "application/pdf");
        check("PDF service", s != null);
        PrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        a.add(new Copies(2));
        Page q = new Page(3);
        DocPrintJob j = s.createPrintJob();
        Listener l = new Listener();
        j.addPrintJobListener(l);
        j.print(new SimpleDoc(q, DocFlavor.SERVICE_FORMATTED.PRINTABLE, null), a);
        check("events" + l.s, l.s.equals(" transferred completed"));
        check("two copies " + q.seen, q.seen.equals("0;1;2;0;1;2;"));
        check("PDF " + count(b, "/Type /Page "), count(b, "%PDF-1.4") == 1 && count(b, "/Type /Page ") == 6 && count(b, "%%EOF") == 1);
        a.add(SheetCollate.UNCOLLATED);
        q = new Page(2);
        b.reset();
        stream(b, "application/pdf").createPrintJob().print(new SimpleDoc(q, DocFlavor.SERVICE_FORMATTED.PRINTABLE, null), a);
        check("not collated " + q.seen, count(b, "/Type /Page ") == 4);

        // Texts, in all forms
        StringBuffer t = new StringBuffer("Text \u00E4\u00F6\u00FC\tx\n");
        for(int i = 0; i < 70; i++) t.append("line ").append(i).append('\n');
        t.append("\flast page");
        String text = t.toString();
        Object[] data = { text, text.toCharArray(), new StringReader(text), text.getBytes("UTF-8"), new ByteArrayInputStream(text.getBytes("UTF-8")) };
        DocFlavor[] f = { DocFlavor.STRING.TEXT_PLAIN, DocFlavor.CHAR_ARRAY.TEXT_PLAIN, DocFlavor.READER.TEXT_PLAIN,
            DocFlavor.BYTE_ARRAY.TEXT_PLAIN_UTF_8, DocFlavor.INPUT_STREAM.TEXT_PLAIN_UTF_8 };
        int size = 0;
        for(int i = 0; i < data.length; i++) {
            b.reset();
            s = stream(b, "application/postscript");
            s.createPrintJob().print(new SimpleDoc(data[i], f[i], null), null);
            if(i == 0) size = b.size();
            check("text " + i + ": " + count(b, "%%Page: ") + " pages", count(b, "%%Page: ") == 3 && b.size() == size && count(b, "(line 69)") == 1);
        }

        // Each page is asked for before it is drawn, as with the JDK. This program
        // (like jEdit) draws the page before again when it is asked for a new one
        b.reset();
        PrinterJob twice = PrinterJob.getPrinterJob();
        twice.setPrintService(stream(b, "application/postscript"));
        twice.setPrintable(new Printable() {
            private int last;

            public int print(Graphics g, PageFormat f, int page) {
                if(page > last) g.drawString("page " + last, 100, 100);
                last = page;
                if(page > 2) return NO_SUCH_PAGE;
                g.drawString("page " + page, 100, 100);
                return PAGE_EXISTS;
            }
        });
        twice.print();
        check("asked first " + count(b, "%%Page: "), count(b, "%%Page: ") == 3 && count(b, "(page ") == 3);

        // A job that is cancelled while it prints
        b.reset();
        final PrinterJob job = PrinterJob.getPrinterJob();
        job.setPrintService(stream(b, "application/pdf"));
        job.setPrintable(new Printable() {
            public int print(Graphics g, PageFormat f, int page) {
                if(page == 2) job.cancel();
                return page > 9 ? NO_SUCH_PAGE : PAGE_EXISTS;
            }
        });
        try {
            job.print();
            check("cancel", false);
        }
        catch(PrinterAbortException e) {
            check("cancel", true);
        }

        // Graphics
        b.reset();
        job.setPrintService(stream(b, "application/postscript"));
        job.setPrintable(new Printable() {
            public int print(Graphics g, PageFormat f, int page) {
                if(page > 0) return NO_SUCH_PAGE;
                Graphics2D g2 = (Graphics2D)g;
                check("PrinterGraphics", g instanceof PrinterGraphics && ((PrinterGraphics)g).getPrinterJob() == job);
                String s = "Hamburgefonts 123";
                g.setFont(new Font("SansSerif", Font.PLAIN, 100));
                int w = g.getFontMetrics().stringWidth(s);
                check("width " + w, Math.abs(w - sans) <= 9);
                g.setFont(new Font("Monospaced", Font.PLAIN, 10));
                check("Courier " + g.getFontMetrics().charWidth('i'), g.getFontMetrics().charWidth('i') == 6 && g.getFontMetrics().stringWidth("iiiiiiiiii") == 60);
                FontRenderContext c = g2.getFontRenderContext();
                Font serif = new Font("Serif", Font.PLAIN, 100);
                double d = serif.getStringBounds(s, c).getWidth();
                check("Times " + n(d), Math.abs(d - serifs) < 12);
                d = new TextLayout(s, serif, c).getAdvance();
                check("TextLayout " + n(d), Math.abs(d - serifs) < 12);
                new TextLayout(s, serif, c).draw(g2, 50, 200);
                d = serif.createGlyphVector(c, s).getLogicalBounds().getWidth();
                check("GlyphVector " + n(d), Math.abs(d - serifs) < 12);
                g2.drawGlyphVector(serif.createGlyphVector(c, s), 50, 300);
                return PAGE_EXISTS;
            }
        });
        job.print();
        check("letters", count(b, "Hamburgefonts") >= 1);
    }

    public static void main(String[] args) throws Exception {
        boolean compare = args.length > 0;
        StringWriter w = new StringWriter();
        out = compare ? new PrintWriter(w) : new PrintWriter(System.out, true);
        System.setProperty("line.separator", "\n");
        pageFormats();
        attributes();
        flavors();
        streams();
        p("OWN");
        if(System.getProperty("java.vendor").indexOf("Oracle") >= 0 || System.getProperty("java.vm.name", "").indexOf("OpenJDK") >= 0) {
            out.flush();
            return;
        }
        if(compare) {
            out.flush();
            BufferedReader a = new BufferedReader(new StringReader(w.toString()));
            BufferedReader b = new BufferedReader(new InputStreamReader(PrintTest.class.getResourceAsStream("PrintTest.txt")));
            out = new PrintWriter(System.out, true);
            int lines = 0;
            for(;;) {
                String x = a.readLine(), y = b.readLine();
                if(x == null && y == null) break;
                lines++;
                if(x == null || !x.equals(y)) {
                    failed++;
                    p("line " + lines + ": " + x);
                    p("      JDK: " + y);
                    if(x == null || y == null) break;
                }
            }
            p(lines + " lines compared");
        }
        own();
        p(failed == 0 ? "ALL OK" : failed + " FAILED");
        System.exit(failed == 0 ? 0 : 1);
    }
}

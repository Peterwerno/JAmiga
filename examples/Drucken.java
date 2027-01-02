/*
 * Drucken.java - JAmiga example: printing
 *
 * Prints three pages (letters, drawings, a picture) on the printer that is
 * set up in the Printer preferences, or writes them as a PDF or PostScript
 * file. The window shows the pages as they will be on paper.
 *
 * Usage: Drucken [picture]                 the window
 *        Drucken -drucker [picture]        prints at once, without questions
 *        Drucken -datei x.pdf [picture]    writes a file (.pdf or .ps)
 *        Drucken -text x.txt               prints a text file
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.awt.geom.*;
import java.awt.print.*;
import java.io.*;
import java.util.Locale;
import javax.print.*;
import javax.print.attribute.*;
import javax.print.attribute.standard.*;

public class Drucken extends Frame implements ActionListener, Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Drucken");
    static final int PAGES = 3;
    static final Color[] COLOURS = { Color.red, Color.orange, Color.yellow, Color.green, Color.cyan, Color.blue, Color.magenta };

    /** The pages: the same for the paper and for the window */
    static class Pages extends Component implements Printable {
        Image picture;

        Pages(String name) {
            if(name == null) return;
            picture = Toolkit.getDefaultToolkit().getImage(name);
            MediaTracker t = new MediaTracker(this);
            t.addImage(picture, 0);
            try {
                t.waitForAll();
            }
            catch(InterruptedException e) {
            }
            if(t.isErrorAny()) picture = null;
        }

        public int print(Graphics graphics, PageFormat f, int page) {
            if(page >= PAGES) return NO_SUCH_PAGE;
            Graphics2D g = (Graphics2D)graphics;
            double x = f.getImageableX(), y = f.getImageableY(), w = f.getImageableWidth(), h = f.getImageableHeight();
            g.translate(x, y);
            g.setColor(new Color(0, 60, 140));
            g.setFont(new Font("SansSerif", Font.BOLD, 20));
            g.drawString(T.get(page == 0 ? "fonts" : page == 1 ? "drawings" : "picture"), 0, 20);
            g.fill(new Rectangle2D.Double(0, 27, w, 2));
            g.setColor(Color.black);
            g.setFont(new Font("SansSerif", Font.PLAIN, 9));
            String s = "JAmiga, " + T.get("page", "" + (page + 1), "" + PAGES);
            g.drawString(s, (float)(w - g.getFontMetrics().stringWidth(s)) / 2, (float)h - 4);
            g.translate(0, 40);
            if(page == 0) letters(g, w);
            else if(page == 1) drawings(g, w);
            else picture(g, w, h - 60);
            return PAGE_EXISTS;
        }

        void letters(Graphics2D g, double w) {
            String[] names = { "SansSerif", "Serif", "Monospaced" };
            String[] styles = T.list("styles");
            int y = 0;
            for(int i = 0; i < 3; i++) for(int k = 0; k < 4; k++) {
                g.setFont(new Font(names[i], k, 14));
                g.drawString(names[i] + " " + styles[k] + ": " + T.get("sample"), 0, y += 20);
            }
            y += 10;
            for(int size = 6; size <= 36; size += size / 3 + 1) {
                g.setFont(new Font("Serif", Font.PLAIN, size));
                g.drawString(T.get("points", "" + size), 0, y += size + 3);
            }
        }

        void drawings(Graphics2D g, double w) {
            // colours, and greys
            double step = w / COLOURS.length;
            for(int i = 0; i < COLOURS.length; i++) {
                g.setColor(COLOURS[i]);
                g.fill(new Rectangle2D.Double(i * step, 0, step, 30));
            }
            step = w / 16;
            for(int i = 0; i < 16; i++) {
                g.setColor(new Color(i * 17, i * 17, i * 17));
                g.fill(new Rectangle2D.Double(i * step, 34, step, 30));
            }
            // lines of several widths
            g.setColor(Color.black);
            for(int i = 0; i < 8; i++) {
                g.setStroke(new BasicStroke(i * 0.5f + 0.25f));
                g.draw(new Line2D.Double(0, 80 + i * 8, w / 2 - 10, 80 + i * 8));
            }
            g.setStroke(new BasicStroke(2, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND, 1, new float[] { 8, 5 }, 0));
            g.draw(new Ellipse2D.Double(w / 2 + 10, 76, w / 2 - 20, 64));
            // a wheel of lines, and text in all directions
            g.setStroke(new BasicStroke(0.5f));
            AffineTransform old = g.getTransform();
            double r = w / 4 - 10;
            g.translate(w / 4, 160 + r);
            for(int i = 0; i < 36; i++) {
                g.draw(new Line2D.Double(0, 0, r, 0));
                g.rotate(Math.PI / 18);
            }
            g.setTransform(old);
            g.translate(3 * w / 4, 160 + r);
            g.setFont(new Font("SansSerif", Font.PLAIN, 12));
            for(int i = 0; i < 12; i++) {
                g.setColor(COLOURS[i % 2 * 5]);
                g.drawString("Amiga", 20, 4);
                g.rotate(Math.PI / 6);
            }
            g.setTransform(old);
            // a curve
            g.setColor(new Color(0, 120, 0));
            g.setStroke(new BasicStroke(1.5f));
            GeneralPath p = new GeneralPath();
            double y = 200 + 2 * r;
            for(int i = 0; i <= 100; i++) {
                double v = y + 30 - 28 * Math.sin(i * Math.PI / 12.5) * (100 - i) / 100;
                if(i == 0) p.moveTo(0, (float)v);
                else p.lineTo((float)(i * w / 100), (float)v);
            }
            g.draw(p);
        }

        void picture(Graphics2D g, double w, double h) {
            if(picture == null) {
                g.drawString(T.get("noPicture"), 0, 20);
                return;
            }
            int iw = picture.getWidth(null), ih = picture.getHeight(null);
            double by = Math.min(w / iw, h / ih);
            g.drawImage(picture, new AffineTransform(by, 0, 0, by, 0, 0), null);
        }
    }

    /** Shows one page, as large as there is room */
    class View extends Canvas {
        View() {
            // (the page is white)
            setBackground(Color.lightGray);
        }

        public Dimension getPreferredSize() {
            return new Dimension(260, 180);
        }

        public void paint(Graphics graphics) {
            Graphics2D g = (Graphics2D)graphics;
            // (small letters can be read better, where the system can do that)
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            g.setRenderingHint(RenderingHints.KEY_TEXT_ANTIALIASING, RenderingHints.VALUE_TEXT_ANTIALIAS_ON);
            g.setRenderingHint(RenderingHints.KEY_FRACTIONALMETRICS, RenderingHints.VALUE_FRACTIONALMETRICS_ON);
            Dimension d = getSize();
            // (on a screen like 640 x 256 the dots are twice as high as wide)
            Dimension screen = getToolkit().getScreenSize();
            int wide = screen.width >= 2 * screen.height ? 2 : 1;
            double by = Math.min((d.width - 8) / format.getWidth() / wide, (d.height - 8) / format.getHeight());
            g.translate((d.width - wide * by * format.getWidth()) / 2, 4);
            g.scale(wide * by, by);
            g.setColor(Color.white);
            g.fill(new Rectangle2D.Double(0, 0, format.getWidth(), format.getHeight()));
            g.setColor(Color.black);
            pages.print(g, format, page);
        }
    }

    final Pages pages;
    final PrinterJob job = PrinterJob.getPrinterJob();
    PageFormat format = job.defaultPage();
    int page;
    /** What the thread shall do */
    String task;
    final View view = new View();
    final Label status = new Label();

    static final String[] COMMANDS = { "<", ">", "page", "print", "pdf", "window" };

    Drucken(String picture) {
        super(T.get("title"));
        pages = new Pages(picture);
        Panel top = new Panel();
        String[] names = { "<", ">", T.get("pageButton"), T.get("print"), T.get("asPdf"), T.get("window") };
        for(int i = 0; i < names.length; i++) {
            Button b = new Button(names[i]);
            b.setActionCommand(COMMANDS[i]);
            b.addActionListener(this);
            top.add(b);
        }
        add(top, BorderLayout.NORTH);
        add(view, BorderLayout.CENTER);
        add(status, BorderLayout.SOUTH);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                System.exit(0);
            }
        });
        PrintService s = job.getPrintService();
        status.setText(s == null ? T.get("noPrinter") : T.get("printer", s.getName()));
        pack();
        setVisible(true);
    }

    public void actionPerformed(ActionEvent e) {
        String s = e.getActionCommand();
        if(s.equals("<") || s.equals(">")) {
            page = (page + (s.equals("<") ? PAGES - 1 : 1)) % PAGES;
            view.repaint();
        }
        else if(task == null) {
            // Printing takes a while: the window goes on in the meantime
            task = s;
            new Thread(this).start();
        }
    }

    public void run() {
        try {
            if(task.equals("page")) {
                format = job.pageDialog(format);
                view.repaint();
            }
            else if(task.equals("pdf")) {
                FileDialog d = new FileDialog(this, T.get("savePdf"), FileDialog.SAVE);
                d.setFile("JAmiga.pdf");
                d.show();
                if(d.getFile() != null) {
                    File f = new File(d.getDirectory(), d.getFile());
                    status.setText(T.get("writing", f.getName()));
                    write(pages, format, f);
                    status.setText(f + ": " + f.length() + " Bytes");
                }
            }
            else {
                job.setJobName("JAmiga");
                if(task.equals("window")) job.setPrintable(new Printable() {
                    public int print(Graphics g, PageFormat f, int page) {
                        if(page > 0) return NO_SUCH_PAGE;
                        g.translate((int)f.getImageableX(), (int)f.getImageableY());
                        Drucken.this.printAll(g);
                        return PAGE_EXISTS;
                    }
                }, format);
                else job.setPrintable(pages, format);
                if(job.printDialog()) {
                    status.setText(T.get("printing"));
                    job.print();
                    status.setText(T.get("printed"));
                }
            }
        }
        catch(PrinterAbortException e) {
            status.setText(T.get("cancelled"));
        }
        catch(Exception e) {
            status.setText(T.get("error", e.getMessage()));
            e.printStackTrace();
        }
        task = null;
    }

    /** A PDF or PostScript file, without any printer */
    static void write(Printable what, PageFormat format, File file) throws Exception {
        String type = file.getName().toLowerCase().endsWith(".pdf") ? "application/pdf" : "application/postscript";
        StreamPrintServiceFactory[] f = PrinterJob.lookupStreamPrintServices(type);
        if(f.length == 0) throw new PrinterException(T.get("noService", type));
        FileOutputStream out = new FileOutputStream(file);
        try {
            PrinterJob job = PrinterJob.getPrinterJob();
            job.setPrintService(f[0].getPrintService(out));
            job.setPrintable(what, format);
            job.print();
        }
        finally {
            out.close();
        }
    }

    /** A text file goes to the printer as it is, see javax.print */
    static void text(String name) throws Exception {
        PrintService s = PrintServiceLookup.lookupDefaultPrintService();
        if(s == null) throw new PrintException(T.get("noPrinter"));
        PrintRequestAttributeSet a = new HashPrintRequestAttributeSet();
        a.add(new JobName(name, null));
        FileInputStream in = new FileInputStream(name);
        try {
            s.createPrintJob().print(new SimpleDoc(in, DocFlavor.INPUT_STREAM.AUTOSENSE, null), a);
        }
        finally {
            in.close();
        }
        System.out.println(T.get("textPrinted", name, s.getName()));
    }

    public static void main(String[] args) throws Exception {
        long start = System.currentTimeMillis();
        String first = args.length == 0 ? "" : args[0];
        if(first.equals("-text")) text(args[1]);
        else if(first.equals("-datei")) {
            PrinterJob job = PrinterJob.getPrinterJob();
            write(new Pages(args.length > 2 ? args[2] : null), job.defaultPage(), new File(args[1]));
            System.out.println(args[1] + ": " + new File(args[1]).length() + " Bytes");
        }
        else if(first.equals("-drucker")) {
            PrinterJob job = PrinterJob.getPrinterJob();
            if(job.getPrintService() == null) throw new PrinterException(T.get("noPrinter"));
            job.setPrintable(new Pages(args.length > 1 ? args[1] : null));
            job.setJobName("JAmiga");
            job.print();
            System.out.println(T.get("printedWith", job.getPrintService().getName()));
        }
        else {
            new Drucken(first.length() == 0 ? null : first);
            return;
        }
        System.out.println((System.currentTimeMillis() - start) + " ms");
        System.exit(0);
    }
}

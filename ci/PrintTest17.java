// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
import java.awt.*;
import java.awt.font.*;
import java.awt.print.*;
import java.io.*;
import java.nio.ByteBuffer;
import java.text.AttributedString;
import javax.print.attribute.*;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.Destination;
import javax.swing.*;

/**
 * Prints with Java 17 to the files named as arguments, or with "printer" to
 * the printer: letters of many languages, attributed text, a table of Swing
 * and a window with controls. ci/java17-print-test.sh reads the files with
 * other programs.
 */
public class PrintTest17 implements Printable {
    static Frame window;

    public int print(Graphics g, PageFormat f, int page) {
        Graphics2D g2 = (Graphics2D)g;
        g2.translate(f.getImageableX(), f.getImageableY());
        if(page == 0) {
            g2.setFont(new Font("Serif", Font.PLAIN, 14));
            g2.drawString("Gr\u00FC\u00DFe \u20AC \u0141\u00F3d\u017A", 0, 20);
            g2.drawString("\u0395\u03BB\u03BB\u03B7\u03BD\u03B9\u03BA\u03AC \u0420\u0443\u0441\u0441\u043A\u0438\u0439", 0, 40);
            AttributedString s = new AttributedString("bold and plain");
            s.addAttribute(TextAttribute.FAMILY, "SansSerif");
            s.addAttribute(TextAttribute.SIZE, 14f);
            s.addAttribute(TextAttribute.WEIGHT, TextAttribute.WEIGHT_BOLD, 0, 4);
            g2.drawString(s.getIterator(), 0, 60);
            g2.setFont(new Font("Monospaced", Font.PLAIN, 12));
            g2.rotate(Math.PI / 2, 0, 80);
            g2.drawString("turned", 0, 80);
            g2.rotate(-Math.PI / 2, 0, 80);
            g2.setColor(Color.RED);
            g2.fillRect(100, 100, 200, 100);
            return PAGE_EXISTS;
        }
        if(page == 1) {
            window.printAll(g2);
            return PAGE_EXISTS;
        }
        return NO_SUCH_PAGE;
    }

    /* Settings that JAmiga 1.4.3 or older saved (jEdit does): another number for an interface */
    static void oldSettings() throws Exception {
        PrintRequestAttributeSet set = new HashPrintRequestAttributeSet(new Copies(3));
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        new ObjectOutputStream(out).writeObject(set);
        ByteBuffer b = ByteBuffer.wrap(out.toByteArray());
        int at = 0;
        while(b.getLong(at) != -4750545334007154459L) at++;
        b.putLong(at, -8944836587550639474L);
        if(!set.equals(new ObjectInputStream(new ByteArrayInputStream(b.array())).readObject()))
            throw new Error("settings");
    }

    public static void main(String[] args) throws Exception {
        oldSettings();
        window = new Frame("PrintTest17");
        window.setLayout(new FlowLayout());
        window.setBackground(Color.YELLOW);
        window.add(new Button("Knopf"));
        window.add(new Label("Schild"));
        window.add(new Checkbox("Haken", true));
        window.add(new JTable(new Object[][] { { "Zelle", "4711" } }, new Object[] { "a", "b" }));
        window.setSize(400, 120);
        window.setVisible(true);
        for(String a : args) {
            PrinterJob job = PrinterJob.getPrinterJob();
            job.setPrintable(new PrintTest17());
            PrintRequestAttributeSet set = new HashPrintRequestAttributeSet();
            if(!a.equals("printer")) set.add(new Destination(new java.io.File(a).toURI()));
            job.print(set);
            System.out.println(a);
        }
        System.exit(0);
    }
}

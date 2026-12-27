import java.awt.*;
import java.awt.event.MouseEvent;
import java.io.*;
import java.net.URL;
import javax.swing.*;
import javax.swing.event.*;
import javax.swing.text.*;
import javax.swing.text.html.*;

/**
 * HTML in Swing (ci/html.py): sizes and places of what a page shows, links,
 * anchors, images and forms, on an (emulated) Amiga.
 *
 * Usage: java -cp test/ HtmlTest <a picture>
 */
public class HtmlTest {
    static int errors;
    static JEditorPane pane;
    static String link;
    static boolean loaded;

    static final String PAGE = "<html><head><title>A title</title>"
        + "<style type=\"text/css\">.red { color: red }</style></head><body>\n"
        + "<h1>Large</h1><p>Some <b>bold</b> and <i>italic</i> text, <font color=\"#0000ff\" size=5>blue</font>\n"
        + "&auml;&amp;&lt;. <a href=\"two.html#x\">Link</a> A long line that must be wrapped at the end of the window, "
        + "whatever its width is, because nobody wants to scroll to the right for each line.</p>\n"
        + "<p class=red>Red</p><ol><li>One<li>Two</ol><hr>\n"
        + "<table border=1><tr><td>A1</td><td>B1</td></tr><tr><td>A2</td><td>B2</td></tr></table>\n"
        + "<p><img src=\"PICTURE\"> <img src=\"none.gif\" alt=\"no picture\"></p>\n"
        + "<form><input type=text value=field> <input type=checkbox checked>\n"
        + "<select><option>First<option selected>Second</select> </form><pre>a\n  b</pre>\n"
        + "<p><a name=\"end\"></a>The end</p></body></html>";

    static void check(String name, boolean ok) {
        System.out.println((ok ? "ok    " : "WRONG ") + name);
        if(!ok) errors++;
    }

    static Rectangle at(String text) throws Exception {
        Document d = pane.getDocument();
        int i = d.getText(0, d.getLength()).indexOf(text);
        if(i < 0) throw new Exception("not in the document: " + text);
        return pane.modelToView(i);
    }

    static AttributeSet attributes(String text) throws Exception {
        HTMLDocument d = (HTMLDocument)pane.getDocument();
        return d.getCharacterElement(d.getText(0, d.getLength()).indexOf(text)).getAttributes();
    }

    static Component find(Container c, Class type) {
        Component[] all = c.getComponents();
        for(int i = 0; i < all.length; i++) {
            if(type.isInstance(all[i])) return all[i];
            Component found = all[i] instanceof Container ? find((Container)all[i], type) : null;
            if(found != null) return found;
        }
        return null;
    }

    static void mouse(int id, Rectangle r) {
        pane.dispatchEvent(new MouseEvent(pane, id, System.currentTimeMillis(), MouseEvent.BUTTON1_MASK,
                                          r.x + 3, r.y + 3, 1, false, MouseEvent.BUTTON1));
    }

    static void test() throws Exception {
        HTMLDocument d = (HTMLDocument)pane.getDocument();
        check("title", "A title".equals(d.getProperty(Document.TitleProperty)));
        Rectangle large = at("Large"), some = at("Some"), bold = at("bold"), a = at("A long");
        check("heading is larger", large.height > some.height && large.y + large.height <= some.y);
        check("same line", bold.y == some.y && bold.x > some.x);
        check("wrapped", at("each line").y > a.y && pane.getWidth() <= pane.getParent().getWidth());
        check("entities", d.getText(0, d.getLength()).indexOf("\u00e4&<.") > 0);
        check("list", at("One").x > some.x && at("Two").y > at("One").y);
        check("table", at("B1").x > at("A1").x && at("A2").y > at("A1").y && at("B2").x == at("B1").x);
        Rectangle pre = at("a\n  b");
        check("pre", pre.y > at("B2").y);

        JTextField field = (JTextField)find(pane, JTextField.class);
        check("text field" + (field == null ? "" : ": " + field.getText() + " " + field.getPreferredSize()), field != null && "field".equals(field.getText()) && field.getPreferredSize().width > 20);
        JCheckBox box = (JCheckBox)find(pane, JCheckBox.class);
        check("check box", box != null && box.isSelected());
        JComboBox combo = (JComboBox)find(pane, JComboBox.class);
        check("select", combo != null && combo.getItemCount() == 2 && "Second".equals(combo.getSelectedItem().toString()));

        mouse(MouseEvent.MOUSE_MOVED, some);
        mouse(MouseEvent.MOUSE_MOVED, at("Link"));
        check("mouse over the link: " + link, link != null && link.startsWith("ENTERED") && link.endsWith("two.html#x"));
        mouse(MouseEvent.MOUSE_CLICKED, at("Link"));
        check("click on the link: " + link, link != null && link.startsWith("ACTIVATED") && link.endsWith("two.html#x"));

        pane.scrollToReference("end");
        Rectangle end = at("The end");
        check("scroll to the anchor", end.y > some.y && pane.getVisibleRect().contains(end.x, end.y));
        pane.scrollRectToVisible(new Rectangle(0, 100000, 1, 1));
        Rectangle v = pane.getVisibleRect();
        check("not beyond the end", v.y + v.height == pane.getHeight());

        String text = pane.getText();
        check("getText() has tags", text.indexOf("<h1>") >= 0 && text.indexOf("Large") > 0);
    }

    public static void main(String[] args) throws Exception {
        File dir = new File("html-test");
        dir.mkdir();
        File file = new File(dir, "page.html");
        String picture = new File(args[0]).toURL().toString();
        int i = PAGE.indexOf("PICTURE");
        Writer w = new OutputStreamWriter(new FileOutputStream(file), "ISO-8859-1");
        w.write(PAGE.substring(0, i) + picture + PAGE.substring(i + 7));
        w.close();

        JFrame frame = new JFrame("HtmlTest");
        pane = new JEditorPane();
        pane.setEditable(false);
        pane.addHyperlinkListener(new HyperlinkListener() {
            public void hyperlinkUpdate(HyperlinkEvent e) {
                link = e.getEventType() + " " + e.getURL();
            }
        });
        pane.addPropertyChangeListener("page", new java.beans.PropertyChangeListener() {
            public void propertyChange(java.beans.PropertyChangeEvent e) {
                synchronized(HtmlTest.class) {
                    loaded = true;
                    HtmlTest.class.notifyAll();
                }
            }
        });
        frame.getContentPane().add(new JScrollPane(pane));
        frame.setBounds(0, 0, 400, 180);
        frame.setVisible(true);
        pane.setPage(file.toURL());
        synchronized(HtmlTest.class) {
            while(!loaded) HtmlTest.class.wait();
        }
        // The picture comes later, then the page grows
        int height = Toolkit.getDefaultToolkit().getImage(new URL(picture)).getHeight(null);
        for(i = 0; i < 100 && height < 0; i++) {
            Thread.sleep(100);
            height = Toolkit.getDefaultToolkit().getImage(new URL(picture)).getHeight(null);
        }
        Thread.sleep(2000);
        // The window gets its new layout in a later event
        final boolean[] ready = new boolean[1];
        for(i = 0; i < 100 && !ready[0]; i++) {
            SwingUtilities.invokeAndWait(new Runnable() {
                public void run() {
                    ready[0] = pane.isValid() && pane.getHeight() >= pane.getPreferredSize().height;
                }
            });
            if(!ready[0]) Thread.sleep(100);
        }
        check("layout is up to date" + (i > 1 ? ": waited" : ""), ready[0]);
        final Exception[] failed = new Exception[1];
        final int imageHeight = height;
        SwingUtilities.invokeAndWait(new Runnable() {
            public void run() {
                try {
                    test();
                    check("picture has its room: " + imageHeight + " in " + (at("a\n  b").y - at("B2").y), imageHeight > 0 && at("a\n  b").y - at("B2").y > imageHeight);
                }
                catch(Exception e) {
                    failed[0] = e;
                }
            }
        });
        if(failed[0] != null) {
            failed[0].printStackTrace(System.out);
            errors++;
        }
        // Pictures and links of the next page start from its own address
        File other = new File(dir, "other");
        other.mkdir();
        File second = new File(other, "second.html");
        w = new OutputStreamWriter(new FileOutputStream(second), "ISO-8859-1");
        w.write("<html><head><title>Second</title></head><body><p>Next page</p></body></html>");
        w.close();
        loaded = false;
        pane.setPage(second.toURL());
        synchronized(HtmlTest.class) {
            while(!loaded) HtmlTest.class.wait();
        }
        URL base = ((HTMLDocument)pane.getDocument()).getBase();
        check("base of the second page: " + base, second.toURL().equals(base));
        second.delete();
        other.delete();
        // The lines of a text area with line wrap must not lie on each other
        SwingUtilities.invokeAndWait(new Runnable() {
            public void run() {
                JTextArea a = new JTextArea("one two three\n\t4\nend");
                FontMetrics m = a.getFontMetrics(a.getFont());
                a.setLineWrap(true);
                a.setWrapStyleWord(true);
                a.setSize(m.stringWidth("one two th"), 200);
                check("text area with line wrap", a.getPreferredSize().height / m.getHeight() == 4);
            }
        });
        file.delete();
        dir.delete();
        System.out.println(errors == 0 ? "ALL OK" : errors + " WRONG");
        System.exit(errors == 0 ? 0 : 5);
    }
}

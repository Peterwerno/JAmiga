/*
 * Browser.java - JAmiga example: shows HTML pages with Swing
 *
 * A JEditorPane does all the work: it loads the page (from a disk or over
 * http, https) and tells when a link was clicked. HTML 3.2 and simple style
 * sheets, no JavaScript.
 *
 * Usage: Browser [file or address]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.beans.PropertyChangeEvent;
import java.beans.PropertyChangeListener;
import java.io.File;
import java.io.IOException;
import java.net.MalformedURLException;
import java.net.URL;
import java.util.Stack;
import javax.swing.*;
import javax.swing.event.*;
import javax.swing.text.Document;
import javax.swing.text.html.HTMLDocument;
import javax.swing.text.html.HTMLFrameHyperlinkEvent;

public class Browser extends JFrame implements ActionListener, HyperlinkListener, PropertyChangeListener {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Browser");
    final JEditorPane page = new JEditorPane();
    final JTextField address = new JTextField();
    final JLabel status = new JLabel(" ");
    final JButton back = button(T.get("back"), "back");
    /** The addresses of the pages before this one */
    final Stack earlier = new Stack();
    /** The page that is shown or being loaded */
    URL current;

    Browser() {
        super("Browser");
        setDefaultCloseOperation(EXIT_ON_CLOSE);
        page.setEditable(false);
        page.addHyperlinkListener(this);
        page.addPropertyChangeListener("page", this);
        address.addActionListener(this);
        address.setActionCommand("open");
        back.setEnabled(false);

        JPanel top = new JPanel(new BorderLayout(4, 0));
        JPanel buttons = new JPanel(new FlowLayout(FlowLayout.LEFT, 4, 0));
        buttons.add(back);
        buttons.add(button(T.get("file"), "file"));
        top.add(buttons, BorderLayout.WEST);
        top.add(address, BorderLayout.CENTER);
        top.add(button(T.get("open"), "open"), BorderLayout.EAST);

        Container c = getContentPane();
        c.add(top, BorderLayout.NORTH);
        c.add(new JScrollPane(page), BorderLayout.CENTER);
        c.add(status, BorderLayout.SOUTH);
        Dimension screen = getToolkit().getScreenSize();
        setBounds(0, 12, Math.min(640, screen.width), Math.min(400, screen.height - 12));
    }

    private JButton button(String text, String command) {
        JButton b = new JButton(text);
        b.setActionCommand(command);
        b.addActionListener(this);
        return b;
    }

    /** "http://...", or a file of the Amiga such as SYS:Programs/Seiten/index.html */
    static URL toURL(String text) throws MalformedURLException {
        text = text.trim();
        if (text.startsWith("http:") || text.startsWith("https:") || text.startsWith("file:")) return new URL(text);
        if (text.startsWith("www.")) return new URL("http://" + text);
        return new File(text).toURL();
    }

    void open(String text) {
        try {
            open(toURL(text), true);
        } catch (MalformedURLException e) {
            status.setText(T.get("badAddress", text));
        }
    }

    void open(URL url, boolean remember) {
        status.setText(T.get("loading", url));
        try {
            // Returns at once; propertyChange() is called when the page is there
            page.setPage(url);
            if (remember && current != null && !current.equals(url)) earlier.push(current);
            // Only another place in the same page: nothing has to be loaded
            if (current != null && current.sameFile(url)) status.setText(" ");
            current = url;
            address.setText(url.toString());
            back.setEnabled(!earlier.empty());
        } catch (IOException e) {
            status.setText(T.get("error", e.getMessage()));
        }
    }

    public void propertyChange(PropertyChangeEvent e) {
        Object title = page.getDocument().getProperty(Document.TitleProperty);
        setTitle(title == null ? "Browser" : title + " - Browser");
        status.setText(" ");
    }

    public void hyperlinkUpdate(HyperlinkEvent e) {
        if (e.getEventType() == HyperlinkEvent.EventType.ENTERED) {
            status.setText(e.getURL() != null ? e.getURL().toString() : e.getDescription());
        } else if (e.getEventType() == HyperlinkEvent.EventType.EXITED) {
            status.setText(" ");
        } else if (e instanceof HTMLFrameHyperlinkEvent) {
            ((HTMLDocument)page.getDocument()).processHTMLFrameHyperlinkEvent((HTMLFrameHyperlinkEvent)e);
        } else if (e.getURL() != null) {
            open(e.getURL(), true);
        } else {
            status.setText(T.get("badAddress", e.getDescription()));
        }
    }

    public void actionPerformed(ActionEvent e) {
        String command = e.getActionCommand();
        if (command.equals("open")) {
            open(address.getText());
        } else if (command.equals("back")) {
            open((URL)earlier.pop(), false);
        } else {
            FileDialog d = new FileDialog(this, T.get("openTitle"), FileDialog.LOAD);
            d.show();
            if (d.getFile() != null) open(new File(d.getDirectory(), d.getFile()).getPath());
        }
    }

    public static void main(String[] args) {
        final String first = args.length > 0 ? args[0] : "SYS:Programs/Seiten/index.html";
        SwingUtilities.invokeLater(new Runnable() {
            public void run() {
                Browser b = new Browser();
                b.show();
                b.open(first);
            }
        });
    }
}

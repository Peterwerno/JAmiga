/*
 * Ziehen.java - JAmiga example: drag and drop
 *
 * Two windows with lists: hold the left mouse button on a row and drop it in
 * the other list, in the same list or in the text field. Without a key it is
 * moved, with control it is copied, and escape stops it. The three colours can
 * be dropped on the text, and so can a selected part of the text itself.
 *
 * Icons of the Workbench can be dropped on both windows: the list then shows
 * the files, the text the contents of the first one.
 *
 * Usage: Ziehen
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.event.*;
import java.io.*;
import java.util.Iterator;
import java.util.StringTokenizer;
import javax.swing.*;

public class Ziehen {
    static final JLabel status = new JLabel("Bitte eine Zeile mit der Maus ziehen");

    /** Moves rows between lists, and takes files */
    static class Rows extends TransferHandler {
        /** What is being dragged, and the list it comes from */
        JList from;
        int[] rows;
        /** Where it was dropped, when that is the same list */
        int at, count;

        public int getSourceActions(JComponent c) {
            return COPY_OR_MOVE;
        }

        protected Transferable createTransferable(JComponent c) {
            from = (JList) c;
            rows = from.getSelectedIndices();
            at = -1;
            StringBuffer b = new StringBuffer();
            for (int i = 0; i < rows.length; i++) b.append(i > 0 ? "\n" : "").append(from.getModel().getElementAt(rows[i]));
            return new StringSelection(b.toString());
        }

        public boolean canImport(JComponent c, DataFlavor[] flavors) {
            return find(flavors, DataFlavor.stringFlavor) || find(flavors, DataFlavor.javaFileListFlavor);
        }

        public boolean importData(JComponent c, Transferable t) {
            JList list = (JList) c;
            DefaultListModel model = (DefaultListModel) list.getModel();
            // (Java selects the row under the mouse; it goes in front of that)
            int row = list.getSelectedIndex(), n = 0;
            if (row < 0) row = model.size();
            try {
                if (t.isDataFlavorSupported(DataFlavor.javaFileListFlavor)) {
                    Iterator i = ((java.util.List) t.getTransferData(DataFlavor.javaFileListFlavor)).iterator();
                    while (i.hasNext()) model.add(row + n++, ((File) i.next()).getPath());
                    status.setText(n + (n == 1 ? " Datei" : " Dateien") + " von der Workbench");
                }
                else {
                    StringTokenizer lines = new StringTokenizer((String) t.getTransferData(DataFlavor.stringFlavor), "\n");
                    while (lines.hasMoreTokens()) model.add(row + n++, lines.nextToken());
                }
            }
            catch (Exception e) {
                status.setText(e.toString());
                return false;
            }
            list.setSelectionInterval(row, row + n - 1);
            if (list == from) {
                at = row;
                count = n;
            }
            return true;
        }

        protected void exportDone(JComponent c, Transferable t, int action) {
            if (action == MOVE) {
                DefaultListModel model = (DefaultListModel) ((JList) c).getModel();
                for (int i = rows.length - 1; i >= 0; i--)
                    model.remove(at >= 0 && rows[i] >= at ? rows[i] + count : rows[i]);
            }
            if (t != null)
                status.setText(rows.length + (rows.length == 1 ? " Zeile " : " Zeilen ") + 
                               (action == MOVE ? "verschoben" : action == COPY ? "kopiert" : "losgelassen, nichts ist passiert"));
            from = null;
        }
    }

    static boolean find(DataFlavor[] flavors, DataFlavor f) {
        for (int i = 0; i < flavors.length; i++)
            if (flavors[i].equals(f)) return true;
        return false;
    }

    /** Colours for the background, texts and files for the text */
    static class Text extends TransferHandler {
        private final TransferHandler colour = new TransferHandler("background"), text;

        Text(TransferHandler text) {
            this.text = text;
        }

        public int getSourceActions(JComponent c) {
            return text.getSourceActions(c);
        }

        public void exportAsDrag(JComponent c, InputEvent e, int action) {
            // The handler that the text had before does the rest
            c.setTransferHandler(text);
            text.exportAsDrag(c, e, action);
            c.setTransferHandler(this);
        }

        public void exportToClipboard(JComponent c, Clipboard clip, int action) {
            text.exportToClipboard(c, clip, action);
        }

        public boolean canImport(JComponent c, DataFlavor[] flavors) {
            return colour.canImport(c, flavors) || text.canImport(c, flavors) || find(flavors, DataFlavor.javaFileListFlavor);
        }

        public boolean importData(JComponent c, Transferable t) {
            if (colour.canImport(c, t.getTransferDataFlavors())) {
                status.setText("Neue Farbe");
                return colour.importData(c, t);
            }
            if (!t.isDataFlavorSupported(DataFlavor.javaFileListFlavor)) return text.importData(c, t);
            try {
                File f = (File) ((java.util.List) t.getTransferData(DataFlavor.javaFileListFlavor)).get(0);
                JTextArea area = (JTextArea) c;
                area.setText("");
                if (f.isDirectory()) {
                    String[] names = f.list();
                    for (int i = 0; names != null && i < names.length; i++) area.append(names[i] + "\n");
                }
                else {
                    char[] part = new char[4000];
                    Reader in = new FileReader(f);
                    int n = in.read(part);
                    in.close();
                    if (n > 0) area.append(new String(part, 0, n));
                }
                area.setCaretPosition(0);
                status.setText(f.getPath());
                return true;
            }
            catch (Exception e) {
                status.setText(e.toString());
                return false;
            }
        }
    }

    static final Rows rows = new Rows();

    static JScrollPane list(String[] entries) {
        DefaultListModel model = new DefaultListModel();
        for (int i = 0; i < entries.length; i++) model.addElement(entries[i]);
        JList list = new JList(model);
        list.setDragEnabled(true);
        list.setTransferHandler(rows);
        JScrollPane pane = new JScrollPane(list);
        pane.setPreferredSize(new Dimension(150, 110));
        return pane;
    }

    static JFrame frame(String title, int x, int y) {
        JFrame f = new JFrame(title);
        f.setLocation(x, y);
        f.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        return f;
    }

    public static void main(String[] args) {
        JTextArea text = new JTextArea("Hierher k\u00f6nnen Zeilen, Farben und Dateien gezogen werden.\n", 6, 22);
        text.setLineWrap(true);
        text.setWrapStyleWord(true);
        text.setDragEnabled(true);
        text.setTransferHandler(new Text(text.getTransferHandler()));

        JPanel colours = new JPanel(new GridLayout(1, 3, 4, 0));
        Color[] all = { new Color(255, 255, 170), new Color(170, 221, 255), Color.white };
        for (int i = 0; i < all.length; i++) {
            final JLabel c = new JLabel("Farbe", JLabel.CENTER);
            c.setOpaque(true);
            c.setBackground(all[i]);
            c.setBorder(BorderFactory.createLineBorder(Color.black));
            c.setTransferHandler(new TransferHandler("background") {
                public boolean canImport(JComponent k, DataFlavor[] flavors) {
                    return false;
                }
            });
            // A component without setDragEnabled() begins the drag itself
            c.addMouseListener(new MouseAdapter() {
                public void mousePressed(MouseEvent e) {
                    c.getTransferHandler().exportAsDrag(c, e, TransferHandler.COPY);
                }
            });
            colours.add(c);
        }

        JFrame shop = frame("Laden", 10, 20), basket = frame("Korb", 420, 20);
        Container p = shop.getContentPane();
        p.setLayout(new BorderLayout(4, 4));
        p.add(list(new String[] { "\u00c4pfel", "Birnen", "Kirschen", "Pflaumen", "Trauben", "Brot", "Butter", "K\u00e4se", "Milch", "Tee" }),
              BorderLayout.WEST);
        JPanel right = new JPanel(new BorderLayout(4, 4));
        right.add(new JScrollPane(text), BorderLayout.CENTER);
        right.add(colours, BorderLayout.SOUTH);
        p.add(right, BorderLayout.CENTER);
        p.add(status, BorderLayout.SOUTH);
        basket.getContentPane().add(list(new String[] { "Kaffee" }), BorderLayout.CENTER);
        basket.pack();
        shop.pack();
        basket.setVisible(true);
        shop.setVisible(true);
    }
}

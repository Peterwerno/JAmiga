/*
 * Transfers.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.awt.datatransfer.UnsupportedFlavorException;
import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import javax.swing.*;
import javax.swing.plaf.UIResource;
import javax.swing.text.*;
import javax.swing.tree.TreePath;

/**
 * The TransferHandlers that the components of Swing have when the program
 * did not give them others. JComponent.getTransferHandler() asks for them
 * when somebody needs one.
 */
public final class Transfers extends TransferHandler implements UIResource {
    private static final Transfers text = new Transfers(), items = new Transfers();
    private static TransferHandler colour;

    private Transfers() {
    }

    /** null: the component cannot give or take anything */
    public static TransferHandler of(JComponent c) {
        if(c instanceof JTextComponent) return text;
        if(c instanceof JList || c instanceof JTable || c instanceof JTree) return items;
        if(c instanceof JColorChooser) {
            if(colour == null) colour = new TransferHandler("color");
            return colour;
        }
        return null;
    }

    public int getSourceActions(JComponent c) {
        if(!(c instanceof JTextComponent)) return COPY;
        if(c instanceof JPasswordField) return NONE;
        return ((JTextComponent)c).isEditable() && c.isEnabled() ? COPY_OR_MOVE : COPY;
    }

    protected Transferable createTransferable(JComponent c) {
        if(c instanceof JTextComponent) {
            JTextComponent t = (JTextComponent)c;
            return moving = t.getSelectionStart() == t.getSelectionEnd() ? null : new Selected(t);
        }
        if(c instanceof JList) return items((JList)c);
        if(c instanceof JTable) return items((JTable)c);
        return items((JTree)c);
    }

    /* ----- texts ----- */

    /** The selected part of a text component */
    private static final class Selected extends TextData {
        final JTextComponent from;
        private final Position start, end;
        /** It was dropped on itself */
        boolean stays;

        Selected(JTextComponent t) {
            super(t.getSelectedText(), null);
            from = t;
            Position a = null, b = null;
            try {
                a = t.getDocument().createPosition(t.getSelectionStart());
                b = t.getDocument().createPosition(t.getSelectionEnd());
            }
            catch(BadLocationException e) {}
            start = a;
            end = b;
        }

        boolean contains(int offset) {
            return start != null && offset >= start.getOffset() && offset <= end.getOffset();
        }

        void remove() {
            try {
                if(start != null) from.getDocument().remove(start.getOffset(), end.getOffset() - start.getOffset());
            }
            catch(BadLocationException e) {}
        }
    }

    /** What is being dragged: from createTransferable() to exportDone() */
    private Selected moving;

    protected void exportDone(JComponent source, Transferable data, int action) {
        moving = null;
        if(action == MOVE && data instanceof Selected && !((Selected)data).stays) ((Selected)data).remove();
    }

    private static DataFlavor best(JComponent c, DataFlavor[] flavors) {
        if(!(c instanceof JTextComponent) || flavors == null || !c.isEnabled() || !((JTextComponent)c).isEditable()) return null;
        DataFlavor any = null;
        for(int i = 0; i < flavors.length; i++) {
            DataFlavor f = flavors[i];
            if(f.equals(DataFlavor.stringFlavor)) return f;
            if(any == null && f.isFlavorTextType() && "plain".equals(f.getSubType())) any = f;
        }
        return any;
    }

    public boolean canImport(JComponent c, DataFlavor[] flavors) {
        return best(c, flavors) != null;
    }

    public boolean importData(JComponent c, Transferable t) {
        DataFlavor f = best(c, t.getTransferDataFlavors());
        if(f == null) return false;
        JTextComponent to = (JTextComponent)c;
        if(moving != null && moving.from == to && moving.contains(to.getCaretPosition())) {
            moving.stays = true;
            return true;
        }
        try {
            java.io.Reader r = f.getReaderForText(t);
            StringBuffer b = new StringBuffer();
            char[] part = new char[1024];
            for(int n; (n = r.read(part)) > 0; )
                // (the ends of lines are always \n in a document)
                for(int i = 0; i < n; i++)
                    if(part[i] != '\r') b.append(part[i]);
            r.close();
            to.replaceSelection(b.toString());
            return true;
        }
        catch(IOException e) {}
        catch(UnsupportedFlavorException e) {}
        return false;
    }

    /* ----- lists, tables and trees ----- */

    private static String quote(String s) {
        StringBuffer b = new StringBuffer();
        for(int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if(c == '<') b.append("&lt;");
            else if(c == '>') b.append("&gt;");
            else if(c == '&') b.append("&amp;");
            else b.append(c);
        }
        return b.toString();
    }

    private static Transferable lines(String[] all) {
        StringBuffer plain = new StringBuffer(), html = new StringBuffer("<html>\n<body>\n<ul>\n");
        for(int i = 0; i < all.length; i++) {
            if(i > 0) plain.append('\n');
            plain.append(all[i]);
            html.append("  <li>").append(quote(all[i])).append('\n');
        }
        return new TextData(plain.toString(), html + "</ul>\n</body>\n</html>");
    }

    private static Transferable items(JList list) {
        Object[] all = list.getSelectedValues();
        if(all == null || all.length == 0) return null;
        String[] s = new String[all.length];
        for(int i = 0; i < s.length; i++) s[i] = all[i] == null ? "" : all[i].toString();
        return lines(s);
    }

    private static Transferable items(JTree tree) {
        TreePath[] all = tree.getSelectionPaths();
        if(all == null || all.length == 0) return null;
        // (from top to bottom)
        int[] rows = new int[all.length];
        for(int i = 0; i < rows.length; i++) rows[i] = tree.getRowForPath(all[i]);
        Arrays.sort(rows);
        String[] s = new String[all.length];
        for(int i = 0; i < s.length; i++) {
            TreePath p = rows[i] < 0 ? all[i] : tree.getPathForRow(rows[i]);
            Object node = p.getLastPathComponent();
            s[i] = tree.convertValueToText(node, true, tree.isExpanded(p), tree.getModel().isLeaf(node), rows[i], false);
        }
        return lines(s);
    }

    private static Transferable items(JTable table) {
        if(!table.getRowSelectionAllowed() && !table.getColumnSelectionAllowed()) return null;
        int[] rows = table.getSelectedRows(), columns = table.getSelectedColumns();
        if(!table.getRowSelectionAllowed()) rows = numbers(table.getRowCount());
        if(!table.getColumnSelectionAllowed()) columns = numbers(table.getColumnCount());
        if(rows.length == 0 || columns.length == 0) return null;
        StringBuffer plain = new StringBuffer(), html = new StringBuffer("<html>\n<body>\n<table>\n");
        for(int i = 0; i < rows.length; i++) {
            if(i > 0) plain.append('\n');
            html.append("<tr>\n");
            for(int j = 0; j < columns.length; j++) {
                Object o = table.getValueAt(rows[i], columns[j]);
                String s = o == null ? "" : o.toString();
                if(j > 0) plain.append('\t');
                plain.append(s);
                html.append("  <td>").append(quote(s)).append("</td>\n");
            }
            html.append("</tr>\n");
        }
        return new TextData(plain.toString(), html + "</table>\n</body>\n</html>");
    }

    private static int[] numbers(int n) {
        int[] all = new int[n];
        for(int i = 0; i < n; i++) all[i] = i;
        return all;
    }

    /* ----- JFileChooser ----- */

    /** The files of a JFileChooser can be dragged (or not) */
    public static void files(Container c, boolean drag) {
        for(int i = 0; i < c.getComponentCount(); i++) {
            Component k = c.getComponent(i);
            if(k instanceof JComboBox) continue;
            if(k instanceof JList) {
                ((JList)k).setTransferHandler(new Files());
                ((JList)k).setDragEnabled(drag);
            }
            else if(k instanceof JTable) {
                ((JTable)k).setTransferHandler(new Files());
                ((JTable)k).setDragEnabled(drag);
            }
            else if(k instanceof Container) files((Container)k, drag);
        }
    }

    private static final class Files extends TransferHandler implements UIResource, Transferable {
        private java.util.List all;

        public int getSourceActions(JComponent c) {
            return COPY;
        }

        protected Transferable createTransferable(JComponent c) {
            Object[] o;
            if(c instanceof JList) o = ((JList)c).getSelectedValues();
            else {
                int[] rows = ((JTable)c).getSelectedRows();
                o = new Object[rows.length];
                for(int i = 0; i < o.length; i++) o[i] = ((JTable)c).getValueAt(rows[i], 0);
            }
            Files f = new Files();
            f.all = new ArrayList();
            for(int i = 0; i < o.length; i++)
                if(o[i] instanceof File) f.all.add(o[i]);
            return f.all.isEmpty() ? null : f;
        }

        public DataFlavor[] getTransferDataFlavors() {
            return new DataFlavor[] { DataFlavor.javaFileListFlavor, DataFlavor.stringFlavor };
        }

        public boolean isDataFlavorSupported(DataFlavor f) {
            return DataFlavor.javaFileListFlavor.equals(f) || DataFlavor.stringFlavor.equals(f);
        }

        public Object getTransferData(DataFlavor f) throws UnsupportedFlavorException {
            if(DataFlavor.javaFileListFlavor.equals(f)) return new ArrayList(all);
            if(!DataFlavor.stringFlavor.equals(f)) throw new UnsupportedFlavorException(f);
            StringBuffer b = new StringBuffer();
            for(int i = 0; i < all.size(); i++) b.append(i > 0 ? "\n" : "").append(((File)all.get(i)).getPath());
            return b.toString();
        }
    }
}

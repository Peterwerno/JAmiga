import java.awt.*;
import java.awt.event.*;
import java.util.*;
import java.util.List;
import javax.swing.*;
import javax.swing.event.*;
import javax.swing.table.*;
import javax.swing.tree.*;

/**
 * The selection of a tree by rows, as a table with a tree in one column uses
 * it (the options of NetBeans), cell editors of the program, and the direction
 * in which scroll bars scroll. Same output as with the JDK, without a window.
 */
public class TreeTableTest {
    static int errors;
    static JTree tree;
    static Model model;

    static void check(String what, Object got, String expected) {
        boolean ok = expected.equals(String.valueOf(got));
        if(!ok) errors++;
        System.out.println((ok ? "ok   " : "FAIL ") + what + (ok ? "" : ": " + got + ", expected " + expected));
    }

    /** The class of all those tables: the rows of the tree are the table's */
    static class Model extends DefaultTreeSelectionModel implements ListSelectionListener {
        boolean busy;
        Model() { listSelectionModel.addListSelectionListener(this); }
        ListSelectionModel rows() { return listSelectionModel; }
        public void resetRowSelection() {
            if(busy) return;
            busy = true;
            try { super.resetRowSelection(); }
            finally { busy = false; }
        }
        public void valueChanged(ListSelectionEvent e) {
            if(busy) return;
            busy = true;
            try {
                int min = listSelectionModel.getMinSelectionIndex(), max = listSelectionModel.getMaxSelectionIndex();
                clearSelection();
                if(min < 0) return;
                for(int i = min; i <= max; i++)
                    if(listSelectionModel.isSelectedIndex(i)) addSelectionPath(tree.getPathForRow(i));
            }
            finally { busy = false; }
        }
    }

    static void press(JTable t, int row, int column) {
        Rectangle r = t.getCellRect(row, column, true);
        for(int id = MouseEvent.MOUSE_PRESSED; id <= MouseEvent.MOUSE_RELEASED; id++)
            t.dispatchEvent(new MouseEvent(t, id, 0, InputEvent.BUTTON1_MASK, r.x + 5, r.y + 5, 1, false, MouseEvent.BUTTON1));
    }

    static String rows() {
        StringBuffer b = new StringBuffer();
        ListSelectionModel l = model.rows();
        for(int i = 0; i < 20; i++) if(l.isSelectedIndex(i)) b.append(i).append(' ');
        return b.toString().trim();
    }

    static String paths() {
        TreePath[] p = tree.getSelectionPaths();
        List l = new ArrayList();
        for(int i = 0; p != null && i < p.length; i++) l.add(p[i].getLastPathComponent().toString());
        Collections.sort(l);
        return l.toString();
    }

    /** As the sheet of Jeppers: the same distances for both directions */
    static class Sheet extends JPanel implements Scrollable {
        public Dimension getPreferredSize() { return new Dimension(1000, 1000); }
        public Dimension getPreferredScrollableViewportSize() { return new Dimension(100, 100); }
        public int getScrollableUnitIncrement(Rectangle r, int orientation, int direction) { return 20; }
        public int getScrollableBlockIncrement(Rectangle r, int orientation, int direction) { return 80; }
        public boolean getScrollableTracksViewportWidth() { return false; }
        public boolean getScrollableTracksViewportHeight() { return false; }
    }

    static void layout(Container c) {
        c.doLayout();
        Component[] all = c.getComponents();
        for(int i = 0; i < all.length; i++) if(all[i] instanceof Container) layout((Container)all[i]);
    }

    /** What moves the bar, and where it went: + down or right, - up or left */
    static String move(JScrollBar bar, String action, JComponent source) {
        int old = bar.getValue();
        if(action.startsWith("arrow")) {
            boolean first = action.endsWith("-"), upright = bar.getOrientation() == JScrollBar.VERTICAL;
            Component button = null;
            Component[] all = bar.getComponents();
            for(int i = 0; i < all.length; i++) {
                int at = upright ? all[i].getY() : all[i].getX();
                int best = button == null ? 0 : upright ? button.getY() : button.getX();
                if(all[i] instanceof JButton && (button == null || (first ? at < best : at > best))) button = all[i];
            }
            for(int id = MouseEvent.MOUSE_PRESSED; id <= MouseEvent.MOUSE_RELEASED; id++)
                button.dispatchEvent(new MouseEvent(button, id, 0, InputEvent.BUTTON1_MASK, 3, 3, 1, false, MouseEvent.BUTTON1));
        }
        else source.getActionMap().get(action).actionPerformed(new ActionEvent(source, ActionEvent.ACTION_PERFORMED, action));
        int now = bar.getValue();
        return now > old ? "+" : now < old ? "-" : "0";
    }

    static void scroll(String name, JComponent view, boolean horizontal) {
        JScrollPane pane = new JScrollPane(view, JScrollPane.VERTICAL_SCROLLBAR_ALWAYS, JScrollPane.HORIZONTAL_SCROLLBAR_ALWAYS);
        pane.setSize(150, 150);
        layout(pane);
        for(int i = 0; i < (horizontal ? 2 : 1); i++) {
            JScrollBar bar = i == 0 ? pane.getVerticalScrollBar() : pane.getHorizontalScrollBar();
            bar.setValue(300);
            String s = move(bar, "arrow-", null) + move(bar, "arrow+", null)
                + move(bar, "negativeUnitIncrement", bar) + move(bar, "positiveUnitIncrement", bar)
                + move(bar, "negativeBlockIncrement", bar) + move(bar, "positiveBlockIncrement", bar)
                + move(bar, i == 0 ? "unitScrollUp" : "unitScrollLeft", pane)
                + move(bar, i == 0 ? "unitScrollDown" : "unitScrollRight", pane)
                + move(bar, i == 0 ? "scrollUp" : "scrollLeft", pane)
                + move(bar, i == 0 ? "scrollDown" : "scrollRight", pane)
                + (bar.getUnitIncrement(-1) > 0) + (bar.getBlockIncrement(-1) > 0);
            check(name + (i == 0 ? " up and down" : " left and right"), s, "-+-+-+-+-+truetrue");
        }
    }

    static void scrolling() {
        scroll("sheet", new Sheet(), true);
        JPanel panel = new JPanel();
        panel.setPreferredSize(new Dimension(1000, 1000));
        scroll("panel", panel, true);
        StringBuffer b = new StringBuffer();
        String[] lines = new String[100];
        DefaultMutableTreeNode root = new DefaultMutableTreeNode("root");
        for(int i = 0; i < lines.length; i++) {
            lines[i] = i + " a long line, a long line, a long line, a long line, a long line, a long line, a long line";
            b.append(lines[i]).append('\n');
            root.add(new DefaultMutableTreeNode(lines[i]));
        }
        scroll("text", new JTextArea(b.toString()), true);
        scroll("list", new JList(lines), false);
        scroll("tree", new JTree(root), true);
        JTable table = new JTable(100, 20);
        table.setAutoResizeMode(JTable.AUTO_RESIZE_OFF);
        scroll("table", table, true);
    }

    public static void main(String[] args) {
        try {
            test();
            scrolling();
        }
        catch(Throwable t) {
            t.printStackTrace(System.out);
            errors++;
        }
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
        System.exit(0);
    }

    static void test() {
        DefaultMutableTreeNode root = new DefaultMutableTreeNode("root");
        for(int i = 0; i < 3; i++) {
            DefaultMutableTreeNode n = new DefaultMutableTreeNode("n" + i);
            root.add(n);
            for(int j = 0; j < 2; j++) n.add(new DefaultMutableTreeNode("n" + i + j));
        }
        tree = new JTree(new DefaultTreeModel(root));
        model = new Model();
        tree.setSelectionModel(model);
        final JTable table = new JTable(4, 2);
        table.setSelectionModel(model.rows());
        check("nothing selected", rows() + paths(), "[]");

        tree.setSelectionRow(2);
        check("tree to rows", rows() + paths(), "2[n1]");
        check("table", "" + table.getSelectedRow(), "2");
        table.setRowSelectionInterval(1, 2);
        check("table to tree", rows() + paths(), "1 2[n0, n1]");
        table.setRowSelectionInterval(3, 3);
        check("one row", rows() + paths() + tree.getLeadSelectionRow(), "3[n2]3");

        tree.expandRow(1);
        check("opened above", rows() + paths() + tree.getLeadSelectionRow(), "5[n2]5");
        tree.collapseRow(1);
        check("closed above", rows() + paths() + tree.getLeadSelectionRow(), "3[n2]3");

        tree.addSelectionRow(1);
        check("added", rows() + paths(), "1 3[n0, n2]");
        model.removeSelectionPaths(new TreePath[] { tree.getPathForRow(1), tree.getPathForRow(2) });
        check("removed", rows() + paths(), "3[n2]");
        tree.setSelectionRows(new int[] { 0, 2, 3 });
        check("three", rows() + paths(), "0 2 3[n1, n2, root]");
        tree.clearSelection();
        check("cleared", rows() + paths(), "[]");
        check("selected row", "" + table.getSelectedRow(), "-1");

        // The program's own editor: it gets the press and decides
        final JTable own = new JTable(3, 2);
        final String[] seen = { "" };
        final boolean[] start = { false };
        final JTextField field = new JTextField();
        field.addMouseListener(new MouseAdapter() {
            public void mousePressed(MouseEvent e) { seen[0] += " field"; }
        });
        class Editor extends DefaultCellEditor {
            Editor() { super(field); }
            public boolean isCellEditable(EventObject e) {
                seen[0] += e instanceof MouseEvent ? "press" : "" + e;
                return start[0];
            }
        }
        own.setDefaultEditor(Object.class, new Editor());
        own.getAccessibleContext().setAccessibleName("own");    // (its listener looked for cell -1)
        own.setSize(own.getPreferredSize());
        own.doLayout();
        press(own, 1, 0);
        check("editor refuses", seen[0] + own.isEditing() + own.getSelectedRow(), "pressfalse1");
        seen[0] = "";
        start[0] = true;
        press(own, 2, 1);
        check("editor starts", seen[0] + own.isEditing() + own.getEditingRow() + own.getSelectedRow(), "press fieldtrue22");
        field.setText("new");
        own.getCellEditor().stopCellEditing();
        check("value", own.getValueAt(2, 1) + " " + own.isEditing() + " " + own.getCellEditor(), "new false null");
        seen[0] = "";
        check("without the mouse", own.editCellAt(0, 0) + seen[0] + own.isEditing(), "truenulltrue");
        own.getCellEditor().cancelCellEditing();
        check("cancelled", own.getValueAt(0, 0) + " " + own.isEditing(), "null false");

        // All data are new: the table gets its new size, nothing is selected
        final int[] count = { 2 };
        AbstractTableModel data = new AbstractTableModel() {
            public int getRowCount() { return count[0]; }
            public int getColumnCount() { return 1; }
            public Object getValueAt(int row, int column) { return "x"; }
        };
        JTable grows = new JTable(data);
        grows.setRowSelectionInterval(1, 1);
        count[0] = 5;
        data.fireTableDataChanged();
        check("new data", grows.getSelectedRowCount() + " " + grows.getPreferredSize().height / grows.getRowHeight(), "0 5");
    }
}

import java.awt.*;
import java.awt.event.*;
import javax.swing.*;
import javax.swing.plaf.basic.BasicFileChooserUI;

/**
 * Types into text fields of Swing on an (emulated) Amiga, with the events
 * that IntuiWindowPeer makes, and compares the text. Then opens windows that
 * are larger than the screen.
 *
 * Usage: java -cp test/ KeyTest
 */
public class KeyTest {
    static int errors;

    static void check(String name, boolean ok) {
        System.out.println((ok ? "ok    " : "WRONG ") + name);
        if(!ok) errors++;
    }

    /** One key: characters without a key code of their own have VK_UNDEFINED */
    static void type(Component c, char ch) {
        int vk = ch >= 'a' && ch <= 'z' ? ch - 'a' + KeyEvent.VK_A : KeyEvent.VK_UNDEFINED;
        long when = System.currentTimeMillis();
        c.dispatchEvent(new KeyEvent(c, KeyEvent.KEY_PRESSED, when, 0, vk, ch));
        c.dispatchEvent(new KeyEvent(c, KeyEvent.KEY_TYPED, when, 0, KeyEvent.VK_UNDEFINED, ch));
        c.dispatchEvent(new KeyEvent(c, KeyEvent.KEY_RELEASED, when, 0, vk, ch));
    }

    static void type(String name, JTextField f) {
        String s = "a+b-=(\u00e4\u00df)z";
        f.setText("");
        try {
            for(int i = 0; i < s.length(); i++) type(f, s.charAt(i));
        }
        catch(RuntimeException e) {
            e.printStackTrace();
        }
        if(!s.equals(f.getText())) System.out.println("'" + f.getText() + "'");
        check(name, s.equals(f.getText()));
    }

    static void run() {
        JFrame frame = new JFrame("KeyTest");
        JPanel panel = new JPanel(null);
        frame.getContentPane().add(panel);
        frame.setSize(300, 100);
        frame.setVisible(true);

        // Like the editor of a table: added later, only itself validated
        JTextField f = new JTextField();
        f.setBounds(10, 10, 200, 20);
        panel.add(f);
        f.validate();
        check("added to a visible window, is showing", f.isShowing());
        type("typing", f);

        // The old UI must not listen any more
        f.updateUI();
        f.updateUI();
        type("typing after updateUI()", f);
        panel.remove(f);
        check("removed, not showing", !f.isShowing());
        panel.add(f);
        check("added again, is showing", f.isShowing());

        JTable table = new JTable(3, 3);
        table.setBounds(0, 0, 200, 60);
        panel.add(table);
        check("edit a cell", table.editCellAt(1, 1));
        JTextField editor = (JTextField)table.getEditorComponent();
        check("editor is showing", editor.isShowing());
        type("typing in a cell", editor);
        table.getCellEditor().stopCellEditing();
        check("value of the cell", "a+b-=(\u00e4\u00df)z".equals(table.getValueAt(1, 1)));
        frame.dispose();
    }

    /** A text field with a document of its own */
    static class OwnField extends JTextField {
        int made;

        protected javax.swing.text.Document createDefaultModel() {
            made++;
            return super.createDefaultModel();
        }
    }

    /** Things that Swing makes only when they are needed */
    static void onDemand() {
        final StringBuffer got = new StringBuffer();
        ActionListener l = new ActionListener() {
            public void actionPerformed(ActionEvent e) {
                got.append(e.getActionCommand()).append(' ');
            }
        };
        JFrame frame = new JFrame("KeyTest");
        JMenuBar bar = new JMenuBar();
        JMenu menu = new JMenu("File");
        menu.add(new JMenuItem("Open"));
        bar.add(menu);
        frame.setJMenuBar(bar);
        JTextField field = new JTextField(10);
        JButton ok = new JButton("OK");
        ok.addActionListener(l);
        JLabel plain = new JLabel("a < b");
        JLabel html = new JLabel("<html>a<br>b<br>c</html>");
        Object[][] data = { { "a", Boolean.TRUE, new Integer(1) }, { "b", Boolean.FALSE, new Integer(2) } };
        JTable table = new JTable(new javax.swing.table.DefaultTableModel(data, new Object[] { "S", "B", "N" }) {
            public Class getColumnClass(int column) {
                return column == 1 ? Boolean.class : column == 2 ? Number.class : String.class;
            }
        });
        frame.getContentPane().setLayout(new FlowLayout());
        frame.getContentPane().add(field);
        frame.getContentPane().add(ok);
        frame.getContentPane().add(plain);
        frame.getContentPane().add(html);
        frame.getContentPane().add(table);
        frame.getRootPane().setDefaultButton(ok);
        frame.pack();
        frame.setVisible(true);

        check("HTML in a label has its lines", html.getHeight() > 2 * plain.getHeight());
        long when = System.currentTimeMillis();
        ok.dispatchEvent(new FocusEvent(ok, FocusEvent.FOCUS_GAINED));
        ok.dispatchEvent(new KeyEvent(ok, KeyEvent.KEY_PRESSED, when, 0, KeyEvent.VK_SPACE, ' '));
        ok.dispatchEvent(new KeyEvent(ok, KeyEvent.KEY_RELEASED, when, 0, KeyEvent.VK_SPACE, ' '));
        check("space presses a button: " + got, got.toString().equals("OK "));

        OwnField own = new OwnField();
        check("one document for each text field: " + own.made, own.made == 1 && own.getDocument() != null);

        check("editor of a Boolean", table.getDefaultEditor(Boolean.class).getTableCellEditorComponent(table,
              Boolean.TRUE, false, 0, 1) instanceof JCheckBox);
        check("renderer of a Boolean", table.prepareRenderer(table.getCellRenderer(0, 1), 0, 1) instanceof JCheckBox);
        Component number = table.prepareRenderer(table.getCellRenderer(0, 2), 0, 2);
        check("renderer of a number", number instanceof JLabel
              && ((JLabel)number).getHorizontalAlignment() == SwingConstants.RIGHT);
        javax.swing.table.TableCellRenderer mine = new javax.swing.table.DefaultTableCellRenderer();
        table.setDefaultRenderer(String.class, mine);
        table.updateUI();
        check("own renderer stays", table.getDefaultRenderer(String.class) == mine);

        // The size kept while a window is laid out must not be used later
        int width = plain.getPreferredSize().width;
        plain.setText("a much longer text");
        frame.validate();
        check("new text, new size", plain.getPreferredSize().width > width && plain.getWidth() > width);

        MenuSelectionManager m = MenuSelectionManager.defaultManager();
        JPopupMenu popup = menu.getPopupMenu();
        m.setSelectedPath(new MenuElement[] { bar, menu, popup });
        check("menu opens", popup.isVisible());
        m.clearSelectedPath();
        check("menu closes", !popup.isVisible() && m.getSelectedPath().length == 0);
        frame.dispose();
    }

    static JFrame packed(Component content) {
        JFrame frame = new JFrame("KeyTest");
        frame.getContentPane().add(content);
        frame.pack();
        return frame;
    }

    static boolean fits(JFrame frame) {
        Dimension screen = frame.getToolkit().getScreenSize();
        return frame.getWidth() <= screen.width && frame.getHeight() <= screen.height;
    }

    static boolean scrolls(JFrame frame) {
        return SwingUtilities.getAncestorOfClass(JScrollPane.class, frame.getContentPane()) != null;
    }

    static void windows() {
        JPanel board = new JPanel(new GridLayout(50, 1));
        for(int i = 0; i < 50; i++) board.add(new JButton("Button " + i));
        JFrame frame = packed(board);
        check("large window fits on the screen", fits(frame));
        check("its content can be scrolled", scrolls(frame));
        check("the content has its full size", board.getHeight() >= board.getPreferredSize().height);
        board.removeAll();
        board.setLayout(new FlowLayout());
        board.add(new JLabel("small"));
        frame.pack();
        check("small after the next pack()", fits(frame) && !scrolls(frame));
        check("content is in the window", SwingUtilities.getWindowAncestor(board) == frame);
        frame.dispose();

        // Can be smaller: no second scroll bar
        JTable table = new JTable(100, 3);
        JScrollPane pane = new JScrollPane(table);
        pane.setPreferredSize(new Dimension(300, 2000));
        frame = packed(pane);
        check("table in a large window", fits(frame) && !scrolls(frame));
        frame.dispose();
    }

    /** A command goes to the item, and to its menu only if the item has no listener */
    static void menus() {
        final StringBuffer got = new StringBuffer();
        ActionListener l = new ActionListener() {
            public void actionPerformed(ActionEvent e) {
                got.append(((MenuItem)e.getSource()).getLabel()).append(':').append(e.getActionCommand()).append(' ');
            }
        };
        Menu menu = new Menu("File");
        MenuItem open = new MenuItem("Open"), close = new MenuItem("Close");
        menu.add(open);
        menu.add(close);
        menu.addActionListener(l);
        open.addActionListener(l);
        open.dispatchEvent(new ActionEvent(open, ActionEvent.ACTION_PERFORMED, "Open"));
        close.dispatchEvent(new ActionEvent(close, ActionEvent.ACTION_PERFORMED, "Close"));
        check("each menu command once: " + got, got.toString().equals("Open:Open File:Close "));
    }

    static java.io.File chosen;

    /** Presses the button for opening or saving */
    static java.io.File approve(JFileChooser c, java.io.File selected, String name) {
        BasicFileChooserUI ui = (BasicFileChooserUI)c.getUI();
        chosen = null;
        c.setSelectedFile(null);
        c.setSelectedFile(selected);
        if(name != null) ui.setFileName(name);
        ui.getApproveSelectionAction().actionPerformed(new ActionEvent(c, 0, ""));
        return chosen;
    }

    /** The file dialog of Swing: which file the program gets */
    /** What GanttProject, FreeMind and jEdit need */
    static void trees() {
        final javax.swing.tree.DefaultMutableTreeNode root = new javax.swing.tree.DefaultMutableTreeNode("root");
        final javax.swing.tree.DefaultTreeModel model = new javax.swing.tree.DefaultTreeModel(root);
        JTree tree = new JTree(model);
        tree.setRootVisible(false);
        tree.setRowHeight(20);
        JFrame frame = new JFrame("KeyTest");
        frame.getContentPane().add(new JScrollPane(tree));
        frame.setSize(200, 120);
        frame.setVisible(true);
        SwingUtilities.updateComponentTreeUI(tree);
        javax.swing.tree.DefaultMutableTreeNode a = new javax.swing.tree.DefaultMutableTreeNode("a");
        javax.swing.tree.DefaultMutableTreeNode b = new javax.swing.tree.DefaultMutableTreeNode("b");
        model.insertNodeInto(a, root, 0);
        model.insertNodeInto(b, a, 0);
        check("tree after a change of the look: " + tree.getRowCount(), tree.getRowCount() == 1);
        tree.scrollPathToVisible(new javax.swing.tree.TreePath(b.getPath()));
        check("scrollPathToVisible() opens the path: " + tree.getRowCount(), tree.getRowCount() == 2);
        Rectangle r = tree.getPathBounds(new javax.swing.tree.TreePath(b.getPath()));
        check("setRowHeight(): " + r, r != null && r.height == 20 && r.y == 20);
        // The editor of the program gives the value, also with a new look, and
        // the node that was edited gets it, not the one selected by then
        final JTextField field = new JTextField();
        tree.setEditable(true);
        tree.setCellEditor(new javax.swing.tree.DefaultTreeCellEditor(tree,
            new javax.swing.tree.DefaultTreeCellRenderer(), new DefaultCellEditor(field) {
                public Object getCellEditorValue() { return new Integer(field.getText().length()); }
            }));
        SwingUtilities.updateComponentTreeUI(tree);
        javax.swing.tree.TreePath edited = new javax.swing.tree.TreePath(b.getPath());
        tree.setSelectionPath(edited);
        tree.startEditingAtPath(edited);
        boolean editing = tree.isEditing();
        String first = field.getText();
        field.setText("four");
        tree.stopEditing();
        check("a tree asks the editor of the program: " + editing + ", " + first + ", " + b.getUserObject(),
            editing && first.equals("b") && new Integer(4).equals(b.getUserObject()));
        tree.startEditingAtPath(edited);
        field.setText("lost");
        tree.setSelectionRow(0);
        check("another selection ends the editing: " + a.getUserObject() + ", " + b.getUserObject(),
            !tree.isEditing() && "a".equals(a.getUserObject()) && new Integer(4).equals(b.getUserObject()));
        tree.setCellEditor(null);
        tree.setSelectionPath(edited);
        tree.startEditingAtPath(edited);
        check("a tree has an editor of its own: " + tree.isEditing(), tree.isEditing());
        tree.stopEditing();
        check("which gives a text: " + b.getUserObject(), "4".equals(b.getUserObject()));
        tree.setEditable(false);
        // The height of the rows is found out while the size is added up
        for(int i = 0; i < 20; i++) model.insertNodeInto(new javax.swing.tree.DefaultMutableTreeNode("n" + i), root, i);
        tree.setRowHeight(0);
        SwingUtilities.updateComponentTreeUI(tree);
        tree.setModel(new javax.swing.tree.DefaultTreeModel(root));
        Dimension d = tree.getPreferredSize();
        check("size of a tree: " + d, d.width > 0 && d.height > 0 && d.equals(tree.getPreferredSize()));
        tree.setSelectionRow(1);
        tree.clearSelection();
        check("clearSelection()", tree.getSelectionCount() == 0);

        Action action = new AbstractAction("x") {
            public void actionPerformed(ActionEvent e) {}
        };
        JMenuItem item = new JMenu("m").add(action);
        KeyStroke f2 = KeyStroke.getKeyStroke("F2");
        item.setAccelerator(f2);
        action.setEnabled(false);
        check("key of a menu item stays", f2.equals(item.getAccelerator()) && !item.isEnabled());

        // The focus comes when the component is gone
        final StringBuffer commands = new StringBuffer();
        JTextField address = new JTextField("text");
        address.addActionListener(new ActionListener() {
            public void actionPerformed(ActionEvent e) { commands.append(e.getActionCommand()).append(' '); }
        });
        address.postActionEvent();
        Action accept = address.getActionMap().get(JTextField.notifyAction);
        accept.actionPerformed(new ActionEvent(address, ActionEvent.ACTION_PERFORMED, null));
        address.setActionCommand("open");
        address.postActionEvent();
        accept.actionPerformed(new ActionEvent(address, ActionEvent.ACTION_PERFORMED, null));
        check("commands of a text field: " + commands, commands.toString().equals("text text open open "));

        JTextField gone = new JTextField();
        KeyboardFocusManager.getCurrentKeyboardFocusManager().dispatchEvent(
            new FocusEvent(gone, FocusEvent.FOCUS_GAINED));
        check("focus of a removed component", true);

        JToolTip tip = new JToolTip();
        tip.setTipText("ab<br>ab");
        int one = tip.getPreferredSize().height;
        tip.setTipText("<html>ab<br>ab<br>ab</html>");
        check("HTML in a tool tip", tip.getPreferredSize().height > 2 * one);
        frame.dispose();
    }

    static void files() throws java.io.IOException {
        java.io.File dir = new java.io.File("keytest.dir").getAbsoluteFile();
        java.io.File sub = new java.io.File(dir, "drawer");
        java.io.File file = new java.io.File(dir, "file.txt");
        sub.mkdirs();
        new java.io.FileOutputStream(file).close();
        final JFileChooser c = new JFileChooser(dir);
        c.addActionListener(new ActionListener() {
            public void actionPerformed(ActionEvent e) {
                if(JFileChooser.APPROVE_SELECTION.equals(e.getActionCommand())) chosen = c.getSelectedFile();
            }
        });
        check("open a file", file.equals(approve(c, file, null)));
        check("a typed name instead of the selected file", new java.io.File(dir, "new.txt").equals(approve(c, file, "new.txt")));
        check("a typed name, nothing selected", new java.io.File(dir, "new.txt").equals(approve(c, null, "new.txt")));
        check("a drawer is opened", approve(c, sub, null) == null && sub.equals(c.getCurrentDirectory()));
        c.setCurrentDirectory(dir);
        c.setFileSelectionMode(JFileChooser.FILES_AND_DIRECTORIES);
        check("a drawer is the answer", sub.equals(approve(c, sub, null)) && dir.equals(c.getCurrentDirectory()));
        c.setFileSelectionMode(JFileChooser.DIRECTORIES_ONLY);
        check("only drawers", sub.equals(approve(c, sub, sub.getPath())));
        file.delete();
        sub.delete();
        dir.delete();
    }

    public static void main(String[] args) throws Exception {
        SwingUtilities.invokeAndWait(new Runnable() {
            public void run() {
                try {
                    KeyTest.run();
                    onDemand();
                    windows();
                    menus();
                    trees();
                    files();
                }
                catch(Exception e) {
                    e.printStackTrace();
                    check("no exception", false);
                }
            }
        });
        System.out.println(errors == 0 ? "ALL OK" : errors + " errors");
        System.exit(0);
    }
}

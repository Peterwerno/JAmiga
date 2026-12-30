/*
 * Adressen.java - JAmiga example: an address book with Swing
 *
 * A table with the addresses, a form for the chosen one and a menu to load
 * and save. The file is text: one line per address, the fields with tabs in
 * between.
 *
 * Usage: Adressen [file]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.util.Vector;
import javax.swing.*;
import javax.swing.event.*;
import javax.swing.table.AbstractTableModel;

public class Adressen extends JFrame implements ActionListener, ListSelectionListener {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Adressen");
    static final String[] FIELDS = { T.get("name"), T.get("street"), T.get("town"), T.get("phone") };

    /** The addresses, each one a String[] with FIELDS.length texts */
    final Vector rows = new Vector();
    final Model model = new Model();
    final JTable table = new JTable(model) {
        /** Fills the window; wider columns get a scroll bar */
        public boolean getScrollableTracksViewportWidth() {
            return getParent() != null && getPreferredSize().width <= getParent().getWidth();
        }
    };
    final JTextField[] fields = new JTextField[FIELDS.length];
    final JTextField search = new JTextField(12);
    final JLabel status = new JLabel(" ");
    final JButton delete = button(T.get("delete"), "delete");
    File file;
    boolean changed;

    class Model extends AbstractTableModel {
        public int getRowCount() {
            return rows.size();
        }

        public int getColumnCount() {
            return FIELDS.length;
        }

        public String getColumnName(int column) {
            return FIELDS[column];
        }

        public Object getValueAt(int row, int column) {
            return ((String[])rows.elementAt(row))[column];
        }
    }

    Adressen(String name) {
        super(T.get("title"));
        setDefaultCloseOperation(DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                quit();
            }
        });

        JMenu project = new JMenu(T.get("project"));
        project.setMnemonic('P');
        project.add(item(T.get("new"), 'N', "clear"));
        project.add(item(T.get("open"), 'O', "open"));
        project.add(item(T.get("saveMenu"), 'S', "save"));
        project.add(item(T.get("saveAsMenu"), 0, "saveas"));
        project.addSeparator();
        project.add(item(T.get("quit"), 'Q', "quit"));
        JMenu help = new JMenu(T.get("help"));
        help.add(item(T.get("about"), 0, "about"));
        JMenuBar bar = new JMenuBar();
        bar.add(project);
        bar.add(help);
        setJMenuBar(bar);

        JPanel top = new JPanel(new FlowLayout(FlowLayout.LEFT, 4, 2));
        top.add(new JLabel(T.get("search")));
        search.addActionListener(this);
        search.setActionCommand("search");
        search.setToolTipText(T.get("searchTip"));
        top.add(search);
        top.add(button(T.get("next"), "search"));

        table.setAutoResizeMode(JTable.AUTO_RESIZE_OFF);
        table.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
        table.setRowHeight(table.getFontMetrics(table.getFont()).getHeight() + 2);
        table.getSelectionModel().addListSelectionListener(this);

        JPanel form = new JPanel(new GridBagLayout());
        GridBagConstraints c = new GridBagConstraints();
        c.insets = new Insets(1, 4, 1, 4);
        c.fill = GridBagConstraints.HORIZONTAL;
        for(int i = 0; i < FIELDS.length; i++) {
            fields[i] = new JTextField(16);
            c.gridy = i / 2;
            c.weightx = 0;
            form.add(new JLabel(FIELDS[i]), c);
            c.weightx = 1;
            form.add(fields[i], c);
        }
        JPanel buttons = new JPanel(new FlowLayout(FlowLayout.LEFT, 4, 2));
        buttons.add(button(T.get("add"), "add"));
        buttons.add(button(T.get("change"), "change"));
        buttons.add(delete);
        buttons.add(status);

        JPanel bottom = new JPanel(new BorderLayout());
        bottom.add(form, BorderLayout.CENTER);
        bottom.add(buttons, BorderLayout.SOUTH);
        Container pane = getContentPane();
        pane.add(top, BorderLayout.NORTH);
        pane.add(new JScrollPane(table), BorderLayout.CENTER);
        pane.add(bottom, BorderLayout.SOUTH);

        if(name != null) load(new File(name));
        show(-1);
    }

    JButton button(String label, String command) {
        JButton b = new JButton(label);
        b.setActionCommand(command);
        b.addActionListener(this);
        return b;
    }

    JMenuItem item(String label, int key, String command) {
        JMenuItem i = new JMenuItem(label);
        if(key != 0) i.setAccelerator(KeyStroke.getKeyStroke(key, InputEvent.CTRL_MASK));
        i.setActionCommand(command);
        i.addActionListener(this);
        return i;
    }

    /* ----- the table and the form ----- */

    public void valueChanged(ListSelectionEvent e) {
        if(!e.getValueIsAdjusting()) show(table.getSelectedRow());
    }

    /** Puts an address into the form, -1: none */
    void show(int row) {
        boolean one = row >= 0 && row < rows.size();
        for(int i = 0; i < FIELDS.length; i++) fields[i].setText(one ? ((String[])rows.elementAt(row))[i] : "");
        delete.setEnabled(one);
        status.setText(rows.size() == 1 ? T.get("one") : T.get("many", "" + rows.size()));
    }

    void select(int row) {
        if(row < 0) table.clearSelection();
        else {
            table.setRowSelectionInterval(row, row);
            table.scrollRectToVisible(table.getCellRect(row, 0, true));
        }
        show(row);
    }

    String[] form() {
        String[] a = new String[FIELDS.length];
        for(int i = 0; i < a.length; i++) a[i] = fields[i].getText().replace('\t', ' ').trim();
        return a;
    }

    void search() {
        String s = search.getText().toLowerCase();
        int n = rows.size(), start = table.getSelectedRow() + 1;
        for(int i = 0; i < n; i++) {
            int row = (start + i) % n;
            String[] a = (String[])rows.elementAt(row);
            for(int k = 0; k < a.length; k++)
                if(a[k].toLowerCase().indexOf(s) >= 0) {
                    select(row);
                    return;
                }
        }
        status.setText(T.get("notFound"));
    }

    /* ----- files ----- */

    void load(File f) {
        Vector v = new Vector();
        try {
            BufferedReader in = new BufferedReader(new FileReader(f));
            try {
                String line;
                while((line = in.readLine()) != null) {
                    if(line.length() == 0) continue;
                    String[] a = new String[FIELDS.length];
                    int from = 0;
                    for(int i = 0; i < a.length; i++) {
                        int to = line.indexOf('\t', from);
                        if(to < 0) to = line.length();
                        a[i] = line.substring(from, to);
                        from = Math.min(line.length(), to + 1);
                    }
                    v.addElement(a);
                }
            }
            finally {
                in.close();
            }
        }
        catch(IOException e) {
            error(T.get("cannotRead", f.getName()));
            return;
        }
        rows.removeAllElements();
        rows.addAll(v);
        loaded(f);
    }

    void loaded(File f) {
        file = f;
        changed = false;
        setTitle(f == null ? T.get("title") : T.get("title") + ": " + f.getName());
        table.clearSelection();
        model.fireTableDataChanged();
        show(-1);
    }

    /** Saves the addresses, asks for a name if there is none */
    boolean save(boolean ask) {
        File f = file;
        if(f == null || ask) {
            JFileChooser chooser = new JFileChooser(f != null ? f.getAbsoluteFile().getParentFile() : new File("").getAbsoluteFile());
            if(chooser.showSaveDialog(this) != JFileChooser.APPROVE_OPTION) return false;
            f = chooser.getSelectedFile();
        }
        try {
            PrintWriter out = new PrintWriter(new BufferedWriter(new FileWriter(f)));
            for(int i = 0; i < rows.size(); i++) {
                String[] a = (String[])rows.elementAt(i);
                StringBuffer line = new StringBuffer(a[0]);
                for(int k = 1; k < a.length; k++) line.append('\t').append(a[k]);
                out.println(line);
            }
            out.close();
            if(out.checkError()) throw new IOException();
        }
        catch(IOException e) {
            error(T.get("cannotWrite", f.getName()));
            return false;
        }
        file = f;
        changed = false;
        setTitle(T.get("title") + ": " + f.getName());
        status.setText(T.get("savedNow"));
        return true;
    }

    /** Asks about changes that are not saved: may they go? */
    boolean finished() {
        if(!changed) return true;
        int answer = JOptionPane.showConfirmDialog(this, T.get("saveChanges"), T.get("title"), JOptionPane.YES_NO_CANCEL_OPTION);
        if(answer == JOptionPane.YES_OPTION) return save(false);
        return answer == JOptionPane.NO_OPTION;
    }

    void error(String text) {
        JOptionPane.showMessageDialog(this, text, T.get("title"), JOptionPane.ERROR_MESSAGE);
    }

    void quit() {
        if(finished()) System.exit(0);
    }

    /* ----- buttons and menu ----- */

    public void actionPerformed(ActionEvent e) {
        String c = e.getActionCommand();
        int row = table.getSelectedRow();
        if(c.equals("search")) search();
        else if(c.equals("add")) {
            rows.addElement(form());
            changed = true;
            model.fireTableRowsInserted(rows.size() - 1, rows.size() - 1);
            select(rows.size() - 1);
        }
        else if(c.equals("change")) {
            if(row < 0) return;
            rows.setElementAt(form(), row);
            changed = true;
            model.fireTableRowsUpdated(row, row);
        }
        else if(c.equals("delete")) {
            if(row < 0) return;
            table.clearSelection();
            rows.removeElementAt(row);
            changed = true;
            model.fireTableRowsDeleted(row, row);
            show(-1);
        }
        else if(c.equals("clear")) {
            if(!finished()) return;
            rows.removeAllElements();
            loaded(null);
        }
        else if(c.equals("open")) {
            if(!finished()) return;
            JFileChooser chooser = new JFileChooser(file != null ? file.getAbsoluteFile().getParentFile() : new File("").getAbsoluteFile());
            if(chooser.showOpenDialog(this) == JFileChooser.APPROVE_OPTION) load(chooser.getSelectedFile());
        }
        else if(c.equals("save")) save(false);
        else if(c.equals("saveas")) save(true);
        else if(c.equals("about"))
            JOptionPane.showMessageDialog(this, T.get("title") + "\n" + T.get("example"), T.get("aboutTitle"), JOptionPane.INFORMATION_MESSAGE);
        else if(c.equals("quit")) quit();
    }

    public static void main(String[] args) {
        Adressen a = new Adressen(args.length > 0 ? args[0] : null);
        a.setSize(480, 220);
        a.setVisible(true);
    }
}

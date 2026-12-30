/*
 * Zeichenbrett.java - JAmiga example: a small drawing program
 *
 * Shows three parts of AWT: the sheet is larger than the window and lies
 * in a ScrollPane, the right mouse button opens a PopupMenu with colours
 * and pens, and FileDialog chooses the file to load or save. Pictures are
 * text files (*.bild): one line per stroke with colour, width and points.
 *
 * Usage: Zeichenbrett [file.bild]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.util.StringTokenizer;
import java.util.Vector;

public class Zeichenbrett extends Frame implements ActionListener, ItemListener {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Zeichenbrett");
    static final String[] COLOR_NAMES = { T.get("black"), T.get("blue"), T.get("white") };
    static final Color[] COLORS = { Color.black, Color.blue, Color.white };
    static final String[] PEN_NAMES = T.list("pens");
    static final int[] PENS = { 1, 3, 6 };
    static final String SUFFIX = ".bild";

    final Sheet sheet = new Sheet();
    final Label status = new Label();
    final PopupMenu popup = new PopupMenu();
    final CheckboxMenuItem[] colors = new CheckboxMenuItem[COLORS.length];
    final CheckboxMenuItem[] pens = new CheckboxMenuItem[PENS.length];
    final CheckboxMenuItem grid = new CheckboxMenuItem(T.get("grid"));
    final MenuItem undo = item(T.get("undo"), 0, "undo");
    final MenuItem clear = item(T.get("clearAll"), 0, "new");
    String dir, name;

    /** A line drawn with the button held down */
    static class Stroke {
        int color, pen, n;
        int[] x = new int[16], y = new int[16];
        int x1 = 32767, y1 = 32767, x2 = -1, y2 = -1;   // the box around it

        Stroke(int color, int pen) {
            this.color = color;
            this.pen = pen;
        }

        void add(int px, int py) {
            if (n == x.length) {
                int[] a = new int[2 * n], b = new int[2 * n];
                System.arraycopy(x, 0, a, 0, n);
                System.arraycopy(y, 0, b, 0, n);
                x = a;
                y = b;
            }
            x[n] = px;
            y[n++] = py;
            x1 = Math.min(x1, px);
            y1 = Math.min(y1, py);
            x2 = Math.max(x2, px + PENS[pen]);
            y2 = Math.max(y2, py + PENS[pen]);
        }

        /** Draws the part from a point on */
        void draw(Graphics g, int from) {
            g.setColor(COLORS[color]);
            int w = PENS[pen], h = (w + 1) / 2;         // pixels are upright
            if (n == 1) {
                g.fillRect(x[0], y[0], w, h);
                return;
            }
            for (int i = 0; i < w; i++)
                for (int k = 0; k < h; k++) {
                    if (i > 0 && i < w - 1 && k > 0 && k < h - 1) continue;
                    g.translate(i, k);
                    if (from == 0) g.drawPolyline(x, y, n);
                    else g.drawLine(x[from], y[from], x[n - 1], y[n - 1]);
                    g.translate(-i, -k);
                }
        }
    }

    /** The sheet of paper */
    class Sheet extends Canvas {
        final Vector strokes = new Vector();
        Stroke current;
        int color = 0, pen = 1;

        Sheet() {
            addMouseListener(new MouseAdapter() {
                public void mousePressed(MouseEvent e) {
                    if (e.isPopupTrigger()) {
                        undo.setEnabled(strokes.size() > 0);
                        clear.setEnabled(strokes.size() > 0);
                        popup.show(Sheet.this, e.getX(), e.getY());
                    }
                    else if ((e.getModifiers() & InputEvent.BUTTON1_MASK) != 0) {
                        current = new Stroke(color, pen);
                        strokes.addElement(current);
                        extend(e);
                    }
                }

                public void mouseReleased(MouseEvent e) {
                    if (current != null) showStatus();
                    current = null;
                }
            });
            addMouseMotionListener(new MouseMotionAdapter() {
                public void mouseDragged(MouseEvent e) {
                    if (current != null) extend(e);
                }
            });
        }

        void extend(MouseEvent e) {
            current.add(e.getX(), e.getY());
            Graphics g = getGraphics();
            if (g == null) return;
            current.draw(g, Math.max(0, current.n - 2));
            g.dispose();
        }

        public Dimension getPreferredSize() {
            return new Dimension(1000, 500);
        }

        public void paint(Graphics g) {
            Rectangle r = g.getClipBounds();        // only what is in sight
            int w = getSize().width, h = getSize().height;
            if (grid.getState()) {
                g.setColor(Color.blue);
                for (int x = r.x / 50 * 50; x < r.x + r.width; x += 50) g.drawLine(x, r.y, x, r.y + r.height - 1);
                for (int y = r.y / 25 * 25; y < r.y + r.height; y += 25) g.drawLine(r.x, y, r.x + r.width - 1, y);
            }
            g.setColor(Color.black);
            g.drawRect(0, 0, w - 1, h - 1);
            for (int i = 0; i < strokes.size(); i++) {
                Stroke s = (Stroke) strokes.elementAt(i);
                if (s.x1 < r.x + r.width && s.x2 >= r.x && s.y1 < r.y + r.height && s.y2 >= r.y) s.draw(g, 0);
            }
        }
    }

    public Zeichenbrett() {
        super(T.get("title"));
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });

        Menu project = new Menu(T.get("project"));
        project.add(item(T.get("new"), 'N', "new"));
        project.add(item(T.get("open"), 'O', "open"));
        project.add(item(T.get("saveAsMenu"), 'S', "save"));
        project.addSeparator();
        project.add(item(T.get("quit"), 'Q', "quit"));
        MenuBar mb = new MenuBar();
        mb.add(project);
        setMenuBar(mb);

        popup.add(choice(T.get("colour"), COLOR_NAMES, colors, sheet.color));
        popup.add(choice(T.get("pen"), PEN_NAMES, pens, sheet.pen));
        grid.addItemListener(this);
        popup.add(grid);
        popup.addSeparator();
        popup.add(undo);
        popup.add(clear);
        sheet.add(popup);

        ScrollPane pane = new ScrollPane();
        pane.setSize(460, 150);
        pane.add(sheet);
        pane.getHAdjustable().setUnitIncrement(20);
        pane.getVAdjustable().setUnitIncrement(10);
        add(pane, BorderLayout.CENTER);
        add(status, BorderLayout.SOUTH);
        showStatus();
        pack();
        setLocation(40, 16);
    }

    MenuItem item(String text, int key, String command) {
        MenuItem m = key == 0 ? new MenuItem(text) : new MenuItem(text, new MenuShortcut(key));
        m.setActionCommand(command);
        m.addActionListener(this);
        return m;
    }

    /** A submenu in which one item has the check mark */
    Menu choice(String title, String[] names, CheckboxMenuItem[] items, int chosen) {
        Menu m = new Menu(title);
        for (int i = 0; i < names.length; i++) {
            items[i] = new CheckboxMenuItem(names[i], i == chosen);
            items[i].addItemListener(this);
            m.add(items[i]);
        }
        return m;
    }

    void showStatus() {
        status.setText(T.get("status", name == null ? T.get("newPicture") : name, "" + sheet.strokes.size()));
    }

    public void actionPerformed(ActionEvent e) {
        String cmd = e.getActionCommand();
        if (cmd.equals("quit")) System.exit(0);
        else if (cmd.equals("open")) {
            File f = ask(T.get("openTitle"), FileDialog.LOAD);
            if (f != null) load(f);
        }
        else if (cmd.equals("save")) {
            File f = ask(T.get("saveTitle"), FileDialog.SAVE);
            if (f != null) save(f);
        }
        else {
            if (cmd.equals("undo")) {
                if (sheet.strokes.size() > 0) sheet.strokes.removeElementAt(sheet.strokes.size() - 1);
            }
            else {
                sheet.strokes.removeAllElements();
                name = null;
            }
            sheet.repaint();
            showStatus();
        }
    }

    public void itemStateChanged(ItemEvent e) {
        Object src = e.getSource();
        if (src == grid) sheet.repaint();
        for (int i = 0; i < colors.length; i++) if (src == colors[i]) sheet.color = i;
        for (int i = 0; i < pens.length; i++) if (src == pens[i]) sheet.pen = i;
        for (int i = 0; i < colors.length; i++) colors[i].setState(i == sheet.color);
        for (int i = 0; i < pens.length; i++) pens[i].setState(i == sheet.pen);
    }

    /** Lets the user choose a file; null after "Cancel" */
    File ask(String title, int mode) {
        FileDialog d = new FileDialog(this, title, mode);
        d.setDirectory(dir);
        d.setFile(name);
        if (mode == FileDialog.LOAD) d.setFilenameFilter(new FilenameFilter() {
            public boolean accept(File dir, String name) { return name.toLowerCase().endsWith(SUFFIX); }
        });
        d.setVisible(true);         // comes back when the dialog is closed
        if (d.getFile() == null) return null;
        String file = d.getFile();
        if (mode == FileDialog.SAVE && !file.toLowerCase().endsWith(SUFFIX)) file += SUFFIX;
        return new File(d.getDirectory(), file);
    }

    void load(File file) {
        try {
            BufferedReader in = new BufferedReader(new FileReader(file));
            Vector v = new Vector();
            try {
                for (String line = in.readLine(); line != null; line = in.readLine()) {
                    StringTokenizer t = new StringTokenizer(line);
                    if (t.countTokens() < 4) continue;
                    Stroke s = new Stroke(Math.abs(number(t)) % COLORS.length, Math.abs(number(t)) % PENS.length);
                    while (t.countTokens() >= 2) s.add(number(t), number(t));
                    v.addElement(s);
                }
            }
            finally {
                in.close();
            }
            sheet.strokes.removeAllElements();
            for (int i = 0; i < v.size(); i++) sheet.strokes.addElement(v.elementAt(i));
            remember(file);
            sheet.repaint();
            showStatus();
        }
        catch (NumberFormatException e) {
            status.setText(T.get("noPicture", file.getName()));
        }
        catch (IOException e) {
            status.setText(T.get("loadFailed", e.getMessage()));
        }
    }

    /** The next file dialog starts with this file */
    void remember(File file) {
        dir = file.getParent();
        name = file.getName();
    }

    static int number(StringTokenizer t) {
        return Integer.parseInt(t.nextToken());
    }

    void save(File file) {
        try {
            PrintWriter out = new PrintWriter(new FileWriter(file));
            for (int i = 0; i < sheet.strokes.size(); i++) {
                Stroke s = (Stroke) sheet.strokes.elementAt(i);
                StringBuffer b = new StringBuffer(s.color + " " + s.pen);
                for (int k = 0; k < s.n; k++) b.append(" " + s.x[k] + " " + s.y[k]);
                out.println(b);
            }
            boolean failed = out.checkError();
            out.close();
            if (failed) status.setText(T.get("saveFailed", file));
            else {
                remember(file);
                showStatus();
            }
        }
        catch (IOException e) {
            status.setText(T.get("saveFailed", e.getMessage()));
        }
    }

    public static void main(String[] args) {
        Zeichenbrett z = new Zeichenbrett();
        if (args.length > 0) {
            z.load(new File(args[0]).getAbsoluteFile());
        }
        z.setVisible(true);
    }
}

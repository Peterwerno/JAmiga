/*
 * Bedienelemente.java - JAmiga test: AWT menus, dialogs and controls
 *
 * One window with all the controls JAmiga has. Everything that is used
 * is written to the "Protokoll" on the right, so it is easy to see
 * whether each of them works. With a file name as argument the lines go
 * to that file, too.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.io.*;

public class Bedienelemente extends Frame implements ActionListener, ItemListener, AdjustmentListener {
    static final Color[] COLORS = { Color.black, Color.white, Color.blue };

    final TextArea log = new TextArea("", 8, 30, TextArea.SCROLLBARS_VERTICAL_ONLY);
    final TextField name = new TextField("K\u00e4the M\u00fcller", 16);
    final TextField secret = new TextField("geheim", 16);
    final Choice colour = new Choice();
    final Checkbox bold = new Checkbox("Ankreuzfeld", true);
    final CheckboxGroup sizes = new CheckboxGroup();
    final List list = new List(5);
    final Scrollbar bar = new Scrollbar(Scrollbar.HORIZONTAL, 30, 10, 0, 110);
    final Label value = new Label("30 %", Label.RIGHT);
    final Pattern pattern = new Pattern();
    final Button onOff = new Button("Knopf");

    final Menu dynamic = new Menu("Dynamisch");
    final CheckboxMenuItem undoOn = new CheckboxMenuItem("R\u00fcckg\u00e4ngig erlauben");
    final MenuItem undo = new MenuItem("R\u00fcckg\u00e4ngig", new MenuShortcut(KeyEvent.VK_Z));
    final MenuItem remove = item("Men\u00fcpunkt entfernen", 'M', "removeItem");
    Menu extra;                     // a menu that comes and goes
    int added = 0;                  // menu items added so far
    PrintWriter file;

    public Bedienelemente(String fileName) throws IOException {
        super("JAmiga Bedienelemente");
        if (fileName != null) file = new PrintWriter(new FileWriter(fileName), true);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        setMenuBar(menus());

        setLayout(new BorderLayout(6, 3));
        add(controls(), BorderLayout.WEST);
        log.setEditable(false);
        add(log, BorderLayout.CENTER);
        add(buttons(), BorderLayout.SOUTH);
        pack();
        setLocation(10, 14);
    }

    // The controls on the left: rows of a label and a control
    Panel controls() {
        String[] fruit = { "Apfel", "Birne", "Kirsche", "Pflaume", "Quitte", "Traube", "Zitrone" };
        for (int i = 0; i < fruit.length; i++) list.add(fruit[i]);
        String[] names = { "Schwarz", "Wei\u00df", "Blau" };
        for (int i = 0; i < names.length; i++) colour.add(names[i]);
        colour.select(2);
        secret.setEchoChar('*');
        name.addActionListener(this);
        secret.addActionListener(this);
        colour.addItemListener(this);
        bold.addItemListener(this);
        list.addItemListener(this);
        list.addActionListener(this);
        bar.addAdjustmentListener(this);

        Panel radio = new Panel(new FlowLayout(FlowLayout.LEFT, 2, 0));
        String[] texts = { "Klein", "Mittel", "Gro\u00df" };
        for (int i = 0; i < texts.length; i++) {
            Checkbox c = new Checkbox(texts[i], sizes, i == 1);
            c.addItemListener(this);
            radio.add(c);
        }

        Panel slider = new Panel(new BorderLayout(4, 0));
        slider.add(bar, BorderLayout.CENTER);
        slider.add(value, BorderLayout.EAST);

        Panel p = new Panel(new GridBagLayout());
        row(p, 0, "Name:", name, 0);
        row(p, 1, "Passwort:", secret, 0);
        row(p, 2, "Farbe:", colour, 0);
        row(p, 3, "Schalter:", bold, 0);
        row(p, 4, "Gr\u00f6\u00dfe:", radio, 0);
        row(p, 5, "Regler:", slider, 0);
        row(p, 6, "Liste:", list, 1);
        row(p, 7, "Zeichnen:", pattern, 0);
        return p;
    }

    void row(Panel p, int y, String text, Component c, int weight) {
        GridBagConstraints g = new GridBagConstraints();
        g.gridx = 0;
        g.gridy = y;
        g.anchor = GridBagConstraints.WEST;
        g.insets = new Insets(1, 2, 0, 4);
        p.add(new Label(text), g);
        g = new GridBagConstraints();
        g.gridx = 1;
        g.gridy = y;
        g.weightx = 1;
        g.weighty = weight;
        g.fill = GridBagConstraints.BOTH;
        g.insets = new Insets(1, 0, 0, 0);
        p.add(c, g);
    }

    Panel buttons() {
        Panel p = new Panel(new FlowLayout(FlowLayout.CENTER, 6, 2));
        p.add(button("Modaler Dialog", "modal"));
        p.add(button("Dialog", "dialog"));
        p.add(button("Knopf sperren", "toggle"));
        onOff.addActionListener(this);
        p.add(onOff);
        p.add(button("Leeren", "clear"));
        return p;
    }

    Button button(String text, String command) {
        Button b = new Button(text);
        b.setActionCommand(command);
        b.addActionListener(this);
        return b;
    }

    MenuItem item(String text, char key, String command) {
        MenuItem m = key == 0 ? new MenuItem(text) : new MenuItem(text, new MenuShortcut(key));
        m.setActionCommand(command);
        m.addActionListener(this);
        return m;
    }

    MenuBar menus() {
        Menu project = new Menu("Projekt");
        project.add(item("Dialog...", 'D', "modal"));
        project.add(item("Protokoll leeren", 'L', "clear"));
        project.addSeparator();
        project.add(item("Beenden", 'Q', "quit"));

        Menu edit = new Menu("Bearbeiten");
        undo.setEnabled(false);
        undo.setActionCommand("undo");
        undo.addActionListener(this);
        undoOn.addItemListener(this);
        edit.add(undo);
        edit.add(undoOn);
        edit.addSeparator();
        Menu insert = new Menu("Einf\u00fcgen");
        insert.add(item("Gru\u00df", (char) 0, "Gru\u00df"));
        insert.add(item("Uhrzeit", (char) 0, "time"));
        CheckboxMenuItem sub = new CheckboxMenuItem("H\u00e4kchen", true);
        sub.addItemListener(this);
        insert.add(sub);
        edit.add(insert);

        // Menus of an open window can change at any time
        dynamic.add(item("Men\u00fcpunkt hinzuf\u00fcgen", 'P', "addItem"));
        dynamic.add(remove);
        dynamic.add(item("Men\u00fc ein/aus", 'T', "menu"));
        dynamic.addSeparator();
        remove.setEnabled(false);

        MenuBar mb = new MenuBar();
        mb.add(project);
        mb.add(edit);
        mb.add(dynamic);
        return mb;
    }

    void log(String s) {
        log.append(s + "\n");
        if (file != null) file.println(s);
    }

    public void actionPerformed(ActionEvent e) {
        String cmd = e.getActionCommand();
        Object src = e.getSource();
        if (src == name || src == secret) log("Return: " + ((TextField) src).getText());
        else if (src == list) log("Doppelklick: " + cmd);
        else if (src == onOff) log("Knopf gedr\u00fcckt");
        else if (cmd.equals("quit")) System.exit(0);
        else if (cmd.equals("clear")) log.setText("");
        else if (cmd.equals("time")) log("Uhrzeit: " + new java.util.Date());
        else if (cmd.equals("modal")) {
            Question q = new Question(this, "Modaler Dialog", true);
            log("Dialog ge\u00f6ffnet");
            q.setVisible(true);     // comes back when the dialog is closed
            log("Antwort: " + q.answer);
        }
        else if (cmd.equals("dialog")) new Question(this, "Dialog", false).setVisible(true);
        else if (cmd.equals("toggle")) {
            onOff.setEnabled(!onOff.isEnabled());
            ((Button) src).setLabel(onOff.isEnabled() ? "Knopf sperren" : "Knopf freigeben");
            validate();             // the button needs more or less room now
            log(onOff.isEnabled() ? "Knopf frei" : "Knopf gesperrt");
        }
        else if (cmd.equals("addItem")) {
            added++;
            dynamic.add(item("Neuer Punkt " + added, (char) 0, "Punkt " + added));
            remove.setEnabled(true);
            log("Men\u00fcpunkt " + added + " hinzugef\u00fcgt");
        }
        else if (cmd.equals("removeItem")) {
            dynamic.remove(dynamic.getItemCount() - 1);
            log("Men\u00fcpunkt " + added + " entfernt");
            added--;
            remove.setEnabled(added > 0);
        }
        else if (cmd.equals("menu")) {
            if (extra == null) {
                extra = new Menu("Extra");
                extra.add(item("Hallo", 'H', "Hallo"));
                getMenuBar().add(extra);
                log("Men\u00fc Extra hinzugef\u00fcgt");
            }
            else {
                getMenuBar().remove(extra);
                extra = null;
                log("Men\u00fc Extra entfernt");
            }
        }
        else log("Men\u00fc: " + cmd);
    }

    public void itemStateChanged(ItemEvent e) {
        Object src = e.getSource();
        boolean on = e.getStateChange() == ItemEvent.SELECTED;
        if (src == list) log("Liste: " + list.getSelectedItem());
        else if (src == colour) {
            log("Farbe: " + e.getItem());
            pattern.setForeground(COLORS[colour.getSelectedIndex()]);
        }
        else {
            log(e.getItem() + (on ? " an" : " aus"));
            if (src == undoOn) undo.setEnabled(on);
        }
    }

    public void adjustmentValueChanged(AdjustmentEvent e) {
        value.setText(e.getValue() + " %");
        pattern.setPart(e.getValue());
    }

    public static void main(String[] args) throws IOException {
        new Bedienelemente(args.length > 0 ? args[0] : null).setVisible(true);
    }

    // A Canvas: the slider sets how much of it is filled, the mouse draws
    static class Pattern extends Canvas {
        int part = 30;

        Pattern() {
            setForeground(Color.blue);
            addMouseMotionListener(new MouseMotionAdapter() {
                public void mouseDragged(MouseEvent e) {
                    Graphics g = getGraphics();
                    if (g == null) return;
                    g.fillRect(e.getX() - 2, e.getY() - 1, 4, 2);
                    g.dispose();
                }
            });
        }

        void setPart(int p) {
            part = p;
            repaint();
        }

        public Dimension getPreferredSize() {
            return new Dimension(100, 24);
        }

        public void paint(Graphics g) {
            int w = getSize().width, h = getSize().height;
            g.drawRect(0, 0, w - 1, h - 1);
            g.fillRect(3, 2, (w - 6) * part / 100, h - 4);
        }
    }

    // A dialog with a text field: Return or OK takes the text
    static class Question extends Dialog implements ActionListener {
        final Bedienelemente owner;
        final TextField text = new TextField("Amiga", 20);
        String answer = "(abgebrochen)";

        Question(Bedienelemente owner, String title, boolean modal) {
            super(owner, title, modal);
            this.owner = owner;
            setLayout(new BorderLayout(4, 4));
            add(new Label("Dein Lieblingscomputer?", Label.CENTER), BorderLayout.NORTH);
            add(text, BorderLayout.CENTER);
            Panel p = new Panel();
            Button ok = new Button("OK"), cancel = new Button("Abbrechen");
            ok.addActionListener(this);
            cancel.addActionListener(this);
            cancel.setActionCommand("");
            text.addActionListener(this);
            p.add(ok);
            p.add(cancel);
            add(p, BorderLayout.SOUTH);
            addWindowListener(new WindowAdapter() {
                public void windowClosing(WindowEvent e) { dispose(); }
            });
            pack();
        }

        public void actionPerformed(ActionEvent e) {
            if (e.getActionCommand().length() > 0 || e.getSource() == text) answer = text.getText();
            dispose();
            if (!isModal()) owner.log("Dialog: " + answer);
        }
    }
}

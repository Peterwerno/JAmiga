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
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Bedienelemente");
    static final Color[] COLORS = { Color.black, Color.white, Color.blue };

    final TextArea log = new TextArea("", 8, 30, TextArea.SCROLLBARS_VERTICAL_ONLY);
    final TextField name = new TextField(T.get("person"), 16);
    final TextField secret = new TextField(T.get("secret"), 16);
    final Choice colour = new Choice();
    final Checkbox bold = new Checkbox(T.get("checkbox"), true);
    final CheckboxGroup sizes = new CheckboxGroup();
    final List list = new List(5);
    final Scrollbar bar = new Scrollbar(Scrollbar.HORIZONTAL, 30, 10, 0, 110);
    final Label value = new Label("30 %", Label.RIGHT);
    final Pattern pattern = new Pattern();
    final Button onOff = new Button(T.get("button"));

    final Menu dynamic = new Menu(T.get("dynamic"));
    final CheckboxMenuItem undoOn = new CheckboxMenuItem(T.get("allowUndo"));
    final MenuItem undo = new MenuItem(T.get("undo"), new MenuShortcut(KeyEvent.VK_Z));
    final MenuItem remove = item(T.get("removeItem"), 'M', "removeItem");
    Menu extra;                     // a menu that comes and goes
    int added = 0;                  // menu items added so far
    PrintWriter file;

    public Bedienelemente(String fileName) throws IOException {
        super("JAmiga " + T.get("title"));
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
        String[] fruit = T.list("fruit");
        for (int i = 0; i < fruit.length; i++) list.add(fruit[i]);
        String[] names = { T.get("black"), T.get("white"), T.get("blue") };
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
        String[] texts = T.list("sizes");
        for (int i = 0; i < texts.length; i++) {
            Checkbox c = new Checkbox(texts[i], sizes, i == 1);
            c.addItemListener(this);
            radio.add(c);
        }

        Panel slider = new Panel(new BorderLayout(4, 0));
        slider.add(bar, BorderLayout.CENTER);
        slider.add(value, BorderLayout.EAST);

        Panel p = new Panel(new GridBagLayout());
        row(p, 0, T.get("name") + ":", name, 0);
        row(p, 1, T.get("password") + ":", secret, 0);
        row(p, 2, T.get("colour") + ":", colour, 0);
        row(p, 3, T.get("switch") + ":", bold, 0);
        row(p, 4, T.get("size") + ":", radio, 0);
        row(p, 5, T.get("slider") + ":", slider, 0);
        row(p, 6, T.get("list") + ":", list, 1);
        row(p, 7, T.get("draw") + ":", pattern, 0);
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
        p.add(button(T.get("modal"), "modal"));
        p.add(button(T.get("dialog"), "dialog"));
        p.add(button(T.get("lock"), "toggle"));
        onOff.addActionListener(this);
        p.add(onOff);
        p.add(button(T.get("clear"), "clear"));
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
        Menu project = new Menu(T.get("project"));
        project.add(item(T.get("dialog") + "...", 'D', "modal"));
        project.add(item(T.get("clearLog"), 'L', "clear"));
        project.addSeparator();
        project.add(item(T.get("quit"), 'Q', "quit"));

        Menu edit = new Menu(T.get("edit"));
        undo.setEnabled(false);
        undo.setActionCommand("undo");
        undo.addActionListener(this);
        undoOn.addItemListener(this);
        edit.add(undo);
        edit.add(undoOn);
        edit.addSeparator();
        Menu insert = new Menu(T.get("insert"));
        insert.add(item(T.get("greeting"), (char) 0, T.get("greeting")));
        insert.add(item(T.get("time"), (char) 0, "time"));
        CheckboxMenuItem sub = new CheckboxMenuItem(T.get("tick"), true);
        sub.addItemListener(this);
        insert.add(sub);
        edit.add(insert);

        // Menus of an open window can change at any time
        dynamic.add(item(T.get("addItem"), 'P', "addItem"));
        dynamic.add(remove);
        dynamic.add(item(T.get("menuOnOff"), 'T', "menu"));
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
        else if (src == list) log(T.get("doubleClick") + ": " + cmd);
        else if (src == onOff) log(T.get("pressed"));
        else if (cmd.equals("quit")) System.exit(0);
        else if (cmd.equals("clear")) log.setText("");
        else if (cmd.equals("time")) log(T.get("time") + ": " + java.text.DateFormat.getDateTimeInstance().format(new java.util.Date()));
        else if (cmd.equals("modal")) {
            Question q = new Question(this, T.get("modal"), true);
            log(T.get("dialogOpen"));
            q.setVisible(true);     // comes back when the dialog is closed
            log(T.get("answer") + ": " + q.answer);
        }
        else if (cmd.equals("dialog")) new Question(this, T.get("dialog"), false).setVisible(true);
        else if (cmd.equals("toggle")) {
            onOff.setEnabled(!onOff.isEnabled());
            ((Button) src).setLabel(onOff.isEnabled() ? T.get("lock") : T.get("unlock"));
            validate();             // the button needs more or less room now
            log(onOff.isEnabled() ? T.get("unlocked") : T.get("locked"));
        }
        else if (cmd.equals("addItem")) {
            added++;
            dynamic.add(item(T.get("newItem", "" + added), (char) 0, T.get("item", "" + added)));
            remove.setEnabled(true);
            log(T.get("added", "" + added));
        }
        else if (cmd.equals("removeItem")) {
            dynamic.remove(dynamic.getItemCount() - 1);
            log(T.get("removed", "" + added));
            added--;
            remove.setEnabled(added > 0);
        }
        else if (cmd.equals("menu")) {
            if (extra == null) {
                extra = new Menu("Extra");
                extra.add(item(T.get("hello"), 'H', T.get("hello")));
                getMenuBar().add(extra);
                log(T.get("extraAdded"));
            }
            else {
                getMenuBar().remove(extra);
                extra = null;
                log(T.get("extraRemoved"));
            }
        }
        else log(T.get("menu") + ": " + cmd);
    }

    public void itemStateChanged(ItemEvent e) {
        Object src = e.getSource();
        boolean on = e.getStateChange() == ItemEvent.SELECTED;
        if (src == list) log(T.get("list") + ": " + list.getSelectedItem());
        else if (src == colour) {
            log(T.get("colour") + ": " + e.getItem());
            pattern.setForeground(COLORS[colour.getSelectedIndex()]);
        }
        else {
            log(e.getItem() + ": " + T.get(on ? "on" : "off"));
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
        String answer = "(" + T.get("cancelled") + ")";

        Question(Bedienelemente owner, String title, boolean modal) {
            super(owner, title, modal);
            this.owner = owner;
            setLayout(new BorderLayout(4, 4));
            add(new Label(T.get("question"), Label.CENTER), BorderLayout.NORTH);
            add(text, BorderLayout.CENTER);
            Panel p = new Panel();
            Button ok = new Button("OK"), cancel = new Button(T.get("cancel"));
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
            if (!isModal()) owner.log(T.get("dialog") + ": " + answer);
        }
    }
}

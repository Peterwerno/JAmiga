import java.awt.*;
import java.awt.event.*;
import java.awt.geom.*;
import java.io.File;
import javax.swing.*;
import javax.swing.table.DefaultTableModel;

/** Ein Fenster mit Swing und eines mit AWT, zum Ausprobieren von Java 17. */
public class Fenster17 {
    private static final JTextArea meldungen = new JTextArea(6, 40);

    private static void melde(String text) {
        meldungen.append(text + "\n");
        meldungen.setCaretPosition(meldungen.getDocument().getLength());
    }

    /** Zeichnet mit der Maus: linke Taste malt, rechte löscht. */
    private static class Malfeld extends JComponent {
        private final Path2D linie = new Path2D.Double();
        private double winkel;

        Malfeld() {
            var maus = new MouseAdapter() {
                @Override
                public void mousePressed(MouseEvent e) {
                    if (SwingUtilities.isRightMouseButton(e)) linie.reset();
                    else linie.moveTo(e.getX(), e.getY());
                    repaint();
                }

                @Override
                public void mouseDragged(MouseEvent e) {
                    if (linie.getCurrentPoint() != null) linie.lineTo(e.getX(), e.getY());
                    repaint();
                }

                @Override
                public void mouseWheelMoved(MouseWheelEvent e) {
                    melde("Mausrad " + e.getWheelRotation());
                }
            };
            addMouseListener(maus);
            addMouseMotionListener(maus);
            addMouseWheelListener(maus);
            new Timer(40, e -> {
                winkel += 0.03;
                if (isShowing()) repaint();
            }).start();
        }

        @Override
        protected void paintComponent(Graphics g) {
            var g2 = (Graphics2D) g.create();
            int b = getWidth(), h = getHeight();
            g2.setPaint(new GradientPaint(0, 0, new Color(0xDDE8FF), b, h, new Color(0x88A0D0)));
            g2.fillRect(0, 0, b, h);
            g2.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            var alt = g2.getTransform();
            g2.translate(b - 90, 90);
            g2.rotate(winkel);
            for (int i = 0; i < 12; i++) {
                g2.rotate(Math.PI / 6);
                g2.setColor(Color.getHSBColor(i / 12f, 0.7f, 0.95f));
                g2.fill(new Ellipse2D.Double(25, -9, 45, 18));
            }
            g2.setTransform(alt);
            g2.setColor(new Color(0x203060));
            g2.setFont(new Font("Serif", Font.BOLD | Font.ITALIC, 32));
            g2.drawString("JAmiga mit Java 17", 20, 45);
            g2.setFont(new Font("SansSerif", Font.PLAIN, 13));
            g2.drawString("Linke Taste malt, rechte Taste löscht.", 22, 68);
            g2.setStroke(new BasicStroke(4, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND));
            g2.setColor(new Color(0xC02020));
            g2.draw(linie);
            g2.dispose();
        }
    }

    /** Das alte AWT: Menüs von Intuition und die Dateiauswahl der asl.library. */
    private static void awtFenster() {
        var f = new Frame("AWT-Fenster");
        var leiste = new MenuBar();
        var menü = new Menu("Projekt");
        var öffnen = new MenuItem("Öffnen...", new MenuShortcut(KeyEvent.VK_O));
        öffnen.addActionListener(e -> {
            var d = new FileDialog(f, "Datei wählen");
            d.setVisible(true);
            melde("Dateiauswahl: " + (d.getFile() == null ? "abgebrochen" : d.getDirectory() + d.getFile()));
        });
        var haken = new CheckboxMenuItem("Haken", true);
        haken.addItemListener(e -> melde("Haken: " + haken.getState()));
        var zu = new MenuItem("Schließen");
        zu.addActionListener(e -> f.dispose());
        menü.add(öffnen);
        menü.add(haken);
        menü.addSeparator();
        menü.add(zu);
        leiste.add(menü);
        f.setMenuBar(leiste);
        f.setLayout(new BorderLayout(4, 4));
        f.add(new Label("Die Menüs liegen auf der rechten Maustaste."), BorderLayout.NORTH);
        f.add(new TextArea("Hier kann man schreiben.\n", 6, 40));
        var knopf = new Button("Piep");
        knopf.addActionListener(e -> Toolkit.getDefaultToolkit().beep());
        f.add(knopf, BorderLayout.SOUTH);
        f.addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                f.dispose();
            }
        });
        f.pack();
        f.setLocation(60, 60);
        f.setVisible(true);
    }

    private static JComponent eingabe(JFrame f) {
        var p = new JPanel(new BorderLayout(4, 4));
        var oben = new JPanel(new FlowLayout(FlowLayout.LEFT));
        var darunter = new JPanel(new FlowLayout(FlowLayout.LEFT));
        var name = new JTextField("Peter", 12);
        var gruß = new JButton("Grüßen");
        gruß.addActionListener(e -> JOptionPane.showMessageDialog(f, "Hallo " + name.getText() + "!"));
        var farbe = new JButton("Farbe...");
        farbe.addActionListener(e -> {
            Color c = JColorChooser.showDialog(f, "Farbe wählen", farbe.getForeground());
            if (c != null) farbe.setForeground(c);
        });
        var datei = new JButton("Datei...");
        datei.addActionListener(e -> {
            var d = new JFileChooser();
            if (d.showOpenDialog(f) == JFileChooser.APPROVE_OPTION) melde("Datei: " + d.getSelectedFile());
        });
        var awt = new JButton("AWT-Fenster");
        awt.addActionListener(e -> awtFenster());
        var rechner = new JComboBox<>(new String[] {"Amiga 1200", "Pegasos II", "AmigaOne X5000", "Mac mini G4"});
        rechner.addActionListener(e -> melde("Rechner: " + rechner.getSelectedItem()));
        for (var c : new JComponent[] {new JLabel("Name:"), name, gruß, farbe, datei}) oben.add(c);
        for (var c : new JComponent[] {rechner, new JCheckBox("Haken", true), new JSlider(), awt}) darunter.add(c);
        var beide = new JPanel(new GridLayout(2, 1));
        beide.add(oben);
        beide.add(darunter);
        p.add(beide, BorderLayout.NORTH);
        var text = new JTextArea("Hier kann man schreiben. Ctrl+A wählt alles, Ctrl+C kopiert,\nCtrl+V fügt ein (auch aus anderen Programmen).\n");
        text.setFont(new Font("Monospaced", Font.PLAIN, 13));
        p.add(new JScrollPane(text));
        return p;
    }

    private static JComponent system() {
        var t = new DefaultTableModel(new Object[] {"Eigenschaft", "Wert"}, 0);
        for (String s : new String[] {"java.version", "java.vm.name", "java.vm.version", "os.name", "os.version", "os.arch", "user.dir", "java.home"})
            t.addRow(new Object[] {s, System.getProperty(s)});
        Dimension d = Toolkit.getDefaultToolkit().getScreenSize();
        t.addRow(new Object[] {"Bildschirm", d.width + " x " + d.height});
        t.addRow(new Object[] {"Schriften", String.join(", ", GraphicsEnvironment.getLocalGraphicsEnvironment().getAvailableFontFamilyNames())});
        return new JScrollPane(new JTable(t));
    }

    public static void main(String[] args) {
        SwingUtilities.invokeLater(() -> {
            var f = new JFrame("Fenster mit Java 17");
            var leiste = new JMenuBar();
            var menü = new JMenu("Datei");
            menü.add("AWT-Fenster").addActionListener(e -> awtFenster());
            menü.addSeparator();
            menü.add("Beenden").addActionListener(e -> System.exit(0));
            leiste.add(menü);
            f.setJMenuBar(leiste);
            var seiten = new JTabbedPane();
            seiten.add("Malen", new Malfeld());
            seiten.add("Eingabe", eingabe(f));
            seiten.add("System", system());
            meldungen.setEditable(false);
            var teiler = new JSplitPane(JSplitPane.VERTICAL_SPLIT, seiten, new JScrollPane(meldungen));
            teiler.setResizeWeight(0.8);
            f.add(teiler);
            f.setSize(700, 460);
            f.setLocationRelativeTo(null);
            f.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
            f.setVisible(true);
            melde("Bereit. Der Schließknopf beendet das Programm.");
        });
    }
}

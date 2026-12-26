import java.awt.*;
import java.awt.event.*;
import javax.swing.*;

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

    public static void main(String[] args) throws Exception {
        SwingUtilities.invokeAndWait(new Runnable() {
            public void run() {
                try {
                    KeyTest.run();
                    windows();
                    menus();
                }
                catch(RuntimeException e) {
                    e.printStackTrace();
                    check("no exception", false);
                }
            }
        });
        System.out.println(errors == 0 ? "ALL OK" : errors + " errors");
        System.exit(0);
    }
}

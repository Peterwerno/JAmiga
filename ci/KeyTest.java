import java.awt.*;
import java.awt.event.*;
import javax.swing.*;

/**
 * Types into text fields of Swing on an (emulated) Amiga, with the events
 * that IntuiWindowPeer makes, and compares the text.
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

    public static void main(String[] args) throws Exception {
        SwingUtilities.invokeAndWait(new Runnable() {
            public void run() {
                try {
                    KeyTest.run();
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

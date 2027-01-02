/* Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL). */
import java.awt.BorderLayout;
import java.awt.TextField;
import javax.swing.*;

/**
 * Characters on keys with Alt must get into a text, for example the at sign
 * with the German keymap; but not when the key opens a menu. ci/java17-alt-test.sh
 */
public class AltTest17 {
    public static void main(String[] args) throws Exception {
        JTextField text = new JTextField(20);
        JTextArea area = new JTextArea(3, 20);
        TextField old = new TextField(20);
        JMenu menu = new JMenu("Datei");
        menu.setMnemonic('D');
        menu.add("Nichts");
        SwingUtilities.invokeAndWait(() -> {
            JFrame f = new JFrame("Alt");
            JMenuBar bar = new JMenuBar();
            bar.add(menu);
            f.setJMenuBar(bar);
            f.add(text, BorderLayout.NORTH);
            f.add(area);
            f.add(old, BorderLayout.SOUTH);
            f.pack();
            f.setLocation(40, 40);
            f.setVisible(true);
            text.requestFocus();
        });
        Thread.sleep(3000);
        System.out.println("ready");
        Thread.sleep(6000);
        boolean[] open = new boolean[1];
        SwingUtilities.invokeAndWait(() -> { open[0] = menu.isPopupMenuVisible(); MenuSelectionManager.defaultManager().clearSelectedPath(); area.requestFocus(); });
        Thread.sleep(4000);
        SwingUtilities.invokeAndWait(old::requestFocus);
        Thread.sleep(4000);
        System.out.println("JTextField: " + text.getText());
        System.out.println("Menu open: " + open[0]);
        System.out.println("JTextArea: " + area.getText());
        System.out.println("TextField: " + old.getText());
        System.exit(0);
    }
}

/*
 * MenuPreparation.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import java.awt.event.*;
import javax.swing.*;
import de.jamiga.intuition.peer.IntuiWindowGfx;

/**
 * The first menu of a program took seconds to open: its classes had to be
 * loaded, its key bindings made from texts, and no method was translated by
 * the JIT yet. This does most of it before, in short steps on the event
 * thread, once a window with a menu bar is painted: a small menu that nobody
 * sees is made, laid out and painted. The menus of the program and their
 * listeners notice nothing.
 */
public final class MenuPreparation implements ActionListener {
    /** Milliseconds until the first step, and between two steps */
    private static final int WAIT = 700, PAUSE = 60;
    /** How often the menu is laid out and painted: more saves little and takes longer */
    private static final int ROUNDS = 2;
    private static final String[] CLASSES = {
        "javax.swing.plaf.basic.BasicPopupMenuUI$NavigateAction",
        "javax.swing.event.MenuDragMouseEvent",
        "javax.swing.event.PopupMenuEvent",
        "javax.swing.Popup$LightweightPopup",
    };

    private static boolean started;

    private final JMenuBar bar;
    private Timer timer;
    private int step, key, round;
    private Object[] bindings;
    private JPopupMenu menu;
    private JPanel panel;
    private MenuSelectionManager own;
    private JMenu other;

    private MenuPreparation(JMenuBar bar) {
        this.bar = bar;
    }

    /** Called each time a menu bar is painted */
    public static void start(JMenuBar bar) {
        if(started || bar.getMenuCount() == 0) return;
        started = true;
        MenuPreparation p = new MenuPreparation(bar);
        p.timer = new Timer(PAUSE, p);
        p.timer.setInitialDelay(WAIT);
        p.timer.setRepeats(false);
        p.timer.start();
    }

    public void actionPerformed(ActionEvent event) {
        // Too late if the user has opened a menu already
        if(!bar.isShowing() || MenuSelectionManager.defaultManager().getSelectedPath().length > 0) return;
        long time = System.currentTimeMillis();
        try {
            if(!next()) return;
        } catch(RuntimeException e) {
            // The menus work without this, too
            close();
            return;
        }
        // At least half of the time is left for the program and the user
        time = System.currentTimeMillis() - time;
        timer.setInitialDelay(time > PAUSE && time < 10000 ? (int)time : PAUSE);
        timer.restart();
    }

    /** Does the next step; false: that was the last one */
    private boolean next() {
        switch(step) {
            case 0:
                if(bindings == null) bindings = (Object[])UIManager.get("PopupMenu.selectedWindowInputMapBindings");
                for(int end = key + 6; bindings != null && key < bindings.length; key += 2) {
                    if(key == end) return true;
                    if(bindings[key] instanceof String) KeyStroke.getKeyStroke((String)bindings[key]);
                }
                break;
            case 1: case 2: case 3: case 4:
                try {
                    Class.forName(CLASSES[step - 1]);
                } catch(ClassNotFoundException e) {}
                break;
            case 5:
                menu = new Hidden();
                for(int i = 0; i < 2; i++) menu.add(item(i));
                break;
            case 6:
                for(int i = 2; i < 4; i++) menu.add(item(i));
                break;
            case 7:
                menu.setSize(menu.getPreferredSize());
                break;
            case 8:
                open();
                break;
            case 9:
                paint();
                break;
            case 10:
                close();
                break;
            case 11:
                if(bindings != null) select();
                if(++round == ROUNDS) {
                    key = 0;
                    break;
                }
                step = 7;
                return true;
            default:
                // The size of the real menus: they keep it until it changes
                if(key == bar.getMenuCount()) return false;
                JMenu m = bar.getMenu(key++);
                if(m != null) m.getPopupMenu().getPreferredSize();
                return true;
        }
        step++;
        return true;
    }

    /** Can be painted without a popup */
    private static final class Hidden extends JPopupMenu {
        public boolean isVisible() {
            return true;
        }
    }

    private static JMenuItem item(int i) {
        JMenuItem item = new JMenuItem("Menu");
        // The window knows this key for a moment: none that a program has
        item.setAccelerator(KeyStroke.getKeyStroke(KeyEvent.VK_A + i, InputEvent.CTRL_MASK |
            InputEvent.SHIFT_MASK | InputEvent.ALT_MASK | InputEvent.META_MASK));
        return item;
    }

    /** What a popup does, but above the window, where nobody sees it */
    private void open() {
        JLayeredPane pane = pane();
        if(pane == null) return;
        if(round == 0) PopupFactory.getSharedInstance().getPopup(bar, new JLabel(), bar.getLocationOnScreen().x, bar.getLocationOnScreen().y + 1);
        panel = new JPanel();
        panel.setLayout(new BorderLayout());
        panel.add(menu);
        panel.setSize(menu.getSize());
        panel.setLocation(0, -1000);
        pane.add(panel, JLayeredPane.POPUP_LAYER);
        panel.repaint();
    }

    private void paint() {
        Graphics g = panel == null ? null : panel.getParent().getGraphics();
        if(g == null) return;
        g.setClip(0, 0, panel.getWidth(), panel.getHeight());
        if(IntuiWindowGfx.beginPaint(g)) {
            try {
                panel.paint(g);
            } finally {
                IntuiWindowGfx.dropPaint(g);
            }
        }
        g.dispose();
    }

    /** Selecting a menu, with a manager of its own that nobody listens to */
    private void select() {
        if(own == null) {
            own = new MenuSelectionManager();
            other = new JMenu("Menu");
            for(int i = 0; i < 4; i++) other.add(item(i));
        }
        InputMap map = LookAndFeel.makeComponentInputMap(menu, bindings);
        SwingUtilities.replaceUIInputMap(menu, JComponent.WHEN_IN_FOCUSED_WINDOW, map);
        own.setSelectedPath(new MenuElement[] { other, other.getPopupMenu() });
        own.clearSelectedPath();
        SwingUtilities.replaceUIInputMap(menu, JComponent.WHEN_IN_FOCUSED_WINDOW, null);
    }

    private void close() {
        JLayeredPane pane = pane();
        if(pane != null && panel != null) pane.remove(panel);
        panel = null;
    }

    private JLayeredPane pane() {
        JRootPane root = SwingUtilities.getRootPane(bar);
        return root == null ? null : root.getLayeredPane();
    }
}

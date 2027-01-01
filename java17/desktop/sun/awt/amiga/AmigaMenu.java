/*
 * File:    java17/desktop/sun/awt/amiga/AmigaMenu.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

package sun.awt.amiga;

import java.awt.AWTEvent;
import java.awt.CheckboxMenuItem;
import java.awt.Component;
import java.awt.Container;
import java.awt.Event;
import java.awt.Font;
import java.awt.Menu;
import java.awt.MenuBar;
import java.awt.MenuItem;
import java.awt.Point;
import java.awt.PopupMenu;
import java.awt.Window;
import java.awt.event.ActionEvent;
import java.awt.event.ItemEvent;
import java.awt.peer.CheckboxMenuItemPeer;
import java.awt.peer.MenuBarPeer;
import java.awt.peer.MenuComponentPeer;
import java.awt.peer.MenuItemPeer;
import java.awt.peer.MenuPeer;
import java.awt.peer.PopupMenuPeer;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import javax.swing.JCheckBoxMenuItem;
import javax.swing.JComponent;
import javax.swing.JMenu;
import javax.swing.JMenuItem;
import javax.swing.JPopupMenu;
import sun.awt.SunToolkit;

/**
 * The menus of java.awt. Those of a frame are menus of Intuition, a
 * PopupMenu is one of Swing. The peers have nothing of their own: after a
 * change the menus are made again from the java.awt objects.
 */
final class AmigaMenu {
    private AmigaMenu() {
    }

    private static void changed() {
        // (the java.awt object changes after this)
        java.awt.EventQueue.invokeLater(AmigaWindow::menusChanged);
    }

    static class Part implements MenuComponentPeer {
        @Override
        public void dispose() {
        }

        @Override
        public void setFont(Font font) {
        }
    }

    static final class Bar extends Part implements MenuBarPeer {
        Bar(MenuBar target) {
        }

        @Override
        public void addMenu(Menu menu) {
            changed();
        }

        @Override
        public void delMenu(int index) {
            changed();
        }

        @Override
        public void addHelpMenu(Menu menu) {
            changed();
        }
    }

    static class Item extends Part implements CheckboxMenuItemPeer {
        final MenuItem target;

        Item(MenuItem target) {
            this.target = target;
        }

        @Override
        public void setLabel(String label) {
            changed();
        }

        @Override
        public void setEnabled(boolean enabled) {
            changed();
        }

        @Override
        public void setState(boolean state) {
            changed();
        }
    }

    static class Sub extends Item implements MenuPeer {
        Sub(Menu target) {
            super(target);
        }

        @Override
        public void addItem(MenuItem item) {
            changed();
        }

        @Override
        public void delItem(int index) {
            changed();
        }
    }

    /** The user has chosen it. */
    static void choose(MenuItem item, int modifiers) {
        AWTEvent event;
        if (item instanceof CheckboxMenuItem) {
            CheckboxMenuItem box = (CheckboxMenuItem) item;
            box.setState(!box.getState());
            event = new ItemEvent(box, ItemEvent.ITEM_STATE_CHANGED, box.getLabel(), box.getState() ? ItemEvent.SELECTED : ItemEvent.DESELECTED);
        } else {
            event = new ActionEvent(item, ActionEvent.ACTION_PERFORMED, item.getActionCommand(), System.currentTimeMillis(), modifiers);
        }
        SunToolkit.postEvent(SunToolkit.targetToAppContext(item), event);
    }

    /** The menus of a frame as Intuition wants them. */
    static final class Lines {
        final MenuBar bar;
        private final List<MenuItem> items = new ArrayList<>();
        private final List<String> texts = new ArrayList<>();
        private final List<Integer> values = new ArrayList<>();

        Lines(MenuBar bar) {
            this.bar = bar;
            for (int i = 0; i < bar.getMenuCount(); i++) add(bar.getMenu(i), 0);
        }

        private void add(MenuItem item, int level) {
            boolean line = "-".equals(item.getLabel());
            items.add(item);
            texts.add(line ? null : item.getLabel() == null ? "" : item.getLabel());
            values.add(level);
            values.add(item.getShortcut() == null ? 0 : item.getShortcut().getKey());
            values.add((item.isEnabled() ? 0 : 1)
                    | (item instanceof CheckboxMenuItem ? ((CheckboxMenuItem) item).getState() ? 6 : 2 : 0));
            if (item instanceof Menu) {
                Menu menu = (Menu) item;
                // (Intuition has menus of two levels: deeper ones follow in the second)
                for (int i = 0; i < menu.getItemCount(); i++) add(menu.getItem(i), Math.min(2, level + 1));
            }
        }

        byte[][] texts() {
            byte[][] result = new byte[texts.size()][];
            for (int i = 0; i < result.length; i++) if (texts.get(i) != null) result[i] = AmigaWindow.text(texts.get(i));
            return result;
        }

        int[] values() {
            int[] result = new int[values.size()];
            for (int i = 0; i < result.length; i++) result[i] = values.get(i);
            return result;
        }

        void chosen(int number) {
            if (number >= 0 && number < items.size() && !(items.get(number) instanceof Menu)) choose(items.get(number), 0);
        }

        @Override
        public boolean equals(Object o) {
            return o instanceof Lines && ((Lines) o).items.equals(items) && ((Lines) o).texts.equals(texts) && ((Lines) o).values.equals(values);
        }

        @Override
        public int hashCode() {
            return Arrays.asList(texts, values).hashCode();
        }
    }

    static final class Popup extends Sub implements PopupMenuPeer {
        private static final List<Popup> all = new ArrayList<>();

        Popup(PopupMenu target) {
            super(target);
            synchronized (all) {
                all.add(this);
            }
        }

        @Override
        public void dispose() {
            synchronized (all) {
                all.remove(this);
            }
        }

        /** Is there a component with a popup menu at this place of the window? */
        static boolean at(Window window, int x, int y) {
            List<Popup> list;
            synchronized (all) {
                if (all.isEmpty()) return false;
                list = new ArrayList<>(all);
            }
            for (Popup p : list) if (((PopupMenu) p.target).getParent() instanceof Component c && inside(c, window, x, y) != null) return true;
            return false;
        }

        /** The place of the window in the component, null if it is not in sight there. */
        private static Point inside(Component c, Window window, int x, int y) {
            Point p = new Point(x, y);
            if (c == window) return p;
            Container parent = c.getParent();
            if (parent == null || !c.isVisible() || (p = inside(parent, window, x, y)) == null) return null;
            p.translate(-c.getX(), -c.getY());
            return c.contains(p) ? p : null;
        }

        private static JComponent copy(MenuItem item) {
            JMenuItem result;
            if ("-".equals(item.getLabel())) return new JPopupMenu.Separator();
            if (item instanceof Menu) {
                JMenu menu = new JMenu(item.getLabel());
                for (int i = 0; i < ((Menu) item).getItemCount(); i++) menu.add(copy(((Menu) item).getItem(i)));
                result = menu;
            } else {
                result = item instanceof CheckboxMenuItem ? new JCheckBoxMenuItem(item.getLabel(), ((CheckboxMenuItem) item).getState())
                        : new JMenuItem(item.getLabel());
                result.addActionListener(e -> choose(item, e.getModifiers()));
            }
            result.setEnabled(item.isEnabled());
            return result;
        }

        @Override
        public void show(Event e) {
            JPopupMenu menu = new JPopupMenu();
            Menu from = (Menu) target;
            for (int i = 0; i < from.getItemCount(); i++) menu.add(copy(from.getItem(i)));
            menu.show((Component) e.target, e.x, e.y);
        }
    }
}

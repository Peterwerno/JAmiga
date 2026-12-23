/*
 * IntuiPopup.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.DrawList;
import org.jamiga.intuition.IntuitionException;
import org.jamiga.intuition.Screen;
import org.jamiga.intuition.Window;
import java.awt.CheckboxMenuItem;
import java.awt.Menu;
import java.awt.MenuItem;
import java.awt.PopupMenu;
import java.awt.event.InputEvent;

/**
 * A popup menu on the screen with the submenus that are open. Each one is
 * a window without borders that sends its events to the port of the window
 * the menu belongs to (the owner), so the listener of the owner has all
 * the input and no more processes are needed.
 *
 * It can be used in two ways, as other menus: hold the button, go to an
 * item and let go, or click, and click on an item. Escape closes the menu,
 * the cursor keys and Return choose, too.
 */
final class IntuiPopup {
    private static final int FLAGS = Window.WINDOW_FLAG_BORDERLESS | Window.WINDOW_FLAG_REPORTMOUSE |
                                     Window.WINDOW_FLAG_RMBTRAP | Window.WINDOW_FLAG_NOCAREREFRESH;
    private static final int EVENTS = Window.WINDOW_EVENT_MOUSEBUTTONS | Window.WINDOW_EVENT_MOUSEMOVE |
                                      Window.WINDOW_EVENT_RAWKEY | Window.WINDOW_EVENT_VANILLAKEY |
                                      Window.WINDOW_EVENT_INACTIVEWINDOW;
    /** Frame of the menu, space beside a text, for a check mark, an arrow */
    private static final int FX = 4, FY = 2, GAP = 6, MARK = 16, ARROW = 14;

    private final IntuiWindowPeer owner;
    /** The menus that are open: [0] the popup menu, [1] its submenu, ... */
    private Level[] levels = new Level[4];
    private int depth;
    /** Where the pointer was when the menu opened */
    private final int startX, startY;
    /** The user has moved to the menu or pressed a button again */
    private boolean moved;
    /** The button was let go: the menu stays until the next click */
    boolean clicked;
    /** A click into the menu took the activity from the owner's window */
    private boolean ownerInactive;
    private boolean closed;

    /** One menu */
    private final class Level {
        final MenuItem[] items;
        final int[] itemX, itemY, itemH;
        int itemWidth;
        /** The place on the screen */
        int x, y, w, h;
        /** The item under the pointer, -1: none */
        int selected = -1;
        Window win;
        IntuiWindowGfx gfx;

        /**
         * Arranges the items
         *
         * @param x (int) the place on the screen
         * @param y (int)
         * @param left (int) the right edge when there is no room at x
         */
        Level(Menu menu, int x, int y, int left) {
            int n = menu.getItemCount(), rowH = IntuiFontMetrics.system().height() + 2, mark = 0, arrow = 0, max = 30;
            int screenW = Screen.workbenchScreen.getWidth(), screenH = Screen.workbenchScreen.getHeight();
            items = new MenuItem[n];
            itemX = new int[n];
            itemY = new int[n];
            itemH = new int[n];
            for(int i = 0; i < n; i++) {
                MenuItem m = items[i] = menu.getItem(i);
                if(m instanceof CheckboxMenuItem) mark = MARK;
                if(m instanceof Menu) arrow = ARROW;
                if(!separator(m)) max = Math.max(max, IntuiFontMetrics.system().width(label(m)));
            }
            textX = GAP + mark;
            itemWidth = textX + max + arrow + GAP;
            // As many columns as the height of the screen asks for
            int cx = FX, cy = FY;
            h = 0;
            for(int i = 0; i < n; i++) {
                itemH[i] = separator(items[i]) ? 6 : rowH;
                if(cy + itemH[i] + FY > screenH && cy > FY) {
                    cx += itemWidth;
                    cy = FY;
                }
                itemX[i] = cx;
                itemY[i] = cy;
                cy += itemH[i];
                h = Math.max(h, cy);
            }
            w = Math.min(screenW, cx + itemWidth + FX);
            h = Math.min(screenH, Math.max(h, 2 * FY) + FY);
            if(x + w > screenW) x = Math.min(left, screenW) - w;
            this.x = Math.max(0, x);
            this.y = Math.max(0, Math.min(y, screenH - h));
        }

        private int textX;

        void open() throws IntuitionException {
            win = new Window("", x, y, w, h, Screen.workbenchScreen, FLAGS, 0);
            win.setMinWidth(1);
            win.setMinHeight(1);
            win.openWith(owner.win, EVENTS);
            gfx = new IntuiWindowGfx(win);
            gfx.begin(0, 0, w, h);
            IntuiControlPeer.bevel(gfx, 0, 0, w, h, true);
            for(int i = 0; i < items.length; i++) drawItem(i);
            gfx.end();
        }

        void close() {
            try {
                win.close();
            }
            catch(IntuitionException e) {}
        }

        private void drawItem(int i) {
            MenuItem m = items[i];
            int ix = itemX[i], iy = itemY[i], ih = itemH[i];
            if(separator(m)) {
                IntuiControlPeer.fill(gfx, IntuiControlPeer.SHADOW, ix + 2, iy + 2, itemWidth - 4, 1);
                IntuiControlPeer.fill(gfx, IntuiControlPeer.SHINE, ix + 2, iy + 3, itemWidth - 4, 1);
                return;
            }
            int pen = i == selected ? IntuiControlPeer.FILLTEXT : IntuiControlPeer.TEXT;
            if(i == selected) IntuiControlPeer.fill(gfx, IntuiControlPeer.FILL, ix, iy, itemWidth, ih);
            gfx.label(pen, label(m), DrawList.MIDDLE, 0, ix + textX, iy, itemWidth - textX, ih);
            int my = iy + ih / 2;
            if(m instanceof CheckboxMenuItem && ((CheckboxMenuItem)m).getState()) {
                for(int k = 0; k < 2; k++) {
                    gfx.line(pen, ix + 4 + k, my, ix + 7 + k, my + 2);
                    gfx.line(pen, ix + 7 + k, my + 2, ix + 13 + k, my - 3);
                }
            }
            if(m instanceof Menu) {
                int ax = ix + itemWidth - 11;
                for(int k = 0; k < 3; k++) IntuiControlPeer.fill(gfx, pen, ax + 2 * k, my - 2 + k, 2, 5 - 2 * k);
            }
            if(!m.isEnabled()) gfx.ghost(IntuiControlPeer.TEXT, ix, iy, itemWidth, ih);
        }

        /** Highlights an item instead of the one before */
        void select(int i) {
            if(i == selected) return;
            int old = selected;
            selected = i;
            for(int k = 0; k < 2; k++) {
                int n = k == 0 ? old : i;
                if(n < 0) continue;
                gfx.begin(itemX[n], itemY[n], itemWidth, itemH[n]);
                drawItem(n);
                gfx.end();
            }
        }

        boolean contains(int px, int py) {
            return px >= x && py >= y && px < x + w && py < y + h;
        }

        /** Finds the item at a place on the screen that can be chosen */
        int find(int px, int py) {
            px -= x;
            py -= y;
            for(int i = items.length; --i >= 0; )
                if(px >= itemX[i] && py >= itemY[i] && px < itemX[i] + itemWidth && py < itemY[i] + itemH[i])
                    return usable(i) ? i : -1;
            return -1;
        }

        boolean usable(int i) {
            return items[i].isEnabled() && !separator(items[i]);
        }
    }

    private static String label(MenuItem m) {
        String s = m.getLabel();
        return s == null ? "" : s;
    }

    private static boolean separator(MenuItem m) {
        return "-".equals(m.getLabel());
    }

    /**
     * Opens a popup menu
     *
     * @param owner (IntuiWindowPeer) the window it belongs to
     * @param menu (PopupMenu)
     * @param x (int) the place in the owner's window
     * @param y (int)
     */
    IntuiPopup(IntuiWindowPeer owner, PopupMenu menu, int x, int y) throws IntuitionException {
        this.owner = owner;
        startX = x += owner.win.getX();
        startY = y += owner.win.getY();
        if(!open(menu, x, y, Screen.workbenchScreen.getWidth())) throw new IntuitionException("Empty menu");
    }

    private boolean open(Menu menu, int x, int y, int left) throws IntuitionException {
        if(menu.getItemCount() == 0) return false;
        if(depth == levels.length) {
            Level[] l = new Level[2 * depth];
            System.arraycopy(levels, 0, l, 0, depth);
            levels = l;
        }
        Level l = new Level(menu, x, y, left);
        l.open();
        levels[depth++] = l;
        return true;
    }

    /** Closes the submenus until a number of menus is left */
    private void closeTo(int n) {
        while(depth > n) {
            levels[--depth].close();
            levels[depth] = null;
        }
    }

    /** Closes the menu; only in the owner's listener */
    synchronized void close() {
        if(closed) return;
        closed = true;
        closeTo(0);
        owner.popupClosed(ownerInactive);
    }

    /**
     * Handles a message (owner's listener)
     *
     * @param source (int) the window it comes from
     * @return false when it is still of interest for the owner
     */
    synchronized boolean handle(int type, int code, int mouseX, int mouseY, int modifiers, int source) {
        if(closed) return false;
        boolean mine = false;
        int sx = mouseX, sy = mouseY;
        if(owner.win.isSource(source)) {
            sx += owner.win.getX();
            sy += owner.win.getY();
        }
        else for(int i = 0; i < depth; i++) {
            if(!levels[i].win.isSource(source)) continue;
            sx += levels[i].x;
            sy += levels[i].y;
            mine = true;
        }

        switch(type) {
            case Window.WINDOW_EVENT_MOUSEMOVE:
                move(sx, sy);
                return true;
            case Window.WINDOW_EVENT_MOUSEBUTTONS:
                if((code & 0x80) == 0) {
                    moved = true;
                    if(menuAt(sx, sy) < 0) close();
                    else move(sx, sy);
                }
                else released(sx, sy, modifiers);
                return true;
            case Window.WINDOW_EVENT_RAWKEY:
                if((code & 0x80) == 0) key(code, modifiers);
                return true;
            case Window.WINDOW_EVENT_VANILLAKEY:
                if((code & 0xFF) == 27) close();
                else if((code & 0xFF) == 13) choose(depth - 1, modifiers);
                return true;
            case Window.WINDOW_EVENT_ACTIVEWINDOW:
                return true;
            case Window.WINDOW_EVENT_INACTIVEWINDOW:
                if(!mine) ownerInactive = true;
                if(menuAt(sx, sy) >= 0) return true;    // a click into the menu
                // The user went to another window
                ownerInactive = false;
                close();
                return false;
            case Window.WINDOW_EVENT_CHANGEWINDOW:
            case Window.WINDOW_EVENT_NEWSIZE:
            case Window.WINDOW_EVENT_REFRESH:
                return false;
        }
        // The window's close gadget or its menu
        close();
        return false;
    }

    /** The menu at a place on the screen, -1: none */
    private int menuAt(int sx, int sy) {
        for(int i = depth; --i >= 0; ) if(levels[i].contains(sx, sy)) return i;
        return -1;
    }

    private void move(int sx, int sy) {
        if(!moved) {
            if(Math.abs(sx - startX) < 6 && Math.abs(sy - startY) < 4) return;
            moved = true;
        }
        int n = menuAt(sx, sy);
        if(n < 0) {
            // Items with an open submenu stay marked
            levels[depth - 1].select(-1);
            return;
        }
        int i = levels[n].find(sx, sy);
        if(i == levels[n].selected) {
            if(n == depth - 2) levels[depth - 1].select(-1);
            return;
        }
        closeTo(n + 1);
        levels[n].select(i);
        openSub(n);
    }

    /** Opens the submenu of the marked item, if it is one */
    private boolean openSub(int n) {
        Level l = levels[n];
        if(n != depth - 1 || l.selected < 0 || !(l.items[l.selected] instanceof Menu)) return false;
        try {
            return open((Menu)l.items[l.selected], l.x + l.itemX[l.selected] + l.itemWidth, l.y + l.itemY[l.selected] - FY, l.x + 4);
        }
        catch(IntuitionException e) {
            return false;       // no memory for its window
        }
    }

    private void released(int sx, int sy, int modifiers) {
        boolean wasClicked = clicked;
        clicked = true;
        if(!moved) return;
        int n = menuAt(sx, sy);
        if(n >= 0) {
            move(sx, sy);
            if(levels[n].selected >= 0) choose(n, modifiers);
        }
        else if(!wasClicked) close();
    }

    /** The marked item of a menu was chosen */
    private void choose(int n, int modifiers) {
        Level l = levels[n];
        if(l.selected < 0) return;
        MenuItem m = l.items[l.selected];
        if(m instanceof Menu) return;
        close();
        if(m.getPeer() == null) m.addNotify();
        if(m.getPeer() instanceof IntuiMenuItemPeer) ((IntuiMenuItemPeer)m.getPeer()).picked(modifiers & 0x0F);
    }

    private void key(int code, int modifiers) {
        Level l = levels[depth - 1];
        switch(code) {
            case 0x4C:      // up
            case 0x4D:      // down
                int d = code == 0x4C ? -1 : 1, i = l.selected;
                if(i < 0 && d < 0) i = l.items.length;
                for(int k = 0; k < l.items.length; k++) {
                    i += d;
                    if(i < 0) i = l.items.length - 1;
                    else if(i >= l.items.length) i = 0;
                    if(l.usable(i)) {
                        l.select(i);
                        break;
                    }
                }
                break;
            case 0x4E:      // right
                if(openSub(depth - 1)) key(0x4D, modifiers);
                break;
            case 0x4F:      // left
                if(depth > 1) closeTo(depth - 1);
                break;
        }
    }
}

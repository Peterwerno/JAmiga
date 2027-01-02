/*
 * File:    java17/desktop/sun/awt/amiga/AmigaWindow.java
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

import java.awt.Component;
import java.awt.Cursor;
import java.awt.Dialog;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Frame;
import java.awt.GraphicsDevice;
import java.awt.GraphicsEnvironment;
import java.awt.Insets;
import java.awt.MenuBar;
import java.awt.Point;
import java.awt.Rectangle;
import java.awt.Window;
import java.awt.event.FocusEvent;
import java.awt.event.InputEvent;
import java.awt.event.KeyEvent;
import java.awt.event.MouseEvent;
import java.awt.event.MouseWheelEvent;
import java.awt.event.WindowEvent;
import java.nio.charset.Charset;
import java.util.ArrayList;
import java.util.List;
import sun.awt.SunToolkit;
import sun.java2d.NullSurfaceData;
import sun.java2d.SurfaceData;
import sun.lwawt.LWWindowPeer;
import sun.lwawt.PlatformWindow;

/**
 * A window of Intuition for a java.awt.Window. It is only open while it is
 * visible. LWWindowPeer does the rest: it finds the component for an event and
 * draws them all.
 */
final class AmigaWindow implements PlatformWindow {
    /** All that are open, the front one last as far as is known. */
    private static final List<AmigaWindow> windows = new ArrayList<>();
    private static AmigaWindow active, underMouse;
    /** Where a button went down that is still down. */
    private static volatile AmigaWindow pressed;

    private final boolean popup;
    private Window target;
    private LWWindowPeer peer;
    private AmigaWindow owner;

    /** 0: not open. */
    private long window;
    private Rectangle bounds = new Rectangle();
    /** Before it had the size of the screen. */
    private Rectangle normal;
    private Insets insets = new Insets(0, 0, 0, 0);
    private boolean resizable = true, blocked, onTop;
    private String title = "";
    private int minWidth, minHeight, maxWidth = Integer.MAX_VALUE, maxHeight = Integer.MAX_VALUE;
    /** The pointer that the component under the mouse wants; while something is dragged, another one is shown. */
    private Cursor cursor = Cursor.getDefaultCursor();
    private boolean dragging;
    private boolean takesIcons;
    private volatile boolean popupActive;
    private WindowSurface surface;
    private AmigaMenu.Lines menus;

    AmigaWindow(boolean popup) {
        this.popup = popup;
    }

    static AmigaWindow find(long window) {
        synchronized (windows) {
            for (AmigaWindow w : windows) if (w.window == window) return w;
        }
        return null;
    }

    static AmigaWindow active() {
        synchronized (windows) {
            return active;
        }
    }

    static AmigaWindow underMouse() {
        synchronized (windows) {
            return underMouse;
        }
    }

    /** Text as the system has it. */
    static byte[] text(String s) {
        return s.getBytes(charset());
    }

    static Charset charset() {
        return Charset.forName(System.getProperty("native.encoding", "ISO-8859-1"));
    }

    // ---- What LWWindowPeer wants ----

    @Override
    public void initialize(Window target, LWWindowPeer peer, PlatformWindow owner) {
        this.target = target;
        this.peer = peer;
        this.owner = (AmigaWindow) owner;
        onTop = target.isAlwaysOnTop();
        if (target instanceof Frame) resizable = ((Frame) target).isResizable();
        else if (target instanceof Dialog) resizable = ((Dialog) target).isResizable();
        insets = borders();
        // (setMenuBar() comes only for later ones)
        if (target instanceof Frame && ((Frame) target).getMenuBar() != null) menus = new AmigaMenu.Lines(((Frame) target).getMenuBar());
    }

    private int look() {
        boolean plain = popup || target instanceof Frame && ((Frame) target).isUndecorated()
                || target instanceof Dialog && ((Dialog) target).isUndecorated();
        return (plain ? 0 : Intuition.TITLED | (resizable ? Intuition.RESIZABLE : 0))
                | (popup || !takesFocus() ? 0 : Intuition.ACTIVATE) | (onTop ? Intuition.ON_TOP : 0);
    }

    private boolean takesFocus() {
        return target.getFocusableWindowState() && target.isAutoRequestFocus();
    }

    private Insets borders() {
        int[] b = new int[4];
        Intuition.borders(look(), b);
        return new Insets(b[1], b[0], b[3], b[2]);
    }

    @Override
    public void dispose() {
        close();
        synchronized (this) {
            surface = null;
        }
    }

    private void close() {
        long w;
        synchronized (this) {
            w = window;
            window = 0;
        }
        if (w != 0) AmigaDrag.closed(this, popup ? popupActive : isActive());
        synchronized (windows) {
            windows.remove(this);
            if (active == this) active = null;
            if (underMouse == this) underMouse = null;
            if (pressed == this) pressed = null;
        }
        if (w == 0) return;
        Intuition.close(w);
        buttons = 0;
        if (popupActive) {
            popupActive = false;
            AmigaWindow keys = keyWindow();
            if (keys != this) synchronized (keys) {
                if (keys.window != 0) Intuition.activate(keys.window);
            }
        }
    }

    @Override
    public void setVisible(boolean visible) {
        if (!visible) {
            boolean had = isActive();
            close();
            if (had) {
                peer.notifyActivation(false, null);
                if (owner != null) owner.requestWindowFocus();
            }
            return;
        }
        int state = target instanceof Frame ? ((Frame) target).getExtendedState() : Frame.NORMAL;
        if ((state & Frame.MAXIMIZED_BOTH) == Frame.MAXIMIZED_BOTH && normal == null) {
            normal = new Rectangle(bounds);
            bounds = new Rectangle(peer.getMaximizedBounds());
        }
        Rectangle r;
        synchronized (this) {
            if (window != 0) return;
            r = new Rectangle(bounds);
            window = Intuition.open(text(title), r.x, r.y, r.width, r.height, look());
            if (window == 0) return;
            insets = borders();
            synchronized (windows) {
                windows.add(this);
            }
            limits();
            showMenus();
            show(cursor);
            if (takesIcons) Intuition.takeIcons(window, true);
            if (surface != null) Intuition.show(window, surface);
            Intuition.ready(window);
        }
        // (it may be smaller than wanted; the first event says so)
        peer.updateInsets(getInsets());
        peer.notifyReshape(r.x, r.y, r.width, r.height);
    }

    private void limits() {
        if (window != 0) Intuition.setLimits(window, minWidth, minHeight, maxWidth, maxHeight);
    }

    @Override
    public void setTitle(String title) {
        this.title = title;
        synchronized (this) {
            if (window != 0) Intuition.setTitle(window, text(title));
        }
    }

    @Override
    public void setBounds(int x, int y, int w, int h) {
        synchronized (this) {
            if (window != 0) {
                // The answer is an event
                Intuition.setShape(window, x, y, w, h);
                return;
            }
            bounds = new Rectangle(x, y, w, h);
        }
        // A window without a size yet: with an event its content would be laid out for nothing, in the middle of pack()
        if (w <= 1 && h <= 1) peer.updateInsets(getInsets());
        else peer.notifyReshape(x, y, w, h);
    }

    @Override
    public GraphicsDevice getGraphicsDevice() {
        return GraphicsEnvironment.getLocalGraphicsEnvironment().getDefaultScreenDevice();
    }

    @Override
    public synchronized Point getLocationOnScreen() {
        return bounds.getLocation();
    }

    @Override
    public synchronized Insets getInsets() {
        return (Insets) insets.clone();
    }

    @Override
    public FontMetrics getFontMetrics(Font font) {
        return sun.font.FontDesignMetrics.getMetrics(font);
    }

    @Override
    public synchronized SurfaceData getScreenSurface() {
        return surface;
    }

    @Override
    public synchronized SurfaceData replaceSurfaceData() {
        int w = Math.max(1, bounds.width), h = Math.max(1, bounds.height);
        if (surface == null || !surface.isValid() || surface.getBounds().width != w || surface.getBounds().height != h) {
            surface = new WindowSurface(this, w, h);
            if (window != 0) Intuition.show(window, surface);
        }
        return surface;
    }

    @Override
    public void setModalBlocked(boolean blocked) {
        this.blocked = blocked;
    }

    @Override
    public synchronized void toFront() {
        if (window != 0) Intuition.toFront(window);
    }

    @Override
    public synchronized void toBack() {
        if (window != 0) Intuition.toBack(window);
    }

    @Override
    public synchronized void setMenuBar(MenuBar bar) {
        menus = bar == null ? null : new AmigaMenu.Lines(bar);
        showMenus();
    }

    /** Something in the menus has changed. */
    static void menusChanged() {
        List<AmigaWindow> all;
        synchronized (windows) {
            all = new ArrayList<>(windows);
        }
        for (AmigaWindow w : all) {
            synchronized (w) {
                if (w.menus == null) continue;
                AmigaMenu.Lines lines = new AmigaMenu.Lines(w.menus.bar);
                if (lines.equals(w.menus)) continue;
                w.menus = lines;
                w.showMenus();
            }
        }
    }

    /** Is the right button not for the menus of the window? */
    private boolean rightOurs;

    /** In a window with menus the right button opens them, but not over a component with a popup menu. */
    private synchronized void rightButton(int x, int y) {
        if (window == 0 || menus == null) return;
        boolean ours = inside(x, y) && AmigaMenu.Popup.at(target, x, y);
        if (ours != rightOurs) Intuition.rightButton(window, rightOurs = ours);
    }

    private void showMenus() {
        if (window == 0) return;
        rightOurs = menus == null;
        if (menus == null) Intuition.setMenus(window, null, null);
        else Intuition.setMenus(window, menus.texts(), menus.values());
    }

    /** A window that is open cannot change its borders: it opens again. */
    private void again() {
        boolean open;
        synchronized (this) {
            open = window != 0;
            insets = borders();
        }
        if (open) {
            close();
            setVisible(true);
        }
        if (peer.updateInsets(getInsets())) peer.notifyReshape(bounds.x, bounds.y, bounds.width, bounds.height);
    }

    @Override
    public void setAlwaysOnTop(boolean value) {
        onTop = value;
        if (value) toFront();
    }

    @Override
    public void updateFocusableWindowState() {
    }

    @Override
    public boolean rejectFocusRequest(FocusEvent.Cause cause) {
        return false;
    }

    @Override
    public boolean requestWindowFocus() {
        synchronized (this) {
            if (window == 0) return false;
            if (!isActive()) Intuition.activate(window);
        }
        return true;
    }

    @Override
    public boolean isActive() {
        return active() == this;
    }

    @Override
    public void setResizable(boolean resizable) {
        if (this.resizable == resizable) return;
        this.resizable = resizable;
        again();
    }

    @Override
    public synchronized void setSizeConstraints(int minW, int minH, int maxW, int maxH) {
        minWidth = minW;
        minHeight = minH;
        maxWidth = maxW;
        maxHeight = maxH;
        limits();
    }

    @Override
    public void updateIconImages() {
    }

    @Override
    public void setOpacity(float opacity) {
    }

    @Override
    public void setOpaque(boolean opaque) {
    }

    @Override
    public void enterFullScreenMode() {
    }

    @Override
    public void exitFullScreenMode() {
    }

    @Override
    public boolean isFullScreenMode() {
        return false;
    }

    @Override
    public void setWindowState(int state) {
        if (!peer.isVisible()) return;
        if ((state & Frame.MAXIMIZED_BOTH) == Frame.MAXIMIZED_BOTH) {
            if (normal != null) return;
            normal = new Rectangle(bounds);
            Rectangle r = peer.getMaximizedBounds();
            setBounds(r.x, r.y, r.width, r.height);
            peer.notifyZoom(true);
        } else if (normal != null) {
            Rectangle r = normal;
            normal = null;
            setBounds(r.x, r.y, r.width, r.height);
            peer.notifyZoom(false);
        }
    }

    @Override
    public long getLayerPtr() {
        return 0;
    }

    @Override
    public LWWindowPeer getPeer() {
        return peer;
    }

    @Override
    public boolean isUnderMouse() {
        return underMouse() == this;
    }

    // ---- The pointer ----

    synchronized void setCursor(Cursor c) {
        if (c == cursor || c.getType() >= 0 && c.getType() == cursor.getType()) return;
        cursor = c;
        if (!dragging) show(c);
    }

    /** While something is dragged, null: that is over. */
    void setDragCursor(Cursor c) {
        synchronized (this) {
            dragging = c != null;
            show(c == null ? cursor : c);
        }
        if (c == null) AmigaToolkit.getLWToolkit().getCursorManager().updateCursorLater(peer);
    }

    private void show(Cursor c) {
        if (window == 0) return;
        if (c instanceof AmigaCursor) {
            AmigaCursor p = (AmigaCursor) c;
            Intuition.setPicture(window, p.pixels(), p.width(), p.height(), p.hotX(), p.hotY());
        } else if (c instanceof DropCursor) ((DropCursor) c).show(window);
        else Intuition.setPointer(window, c.getType() < 0 ? Cursor.DEFAULT_CURSOR : c.getType());
    }

    // ---- Drag and drop ----

    /** For icons of the Workbench. */
    synchronized void takeIcons(boolean takes) {
        takesIcons = takes && !popup;
        if (window != 0) Intuition.takeIcons(window, takesIcons);
    }

    /** The window in which a component is, null: none that is open. */
    static AmigaWindow of(Component c) {
        while (c != null && !(c instanceof Window)) c = c.getParent();
        synchronized (windows) {
            for (AmigaWindow w : windows) if (w.target == c) return w;
        }
        return null;
    }

    Window target() {
        return target;
    }

    boolean isBlocked() {
        return blocked;
    }

    int screenX(int x) {
        return bounds.x + x;
    }

    int screenY(int y) {
        return bounds.y + y;
    }

    /** Is a button down that Java knows about? */
    static boolean isButtonDown() {
        AmigaWindow w = pressed;
        return w != null && w.buttons != 0;
    }

    /** The component where a button (0: all) went down is not told that it is up. */
    static void letGo(int button) {
        AmigaWindow w = pressed;
        if (w == null) return;
        w.buttons = button == 0 ? 0 : w.buttons & ~(1 << button - 1);
        if (w.buttons == 0) pressed = null;
    }

    interface Release {
        void at(int x, int y, int mods);
    }

    /** Where the last button went up. */
    private static volatile int[] release = new int[3];

    static void releasedAt(Release r) {
        int[] last = release;
        r.at(last[0], last[1], last[2]);
    }

    // ---- Events; the thread of the toolkit calls these ----

    private int clicks, lastButton, lastX, lastY;
    private volatile int buttons;
    private long lastPress;

    void event(int[] e) {
        if (AmigaDrag.input(this, e)) return;
        switch (e[0]) {
        case Intuition.ICONS:
            byte[][] files = Intuition.icons();
            if (files != null && !blocked) AmigaDrop.icons(this, files, screenX(e[2]), screenY(e[3]));
            break;
        case Intuition.CLOSE:
            if (!blocked) SunToolkit.postEvent(SunToolkit.targetToAppContext(target), new WindowEvent(target, WindowEvent.WINDOW_CLOSING));
            break;
        case Intuition.SHAPE:
            synchronized (this) {
                bounds = new Rectangle(e[2], e[3], e[4], e[5]);
            }
            peer.notifyReshape(e[2], e[3], e[4], e[5]);
            break;
        case Intuition.ACTIVE:
            activated();
            break;
        case Intuition.INACTIVE:
            deactivated(e[2] == 0 ? null : find(e[2] & 0xffffffffL));
            break;
        case Intuition.BUTTON:
            AmigaWindow b = receiver(e[4], e[5]);
            b.button(e[2], e[3] != 0, e[4] + bounds.x - b.bounds.x, e[5] + bounds.y - b.bounds.y, e[6]);
            break;
        case Intuition.MOVE:
            AmigaWindow m = receiver(e[2], e[3]);
            m.moved(e[2] + bounds.x - m.bounds.x, e[3] + bounds.y - m.bounds.y, e[4]);
            break;
        case Intuition.WHEEL:
            AmigaWindow t = receiver(e[2], e[3]);
            t.peer.notifyMouseWheelEvent(System.currentTimeMillis(), e[2] + bounds.x - t.bounds.x, e[3] + bounds.y - t.bounds.y,
                    bounds.x + e[2], bounds.y + e[3],
                    modifiers(e[5]), MouseWheelEvent.WHEEL_UNIT_SCROLL, 3, e[4], e[4], null);
            break;
        case Intuition.MENU:
            AmigaMenu.Lines lines = menus;
            if (lines != null && !blocked) lines.chosen(e[2]);
            break;
        case Intuition.KEY:
            keyWindow().key(e[2], e[3] != 0, e[4], e[5], e[6]);
            break;
        }
    }

    /** The window for a click or a movement: Intuition tells them the active one only. */
    private AmigaWindow receiver(int x, int y) {
        AmigaWindow w = pressed;
        if (w != null && w.window != 0) return w;
        w = find(Intuition.at(bounds.x + x, bounds.y + y));
        return w == null || w.blocked ? this : w;
    }

    /** Menus and other small windows get no keys. */
    private AmigaWindow keyWindow() {
        AmigaWindow w = this;
        while (w.popup && w.owner != null) w = w.owner;
        return w;
    }

    private void activated() {
        AmigaWindow before;
        if (popup) {
            // The window it belongs to stays the active one for Java
            popupActive = true;
            return;
        }
        synchronized (windows) {
            before = active;
            active = this;
            // (to the end)
            if (windows.remove(this)) windows.add(this);
        }
        if (blocked) {
            // The keys belong to the dialog
            LWWindowPeer blocker = peer.getBlocker();
            if (blocker != null) {
                AmigaWindow w = (AmigaWindow) blocker.getPlatformWindow();
                w.toFront();
                w.requestWindowFocus();
            }
            return;
        }
        if (before == this) return;
        peer.notifyActivation(true, before == null || before == this ? null : before.peer);
    }

    private void deactivated(AmigaWindow next) {
        if (popup) {
            popupActive = false;
            return;
        }
        if (next != null && next.popup && next.keyWindow() == this) return;
        allKeysUp();
        synchronized (windows) {
            if (active == this) active = null;
        }
        // If it is another window of this program, its event comes next and
        // the menu of this one closes with the first button
        peer.notifyActivation(false, null);
    }

    private boolean inside(int x, int y) {
        Insets i = insets;
        return x >= i.left && y >= i.top && x < bounds.width - i.right && y < bounds.height - i.bottom;
    }

    /** Enters or leaves the inner part of the window. */
    private void cross(int x, int y, int mods) {
        boolean in = inside(x, y), was;
        AmigaWindow old = null;
        synchronized (windows) {
            was = underMouse == this;
            if (in && !was) {
                old = underMouse;
                underMouse = this;
            } else if (!in && was) underMouse = null;
        }
        long when = System.currentTimeMillis();
        if (old != null) old.peer.notifyMouseEvent(MouseEvent.MOUSE_EXITED, when, MouseEvent.NOBUTTON, x + bounds.x - old.bounds.x,
                y + bounds.y - old.bounds.y, bounds.x + x, bounds.y + y, mods, 0, false, null);
        if (in != was) peer.notifyMouseEvent(in ? MouseEvent.MOUSE_ENTERED : MouseEvent.MOUSE_EXITED, when, MouseEvent.NOBUTTON,
                x, y, bounds.x + x, bounds.y + y, mods, 0, false, null);
    }

    private void moved(int x, int y, int qualifier) {
        int mods = modifiers(qualifier);
        if (buttons == 0) rightButton(x, y);
        cross(x, y, mods);
        long when = System.currentTimeMillis();
        int absX = bounds.x + x, absY = bounds.y + y;
        if (buttons != 0) {
            int button = (buttons & 1) != 0 ? 1 : (buttons & 4) != 0 ? 3 : 2;
            peer.notifyMouseEvent(MouseEvent.MOUSE_DRAGGED, when, button, x, y, absX, absY, mods, clicks, false, null);
        } else if (inside(x, y)) {
            peer.notifyMouseEvent(MouseEvent.MOUSE_MOVED, when, MouseEvent.NOBUTTON, x, y, absX, absY, mods, 0, false, null);
        }
    }

    private void button(int button, boolean down, int x, int y, int qualifier) {
        long when = System.currentTimeMillis();
        int bit = 1 << button - 1;
        if (down) {
            if (!inside(x, y)) {
                peer.notifyNCMouseDown();
                return;
            }
            cross(x, y, modifiers(qualifier));
            if (button == lastButton && when - lastPress <= Intuition.screen()[4] && Math.abs(x - lastX) < 5 && Math.abs(y - lastY) < 5) clicks++;
            else clicks = 1;
            lastButton = button;
            lastPress = when;
            lastX = x;
            lastY = y;
            buttons |= bit;
            pressed = this;
        } else {
            if ((buttons & bit) == 0) return;
            release = new int[] { bounds.x + x, bounds.y + y, modifiers(qualifier) };
            buttons &= ~bit;
            if (buttons == 0) {
                pressed = null;
                // (a drag may have begun just now)
                AmigaDrag.released(release[0], release[1], release[2]);
            }
        }
        peer.notifyMouseEvent(down ? MouseEvent.MOUSE_PRESSED : MouseEvent.MOUSE_RELEASED, when, button, x, y,
                bounds.x + x, bounds.y + y, modifiers(qualifier), clicks, down && button == 3, null);
        if (!down && buttons == 0) cross(x, y, modifiers(qualifier));
    }

    /** From an Intuition qualifier, and the buttons that are down. */
    int modifiers(int qualifier) {
        int m = 0;
        if ((qualifier & 0x0003) != 0) m |= InputEvent.SHIFT_DOWN_MASK;
        if ((qualifier & 0x0008) != 0) m |= InputEvent.CTRL_DOWN_MASK;
        if ((qualifier & 0x0030) != 0) m |= InputEvent.ALT_DOWN_MASK;
        if ((qualifier & 0x00C0) != 0) m |= InputEvent.META_DOWN_MASK;
        if ((buttons & 1) != 0) m |= InputEvent.BUTTON1_DOWN_MASK;
        if ((buttons & 2) != 0) m |= InputEvent.BUTTON2_DOWN_MASK;
        if ((buttons & 4) != 0) m |= InputEvent.BUTTON3_DOWN_MASK;
        return m;
    }

    /** The keys that are down (raw codes), with the code and character of their KEY_PRESSED. */
    private final boolean[] held = new boolean[128];
    private final char[] heldCode = new char[128], heldChar = new char[128];

    private void key(int code, boolean down, int character, int plain, int qualifier) {
        if (code < 0 || code > 127) return;
        if (!down) {
            keyUp(code, qualifier);
            return;
        }
        char c = character < 0 ? KeyEvent.CHAR_UNDEFINED : character == 13 ? '\n'
                : character < 128 ? (char) character : new String(new byte[] { (byte) character }, charset()).charAt(0);
        int vk = held[code] ? heldCode[code] : Keys.code(code, qualifier, character, plain);
        if (vk == KeyEvent.VK_UNDEFINED && c == KeyEvent.CHAR_UNDEFINED) return;
        held[code] = true;
        heldCode[code] = (char) vk;
        heldChar[code] = c;
        int mods = modifiers(qualifier);
        long when = System.currentTimeMillis();
        peer.notifyKeyEvent(KeyEvent.KEY_PRESSED, when, mods, vk, c, Keys.location(code));
        if (c != KeyEvent.CHAR_UNDEFINED) peer.notifyKeyEvent(KeyEvent.KEY_TYPED, when, mods, KeyEvent.VK_UNDEFINED, c, KeyEvent.KEY_LOCATION_UNKNOWN);
        // This key is down as long as its light is on
        if (code == Keys.CAPS_LOCK) keyUp(code, qualifier);
    }

    private void keyUp(int code, int qualifier) {
        if (!held[code]) return;
        held[code] = false;
        peer.notifyKeyEvent(KeyEvent.KEY_RELEASED, System.currentTimeMillis(), modifiers(qualifier), heldCode[code], heldChar[code], Keys.location(code));
    }

    /** Another window gets the keys now, also their release. */
    private void allKeysUp() {
        for (int i = 0; i < held.length; i++) keyUp(i, 0);
    }
}

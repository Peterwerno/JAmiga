/*
 * File:    java17/desktop/sun/awt/amiga/AmigaToolkit.java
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

import java.awt.AWTException;
import java.awt.CheckboxMenuItem;
import java.awt.Component;
import java.awt.Cursor;
import java.awt.Desktop;
import java.awt.Dialog;
import java.awt.Dimension;
import java.awt.FileDialog;
import java.awt.GraphicsConfiguration;
import java.awt.GraphicsDevice;
import java.awt.HeadlessException;
import java.awt.Image;
import java.awt.Insets;
import java.awt.Menu;
import java.awt.MenuBar;
import java.awt.SystemColor;
import java.awt.MenuItem;
import java.awt.Point;
import java.awt.PopupMenu;
import java.awt.SystemTray;
import java.awt.Taskbar;
import java.awt.TrayIcon;
import java.awt.Window;
import java.awt.datatransfer.Clipboard;
import java.awt.dnd.DragGestureEvent;
import java.awt.dnd.DragGestureListener;
import java.awt.dnd.DragGestureRecognizer;
import java.awt.dnd.DragSource;
import java.awt.dnd.DropTarget;
import java.awt.dnd.MouseDragGestureRecognizer;
import java.awt.dnd.peer.DragSourceContextPeer;
import java.awt.font.TextAttribute;
import java.awt.im.InputMethodHighlight;
import java.awt.im.spi.InputMethodDescriptor;
import java.awt.peer.CheckboxMenuItemPeer;
import java.awt.peer.DesktopPeer;
import java.awt.peer.FileDialogPeer;
import java.awt.peer.FontPeer;
import java.awt.peer.MenuBarPeer;
import java.awt.peer.MenuItemPeer;
import java.awt.peer.MenuPeer;
import java.awt.peer.PopupMenuPeer;
import java.awt.peer.RobotPeer;
import java.awt.peer.SystemTrayPeer;
import java.awt.peer.TaskbarPeer;
import java.awt.peer.TrayIconPeer;
import java.io.File;
import java.io.IOException;
import java.net.URI;
import java.util.Map;
import sun.awt.PlatformFont;
import sun.awt.SunToolkit;
import sun.awt.datatransfer.DataTransferer;
import sun.lwawt.LWComponentPeer;
import sun.lwawt.LWCursorManager;
import sun.lwawt.LWToolkit;
import sun.lwawt.LWWindowPeer;
import sun.lwawt.PlatformComponent;
import sun.lwawt.PlatformDropTarget;
import sun.lwawt.PlatformWindow;
import sun.lwawt.SecurityWarningWindow;

/**
 * java.awt on Intuition. Only windows belong to the system; all components in
 * them are drawn by Java (sun.lwawt, as on the Mac).
 */
public final class AmigaToolkit extends LWToolkit {
    private static final PlatformComponent NOTHING = new PlatformComponent() {
        @Override
        public void initialize(PlatformWindow window) {
        }

        @Override
        public void setBounds(int x, int y, int w, int h) {
        }

        @Override
        public void dispose() {
        }
    };

    /** The last key pressed together with Alt did something, for example opened a menu. */
    private boolean altUsed, altWatched;

    /**
     * Swing asks whether a typed character belongs into a text. Many keymaps of
     * the Amiga have the at sign, brackets and accents on keys with Alt.
     */
    @Override
    public boolean isPrintableCharacterModifiersMask(int mods) {
        boolean alt = (mods & java.awt.event.InputEvent.ALT_MASK) != 0, control = (mods & java.awt.event.InputEvent.CTRL_MASK) != 0;
        return alt && !control ? !altUsed : super.isPrintableCharacterModifiersMask(mods);
    }

    /** Called for each window: looks from the first one on which keys with Alt are used otherwise. */
    private void watchAlt() {
        if (altWatched) return;
        altWatched = true;
        java.awt.KeyboardFocusManager.getCurrentKeyboardFocusManager().addKeyEventPostProcessor(e -> {
            if (e.getID() == java.awt.event.KeyEvent.KEY_PRESSED) altUsed = e.isAltDown() && e.isConsumed();
            return false;
        });
    }

    private final LWCursorManager pointers = new LWCursorManager() {
        @Override
        protected Point getCursorPosition() {
            int[] place = new int[2];
            Intuition.mouse(place);
            return new Point(place[0], place[1]);
        }

        @Override
        protected void setCursor(Cursor cursor) {
            AmigaWindow window = AmigaWindow.underMouse();
            if (window == null) return;
            window.setCursor(cursor == null ? Cursor.getDefaultCursor() : cursor);
        }
    };

    public AmigaToolkit() {
        init();
    }

    // ---- The thread ----

    private final int[] event = new int[8];

    @Override
    protected void platformInit() {
        Intuition.begin();
    }

    @Override
    protected void platformRunMessage() {
        Intuition.next(event);
        if (event[0] == Intuition.NOTHING) return;
        AmigaWindow window = AmigaWindow.find(event[1] & 0xffffffffL);
        if (window != null) window.event(event);
    }

    @Override
    protected void platformShutdown() {
        Intuition.wake();
    }

    @Override
    protected void platformCleanup() {
        Intuition.end();
    }

    /** Waits until all events have been given to Java (java.awt.Robot). */
    @Override
    protected boolean syncNativeQueue(long timeout) {
        try {
            Thread.sleep(Math.min(50, Math.max(1, timeout)));
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        return false;
    }

    // ---- Windows ----

    @Override
    protected PlatformWindow createPlatformWindow(LWWindowPeer.PeerType type) {
        watchAlt();
        return new AmigaWindow(type == LWWindowPeer.PeerType.SIMPLEWINDOW);
    }

    @Override
    protected PlatformComponent createPlatformComponent() {
        return NOTHING;
    }

    @Override
    protected PlatformComponent createLwPlatformComponent() {
        return NOTHING;
    }

    @Override
    protected PlatformWindow getPlatformWindowUnderMouse() {
        return AmigaWindow.underMouse();
    }

    @Override
    protected SecurityWarningWindow createSecurityWarning(Window owner, LWWindowPeer peer) {
        return null;
    }

    @Override
    public boolean areExtraMouseButtonsEnabled() {
        return true;
    }

    @Override
    public boolean isAlwaysOnTopSupported() {
        return true;
    }

    @Override
    public boolean isFrameStateSupported(int state) {
        return state == java.awt.Frame.NORMAL || state == java.awt.Frame.MAXIMIZED_BOTH;
    }

    @Override
    public boolean isModalityTypeSupported(Dialog.ModalityType type) {
        return true;
    }

    @Override
    public boolean isModalExclusionTypeSupported(Dialog.ModalExclusionType type) {
        return type == null || type == Dialog.ModalExclusionType.NO_EXCLUDE;
    }

    @Override
    public Insets getScreenInsets(GraphicsConfiguration config) {
        return ((sun.awt.CGraphicsDevice) config.getDevice()).getScreenInsets();
    }

    @Override
    public int getScreenResolution() {
        if (java.awt.GraphicsEnvironment.isHeadless()) throw new HeadlessException();
        return 96;
    }

    @Override
    public void sync() {
        Intuition.flush();
    }

    @Override
    public void beep() {
        Intuition.beep();
    }

    @Override
    public boolean isTraySupported() {
        return false;
    }

    // ---- Pointers ----

    @Override
    public LWCursorManager getCursorManager() {
        return pointers;
    }

    @Override
    public Cursor createCustomCursor(Image image, Point hot, String name) {
        return new AmigaCursor(image, hot, name);
    }

    @Override
    public Dimension getBestCursorSize(int width, int height) {
        return new Dimension(AmigaCursor.SIZE, AmigaCursor.SIZE);
    }

    @Override
    public int getMaximumCursorColors() {
        return 1 << 24;
    }

    // ---- The rest ----

    @Override
    protected FileDialogPeer createFileDialogPeer(FileDialog target) {
        return new AmigaFileDialog(target);
    }

    @Override
    public MenuPeer createMenu(Menu target) {
        return new AmigaMenu.Sub(target);
    }

    @Override
    public MenuBarPeer createMenuBar(MenuBar target) {
        return new AmigaMenu.Bar(target);
    }

    @Override
    public MenuItemPeer createMenuItem(MenuItem target) {
        return new AmigaMenu.Item(target);
    }

    @Override
    public CheckboxMenuItemPeer createCheckboxMenuItem(CheckboxMenuItem target) {
        return new AmigaMenu.Item(target);
    }

    @Override
    public PopupMenuPeer createPopupMenu(PopupMenu target) {
        return new AmigaMenu.Popup(target);
    }

    @Override
    public SystemTrayPeer createSystemTray(SystemTray target) {
        return null;
    }

    @Override
    public TrayIconPeer createTrayIcon(TrayIcon target) throws AWTException {
        throw new AWTException("There is no system tray");
    }

    /** LWToolkit says that there is a Desktop, so programs ask it what it can do: nothing (yet). */
    @Override
    public DesktopPeer createDesktopPeer(Desktop target) {
        return new DesktopPeer() {
            @Override
            public boolean isSupported(Desktop.Action action) {
                return false;
            }

            @Override
            public void open(File file) throws IOException {
                throw new IOException("Not supported");
            }

            @Override
            public void edit(File file) throws IOException {
                throw new IOException("Not supported");
            }

            @Override
            public void print(File file) throws IOException {
                throw new IOException("Not supported");
            }

            @Override
            public void mail(URI address) throws IOException {
                throw new IOException("Not supported");
            }

            @Override
            public void browse(URI address) throws IOException {
                throw new IOException("Not supported");
            }
        };
    }

    @Override
    public TaskbarPeer createTaskbarPeer(Taskbar target) {
        return new TaskbarPeer() {
            @Override
            public boolean isSupported(Taskbar.Feature feature) {
                return false;
            }
        };
    }

    @Override
    public RobotPeer createRobot(GraphicsDevice screen) {
        return new AmigaRobot();
    }

    @Override
    public DataTransferer getDataTransferer() {
        return AmigaClipboard.transferer();
    }

    /** As in Swing's own look; the built-in ones are those of Windows 95. */
    @Override
    protected void loadSystemColors(int[] colors) {
        int light = 0xFFEEEEEE;
        colors[SystemColor.MENU] = colors[SystemColor.CONTROL] = light;
        colors[SystemColor.TEXT] = 0xFFFFFFFF;
        colors[SystemColor.TEXT_HIGHLIGHT] = 0xFFB8CFE5;
        colors[SystemColor.TEXT_HIGHLIGHT_TEXT] = 0xFF000000;
        colors[SystemColor.INFO] = 0xFFFFFFE1;
    }

    @Override
    public Clipboard createPlatformClipboard() {
        return new AmigaClipboard();
    }

    @Override
    protected PlatformDropTarget createDropTarget(DropTarget target, Component component, LWComponentPeer<?, ?> peer) {
        PlatformWindow window = peer == null ? null : peer.getPlatformWindow();
        if (!(window instanceof AmigaWindow)) return () -> { };
        ((AmigaWindow) window).takeIcons(true);
        return () -> ((AmigaWindow) window).takeIcons(false);
    }

    @Override
    public DragSourceContextPeer createDragSourceContextPeer(DragGestureEvent event) {
        return new AmigaDrag(event);
    }

    @Override
    @SuppressWarnings("unchecked")
    public <T extends DragGestureRecognizer> T createDragGestureRecognizer(Class<T> kind, DragSource source, Component c,
            int actions, DragGestureListener listener) {
        return kind == MouseDragGestureRecognizer.class ? (T) new AmigaDrag.Gesture(source, c, actions, listener) : null;
    }

    @Override
    public FontPeer getFontPeer(String name, int style) {
        return new PlatformFont(name, style) {
            @Override
            protected char getMissingGlyphCharacter() {
                return '\ufffd';
            }
        };
    }

    @Override
    public InputMethodDescriptor getInputMethodAdapterDescriptor() {
        return null;
    }

    @Override
    public Map<TextAttribute, ?> mapInputMethodHighlight(InputMethodHighlight highlight) {
        return null;
    }

    @Override
    protected void initializeDesktopProperties() {
        super.initializeDesktopProperties();
        // Smooth edges for the letters of Swing
        java.awt.RenderingHints hints = new java.awt.RenderingHints(java.awt.RenderingHints.KEY_TEXT_ANTIALIASING,
                java.awt.RenderingHints.VALUE_TEXT_ANTIALIAS_ON);
        desktopProperties.put(SunToolkit.DESKTOPFONTHINTS, hints);
        desktopProperties.put("awt.multiClickInterval", Intuition.screen()[4]);
        desktopProperties.put("DnD.isDragImageSupported", Boolean.FALSE);
        DropCursor.addTo(desktopProperties);
    }
}

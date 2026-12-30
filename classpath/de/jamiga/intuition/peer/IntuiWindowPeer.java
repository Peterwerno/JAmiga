/*
 * IntuiWindowPeer.java
 *
 * Created on 5. MŠrz 2005, 10:48
 */

package de.jamiga.intuition.peer;

import de.jamiga.intuition.*;
import de.jamiga.msg.*;
import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 *
 * @author  peter
 */
public class IntuiWindowPeer extends IntuiContainerPeer implements WindowPeer {
    /** The default window flags for "invisible" windows */
    public static final int WIN_FLAGS = de.jamiga.intuition.Window.WINDOW_FLAG_BORDERLESS |
                                        de.jamiga.intuition.Window.WINDOW_FLAG_REPORTMOUSE;
    /** The default event flags for "invisible" windows */
    public static final int WIN_EVENTS= de.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_CHANGEWINDOW |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_GADGETUP |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE |
                                        de.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY;
    
    /** Stores the related intuition Window */
    protected de.jamiga.intuition.Window win;
    /** Stores an associated listener */
    WindowPortListener listener;
    /** Stores the window's menu bar */
    protected MenuBar menu;
    
    /**
     * One listener process per window.
     *
     * On the Amiga a Java thread is an exec process, and the IDCMP port of a
     * window signals the task that opened the window. So the listener opens
     * the window itself, is the only one that waits on and reads its port,
     * and closes the window again when it is stopped. Other threads (the
     * event dispatch thread, application threads) only draw into the window
     * or change its size and title; de.jamiga.intuition.Window and RastPort
     * serialize those calls with the window's monitor, so nothing is drawn
     * into a window that is being closed.
     */
    class WindowPortListener extends Thread {
        /** The window's IDCMP port (owned by this process) */
        WindowMessagePort port;
        /** Stores the system's event queue */
        EventQueue queue;
        /** Set once the window was opened (or opening failed) */
        boolean started;
        /** Set when the window could be opened */
        boolean opened;
        /** Waits for messages, the last one is done */
        volatile boolean idle;
        /** Set by stopListener() */
        boolean stopping;
        
        /**
         * Creates the listener, starts its process and waits until the
         * window is open.
         *
         * @param queue (EventQueue) the system event queue
         */
        public WindowPortListener(EventQueue queue) {
            super("Intuition window listener");
            this.queue = queue;
            synchronized(this) {
                this.start();
                while(!started) {
                    try {
                        this.wait();
                    }
                    catch (InterruptedException ie) {}
                }
            }
        }
        
        /**
         * the main running routine
         */
        public void run() {
            try {
                win.open();
                this.port = (WindowMessagePort)win.getMessagePort();
                opened = true;
                win.userData = IntuiWindowPeer.this;
                if(drops) win.acceptIcons();
            }
            catch (Exception e) {
                System.out.println("JAmiga: cannot open window: " + e);
            }
            synchronized(this) {
                started = true;
                this.notifyAll();
            }
            if(!opened) return;
            // The program planned its layout with the insets known before
            // the window was open; keep the inner size it asked for
            boolean resized = fitToInsets();
            int w = width, h = height;
            syncBounds();
            // The window is new: let the component draw itself (after a
            // correction of the size that happens with its NEWSIZE message)
            if(!resized && (width != w || height != h)) layoutAgain();     // limited to the screen
            else if(!resized) queue.postEvent(new PaintEvent(component, PaintEvent.PAINT, new Rectangle(0, 0, width, height)));
            
            // The message is copied into this array and replied at once, the
            // event is handled by the dispatch thread
            int[] msg = new int[WindowMessagePort.SIZE];
            while(!stopping) {
                try {
                    idle = true;
                    port.waitMsg(msg);
                    idle = false;
                }
                catch (Exception e) {
                    // Only stopListener() and the VM's exit interrupt this
                    // process: both mean "close the window and end".
                    // (Looping on at exit kept System.exit() waiting forever.)
                    break;
                }
                
                if(drops) iconsDropped();
                int type = msg[WindowMessagePort.CLASS], code = msg[WindowMessagePort.CODE];
                int qualifier = msg[WindowMessagePort.QUALIFIER];
                int mouseX = msg[WindowMessagePort.MOUSE_X], mouseY = msg[WindowMessagePort.MOUSE_Y];
                try {
                    if(type == de.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY && (code & 0x80) != 0) {
                        keyUp(code & 0x7F, qualifier);
                        // (a drag wants to know about shift and control)
                        if(drag == null) continue;
                    }
                    IntuiPopup menu = popup;
                    IntuiDrag d = drag;
                    if(d != null && dragged(d, type, code, mouseX, mouseY, modifiers(qualifier))) continue;
                    if(menu == null || !popupMessage(menu, type, code, mouseX, mouseY, qualifier, msg[WindowMessagePort.WINDOW]))
                        handleMessage(type, code, mouseX, mouseY, qualifier, msg[WindowMessagePort.KEY], msg[WindowMessagePort.PLAIN_KEY]);
                }
                catch (Exception e) {
                    System.out.println("JAmiga: window event failed: " + e);
                    e.printStackTrace(System.out);
                }
            }
            
            IntuiPopup menu = popup;
            if(menu != null) menu.close();
            dragged(drag, de.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW, 0, 0, 0, 0);
            // Drop pending messages and close the window in this process,
            // which owns the port and its signal
            try {
                Message m;
                while((m = port.getMsg()) != null) m.reply();
            }
            catch (Exception e) {}
            try {
                win.close();
            }
            catch (Exception e) {}
        }
        
        /** Icons of the Workbench are on the window now */
        private void iconsDropped() {
            int[] place = new int[2];
            String[] names;
            while((names = win.getIcons(place)) != null) IntuiDrag.icons(IntuiWindowPeer.this, names, place[0], place[1]);
        }

        /**
         * Hands a message to the drag that began in this window
         *
         * @return false when the window has to handle it
         */
        private synchronized boolean dragged(IntuiDrag d, int type, int code, int x, int y, int mods) {
            return d != null && d.owner == IntuiWindowPeer.this && d.input(type, code, x, y, mods);
        }

        /** Where the button was released last */
        private int upX, upY, upMods;

        /** The begin of a drag: the button may be up again already */
        synchronized void dragBegins(IntuiDrag d) {
            drag = d;
            dragBegan = true;
            if(pressedButton == 0) d.input(upX, upY, upMods, true, false);
            else d.input(clickX, clickY, 0, false, false);
        }

        /** The component that got the press gets nothing any more */
        synchronized void dragEnds() {
            drag = null;
            pressedButton = 0;
            pressedOn = clickOn = null;
        }

        /** Notes that the button is up, for a drag that begins now */
        private synchronized void released(int x, int y, int mods) {
            upX = x;
            upY = y;
            upMods = mods;
            pressedButton = 0;
            pressedOn = null;
            if(drag != null && drag.owner == IntuiWindowPeer.this) drag.input(x, y, mods, true, false);
        }

        /**
         * Hands a message to the open popup menu
         *
         * @return false when the window has to handle it
         */
        private boolean popupMessage(IntuiPopup menu, int type, int code, int mouseX, int mouseY, int qualifier, int source) {
            if(!menu.handle(type, code, mouseX, mouseY, modifiers(qualifier), source)) {
                // Another window is active now. The message may come from the
                // menu's window; the window itself lost the activity before.
                return !win.isSource(source) && type != de.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW;
            }
            // The component that got the press also gets the release, but
            // no click
            Component c = pressedOn;
            if(type == de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS && code == (pressedButton | 0x80) && c != null) {
                locate(c);
                int mods = modifiers(qualifier) | (pressedButton == 0x69 ? InputEvent.BUTTON3_MASK :
                                                   pressedButton == 0x68 ? InputEvent.BUTTON1_MASK : InputEvent.BUTTON2_MASK);
                postMouse(c, MouseEvent.MOUSE_RELEASED, System.currentTimeMillis(), mods, mouseX, mouseY, clickCount, false);
                pressedButton = 0;
                pressedOn = null;
            }
            return true;
        }

        /**
         * Turns an IDCMP message into AWT events
         *
         * @param type (int) the IDCMP class
         * @param code (int) the IDCMP code
         * @param mouseX (int) mouse position in the window
         * @param mouseY (int)
         * @param qualifier (int) shift, alt, control and mouse button state
         * @param key (int) the character of a key, -1: none
         * @param plain (int) the one it has without shift and the others
         */
        void handleMessage(int type, int code, int mouseX, int mouseY, int qualifier, int key, int plain) {
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW) != 0 && !skipActive) {
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_ACTIVATED));
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_GAINED_FOCUS));
            }
            
            if((type & (de.jamiga.intuition.Window.WINDOW_EVENT_ACTIVEWINDOW |
                        de.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW)) != 0) skipActive = false;
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_INACTIVEWINDOW) != 0) {
                allKeysUp();
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_LOST_FOCUS));
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_DEACTIVATED));
            }
            
            if((type & INPUT) != 0) {
                // A modal dialog keeps the other windows from getting input
                Dialog d = IntuiDialogPeer.blocked((java.awt.Window)component);
                if(d != null) {
                    if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS) != 0 && (code & 0x80) == 0 &&
                       d.getPeer() instanceof IntuiWindowPeer) {
                        IntuiWindowPeer p = (IntuiWindowPeer)d.getPeer();
                        p.toFront();
                        if(p.win != null) p.win.activate();
                    }
                    if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS) != 0) {
                        pressedButton = 0;
                        pressedOn = null;
                    }
                    type &= ~INPUT;
                }
            }
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_CLOSE) != 0) {
                queue.postEvent(new WindowEvent((java.awt.Window)component, WindowEvent.WINDOW_CLOSING));
            }
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK) != 0) menuPicked(code, modifiers(qualifier));
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_NEWSIZE) != 0) {
                // The user resized the window: new bounds for the component
                // (Component.setBounds sends COMPONENT_RESIZED), then lay
                // out, clear and draw everything again
                syncBounds();
                layoutAgain();
            }
            else if((type & de.jamiga.intuition.Window.WINDOW_EVENT_CHANGEWINDOW) != 0) {
                syncBounds();       // moved
            }
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY) != 0) {
                // The mouse wheel, as NewMouse and others send it
                if(code >= 0x7A && code <= 0x7D)
                    mouseWheel((code & 1) == 0 ? -1 : 1, modifiers(qualifier), mouseX, mouseY);
                else if((code & 0x80) == 0) keyDown(code, qualifier, key, plain);
            }
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS) != 0) {
                // IECODE_LBUTTON 0x68, RBUTTON 0x69, MBUTTON 0x6A; +0x80 = released
                int button = code & 0x7F;
                int mods = modifiers(qualifier);
                if(button == 0x68) mods |= InputEvent.BUTTON1_MASK;
                else if(button == 0x69) mods |= InputEvent.BUTTON3_MASK;
                else if(button == 0x6A) mods |= InputEvent.BUTTON2_MASK;
                else return;
                mouseButton(button, (code & 0x80) == 0, mods, mouseX, mouseY);
            }
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE) != 0)
                mouseMoved(modifiers(qualifier), mouseX, mouseY);
            
            if((type & de.jamiga.intuition.Window.WINDOW_EVENT_REFRESH) != 0 && !refreshOfSize()) {
                queue.postEvent(new PaintEvent(component, PaintEvent.PAINT, new Rectangle(0, 0, width, height)));
            }
        }
        
        /** A window of Swing, with shortcuts that begin with alt */
        private final boolean swing = isSwing(component.getClass());

        private boolean isSwing(Class c) {
            for(; c != null; c = c.getSuperclass()) if(c.getName().startsWith("javax.swing.")) return true;
            return false;
        }

        /** The keys that are down (raw codes), with the code and character of their KEY_PRESSED */
        private final boolean[] held = new boolean[128];
        private final char[] heldCode = new char[128], heldChar = new char[128];

        /** One of the qualifiers of the Amiga: left shift 0x60 ... right Amiga 0x67 */
        private boolean isQualifier(int code) {
            return code >= 0x60 && code <= 0x67;
        }

        /**
         * A key went down, or repeats
         *
         * @param code (int) its raw code
         * @param key (int) its character, -1: none
         * @param plain (int) its character without shift and the others
         */
        private void keyDown(int code, int qualifier, int key, int plain) {
            if(isQualifier(code)) qualifier |= 1 << code - 0x60;
            // Without the menu button Intuition ignores the shortcuts too
            if(trapped && (qualifier & 0x0080) != 0 && key >= 0 && shortcut((char)key, modifiers(qualifier))) return;
            boolean again = held[code];
            // A program that is slower than the repeat would go on long after
            // the key is up
            if(again && queue.peekEvent(KeyEvent.KEY_PRESSED) != null) return;
            int vk = again ? heldCode[code] : keyCode(code, qualifier, key, plain);
            char c = key < 0 ? KeyEvent.CHAR_UNDEFINED : key == 13 ? '\n' : (char)key;
            if(vk == KeyEvent.VK_UNDEFINED && c == KeyEvent.CHAR_UNDEFINED) return;
            held[code] = true;
            heldCode[code] = (char)vk;
            heldChar[code] = c;
            long when = System.currentTimeMillis();
            int mods = modifiers(qualifier);
            queue.postEvent(new KeyEvent(component, KeyEvent.KEY_PRESSED, when, mods, vk, c, location(code)));
            if(c != KeyEvent.CHAR_UNDEFINED)
                queue.postEvent(new KeyEvent(component, KeyEvent.KEY_TYPED, when, mods, KeyEvent.VK_UNDEFINED, c));
            // This key is down as long as its light is on
            if(code == 0x62) keyUp(code, qualifier);
        }

        /**
         * A key went up: only of interest when this window got the press.
         * Not from handleMessage(), because a menu or a dialog may have
         * opened since then.
         */
        private void keyUp(int code, int qualifier) {
            if(code == 0x62 && !held[code]) keyDown(code, qualifier, -1, -1);
            if(!held[code]) return;
            held[code] = false;
            if(isQualifier(code)) qualifier &= ~(1 << code - 0x60);
            queue.postEvent(new KeyEvent(component, KeyEvent.KEY_RELEASED, System.currentTimeMillis(), modifiers(qualifier),
                                         heldCode[code], heldChar[code], location(code)));
        }

        /** Another window gets the keys now, also their release */
        private void allKeysUp() {
            for(int i = 0; i < held.length; i++) if(held[i]) keyUp(i, 0);
        }

        private int location(int code) {
            switch(code) {
                case 0x60: case 0x64: case 0x66: return KeyEvent.KEY_LOCATION_LEFT;
                case 0x61: case 0x65: case 0x67: return KeyEvent.KEY_LOCATION_RIGHT;
            }
            return NUMPAD.indexOf((char)code) >= 0 || code == 0x43 ? KeyEvent.KEY_LOCATION_NUMPAD : KeyEvent.KEY_LOCATION_STANDARD;
        }

        /** The VK_ code of a key: named after what it gives without shift and the others */
        private int keyCode(int code, int qualifier, int key, int plain) {
            if(code >= 0x01 && code <= 0x0A) plain = code == 0x0A ? '0' : '0' + code;      // French ones need shift
            // On many keyboards alt gives @ [ ] { } and others: that must not
            // be the shortcut of a menu
            if(swing && (qualifier & 0x0030) != 0 && key > 32 && key != plain) plain = key;
            int i = NUMPAD.indexOf((char)code);
            if(i >= 0) return NUMPAD_CODES[i];
            if(code >= 0x50 && code <= 0x59) return KeyEvent.VK_F1 + (code - 0x50);
            switch(code) {
                case 0x40: return KeyEvent.VK_SPACE;
                case 0x41: return KeyEvent.VK_BACK_SPACE;
                case 0x42: return KeyEvent.VK_TAB;
                case 0x43:
                case 0x44: return KeyEvent.VK_ENTER;
                case 0x45: return KeyEvent.VK_ESCAPE;
                case 0x46: return KeyEvent.VK_DELETE;
                case 0x4C: return KeyEvent.VK_UP;
                case 0x4D: return KeyEvent.VK_DOWN;
                case 0x4E: return KeyEvent.VK_RIGHT;
                case 0x4F: return KeyEvent.VK_LEFT;
                case 0x5F: return KeyEvent.VK_HELP;
                case 0x60:
                case 0x61: return KeyEvent.VK_SHIFT;
                case 0x62: return KeyEvent.VK_CAPS_LOCK;
                case 0x63: return KeyEvent.VK_CONTROL;
                case 0x64:
                case 0x65: return KeyEvent.VK_ALT;
                case 0x66:
                case 0x67: return KeyEvent.VK_META;
                // PC keyboards (AmigaOS 3.5 and later)
                case 0x47: return KeyEvent.VK_INSERT;
                case 0x48: return KeyEvent.VK_PAGE_UP;
                case 0x49: return KeyEvent.VK_PAGE_DOWN;
                case 0x4B: return KeyEvent.VK_F11;
                case 0x6F: return KeyEvent.VK_F12;
                case 0x70: return KeyEvent.VK_HOME;
                case 0x71: return KeyEvent.VK_END;
            }
            if(plain >= 'a' && plain <= 'z') return plain - 'a' + KeyEvent.VK_A;
            if((plain >= 'A' && plain <= 'Z') || (plain >= '0' && plain <= '9')) return plain;
            switch(plain) {
                case ',': case '-': case '.': case '/': case ';': case '=': case '[': case '\\': case ']':
                    return plain;       // the code is the character
                case '\'': return KeyEvent.VK_QUOTE;
                case '`': return KeyEvent.VK_BACK_QUOTE;
                case '#': return KeyEvent.VK_NUMBER_SIGN;
                case '+': return KeyEvent.VK_PLUS;
                case '<': return KeyEvent.VK_LESS;
            }
            return KeyEvent.VK_UNDEFINED;
        }

        /** Guards the fields for layoutAgain() */
        private final Object sizeLock = new Object();
        /** The window waits for its new layout: no need to ask again */
        private boolean layoutWaiting;
        /** Counts the new sizes, and when the last one came */
        private int sizes;
        private long sizedAt;
        /** How long it took to draw everything the last time (ms) */
        private long drawTime;
        /** A window that takes longer than this is not drawn for each size (ms) */
        private static final int SLOW = 100;

        /**
         * Lays out, clears and draws everything again, in the dispatch
         * thread. AmigaOS 4 changes the window while the user still pulls at
         * its size gadget and sends a message for each step. They come faster
         * than most windows can be drawn, so all that arrive until then
         * become one.
         */
        void layoutAgain() {
            synchronized(sizeLock) {
                sizes++;
                sizedAt = System.currentTimeMillis();
                if(layoutWaiting) return;
                layoutWaiting = true;
            }
            postLayout();
        }

        /**
         * A larger window sends a refresh message right after its new size.
         * layoutAgain() draws everything already, or has just begun to; the
         * window (smart refresh) keeps the rest of its contents itself.
         */
        private boolean refreshOfSize() {
            synchronized(sizeLock) {
                long since = System.currentTimeMillis() - sizedAt;
                return layoutWaiting || sizes > 0 && since >= 0 && since < 1000;
            }
        }

        private void postLayout() {
            // (one event: a separate PaintEvent could be merged with
            // one still waiting in the queue, before the clearing)
            queue.postEvent(new InvocationEvent(component, new Runnable() {
                public void run() {
                    if(sizeChanges()) {
                        // Other events have their turn in the meantime
                        try { Thread.sleep(20); } catch (InterruptedException e) {}
                        postLayout();
                        return;
                    }
                    layoutNow();
                    long start = System.currentTimeMillis();
                    drawNow();
                    drawTime = System.currentTimeMillis() - start;
                }
            }));
        }

        /** The user still changes the size, and drawing takes long */
        private boolean sizeChanges() {
            if(drawTime <= SLOW) return false;
            synchronized(sizeLock) {
                long rest = System.currentTimeMillis() - sizedAt;
                return rest >= 0 && rest < SLOW;
            }
        }

        private void layoutNow() {
            // The new places of the components are not drawn
            // one by one: all is cleared and drawn afterwards
            quiet = true;
            try {
                int n;
                do {
                    synchronized(sizeLock) {
                        n = sizes;
                    }
                    component.validate();
                } while(!layoutDone(n));
            }
            finally {
                quiet = false;
                synchronized(sizeLock) {
                    layoutWaiting = false;
                }
            }
        }

        /** Ends the waiting, unless there is a newer size than number n */
        private boolean layoutDone(int n) {
            synchronized(sizeLock) {
                if(n != sizes) return false;
                layoutWaiting = false;
                return true;
            }
        }

        private void drawNow() {
            Graphics g = component.getIgnoreRepaint() ? null : component.getGraphics();
            if(g != null) try {
                Insets in = getInsets();
                g.clearRect(in.left, in.top, component.getWidth() - in.left - in.right,
                            component.getHeight() - in.top - in.bottom);
            }
            finally {
                g.dispose();
            }
            paintTree(component, false);
        }

        /** Gives the component the window's real position and size */
        void syncBounds() {
            win.updateCoordinates();
            int nx = win.getX(), ny = win.getY(), nw = win.getWidth(), nh = win.getHeight();
            IntuiWindowPeer.this.x = nx;
            IntuiWindowPeer.this.y = ny;
            IntuiWindowPeer.this.width = nw;
            IntuiWindowPeer.this.height = nh;
            if(component.getX() != nx || component.getY() != ny ||
               component.getWidth() != nw || component.getHeight() != nh)
                component.setBounds(nx, ny, nw, nh);
        }

        /** The messages that a modal dialog keeps from other windows */
        static final int INPUT = de.jamiga.intuition.Window.WINDOW_EVENT_CLOSE |
                                 de.jamiga.intuition.Window.WINDOW_EVENT_MENUPICK |
                                 de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEBUTTONS |
                                 de.jamiga.intuition.Window.WINDOW_EVENT_MOUSEMOVE |
                                 de.jamiga.intuition.Window.WINDOW_EVENT_RAWKEY;
        
        /** The mouse button held down (IECODE without the up bit), 0 = none */
        int pressedButton;
        /** The component the button went down on: gets all until the release */
        Component pressedOn;
        /** The component under the mouse */
        Component entered;
        /** For double clicks: component, place and time of the last press */
        Component clickOn;
        int clickX, clickY, clickCount;
        long clickTime;
        /** Position of the component that find() returned, in the window */
        int hitX, hitY;
        
        /**
         * Finds the component under the mouse
         *
         * @return the component, null when outside of the window
         */
        Component find(int x, int y) {
            hitX = hitY = 0;
            if(x < 0 || y < 0 || x >= component.getWidth() || y >= component.getHeight()) return null;
            Component c = find((Container)component, 0, 0, x, y);
            return c == null ? component : c;
        }
        
        private Component find(Container k, int kx, int ky, int x, int y) {
            // The child of a ScrollPane is larger than the part in sight
            if(k.getPeer() instanceof IntuiScrollPanePeer && !((IntuiScrollPanePeer)k.getPeer()).inView(x - kx, y - ky)) return null;
            // The first component is on top
            for(int i = 0; i < k.getComponentCount(); i++) {
                Component c;
                try {
                    c = k.getComponent(i);
                }
                catch (ArrayIndexOutOfBoundsException e) {
                    break;      // removed in this moment
                }
                if(c == null || !c.isVisible()) continue;
                int cx = kx + c.getX(), cy = ky + c.getY();
                if(x < cx || y < cy || x >= cx + c.getWidth() || y >= cy + c.getHeight()) continue;
                if(c instanceof Container) {
                    Component in = find((Container)c, cx, cy, x, y);
                    if(in != null) return in;
                }
                // Lightweight components get their events from their container
                if(c.getPeer() instanceof IntuiComponentPeer) {
                    hitX = cx;
                    hitY = cy;
                    return c;
                }
            }
            return null;
        }
        
        /** Sets hitX and hitY to the position of a component */
        void locate(Component c) {
            hitX = hitY = 0;
            for(; c != null && !(c instanceof java.awt.Window); c = c.getParent()) {
                hitX += c.getX();
                hitY += c.getY();
            }
        }
        
        /** Sends a mouse event to a component (position in the window) */
        void postMouse(Component c, int id, long when, int mods, int x, int y, int clicks, boolean popup) {
            if(c.isEnabled()) queue.postEvent(new MouseEvent(c, id, when, mods, x - hitX, y - hitY, clicks, popup));
        }
        
        /** Tells if somebody wants MOUSE_CLICKED, MOUSE_ENTERED and MOUSE_EXITED */
        private boolean wantsMouse(Component c) {
            Object p = c.getPeer();
            return allMouse || p instanceof IntuiComponentPeer && ((IntuiComponentPeer)p).mouseWanted;
        }
        
        /** Tells if somebody wants MOUSE_MOVED and MOUSE_DRAGGED */
        private boolean wantsMotion(Component c) {
            Object p = c.getPeer();
            return allMotion || p instanceof IntuiComponentPeer && ((IntuiComponentPeer)p).motionWanted;
        }
        
        void mouseButton(int button, boolean down, int mods, int x, int y) {
            long when = System.currentTimeMillis();
            if(down) {
                Component c = find(x, y);
                if(c == null) return;
                pressedButton = button;
                pressedOn = c;
                if(c == clickOn && when - clickTime <= 500 && Math.abs(x - clickX) < 6 && Math.abs(y - clickY) < 4) clickCount++;
                else clickCount = 1;
                clickOn = c;
                clickTime = when;
                clickX = x;
                clickY = y;
                postMouse(c, MouseEvent.MOUSE_PRESSED, when, mods, x, y, clickCount, button == 0x69);
                return;
            }
            Component c = pressedOn;
            if(c != null) {
                locate(c);
                postMouse(c, MouseEvent.MOUSE_RELEASED, when, mods, x, y, clickCount, false);
                if(wantsMouse(c) && pressedButton == button && x >= hitX && y >= hitY && x < hitX + c.getWidth() && y < hitY + c.getHeight())
                    postMouse(c, MouseEvent.MOUSE_CLICKED, when, mods, x, y, clickCount, false);
            }
            released(x, y, mods);
        }
        
        void mouseMoved(int mods, int x, int y) {
            Component c = pressedOn;
            if(c != null) {
                // Only for components that listen: REPORTMOUSE sends a lot
                if(c.getPeer() instanceof IntuiControlPeer || c.getPeer() instanceof IntuiScrollPanePeer ||
                   wantsMotion(c)) {
                    locate(c);
                    mods |= pressedButton == 0x69 ? InputEvent.BUTTON3_MASK : pressedButton == 0x6A ? InputEvent.BUTTON2_MASK :
                            InputEvent.BUTTON1_MASK;
                    postMouse(c, MouseEvent.MOUSE_DRAGGED, System.currentTimeMillis(), mods, x, y, 0, false);
                }
                return;
            }
            c = find(x, y);
            if(menu != null) rightButton(c, x, y);
            if(cursors) setPointer(inside(c, x, y));
            if(c != entered) {
                long when = System.currentTimeMillis();
                int hx = hitX, hy = hitY;
                if(entered != null && wantsMouse(entered)) {
                    locate(entered);
                    postMouse(entered, MouseEvent.MOUSE_EXITED, when, mods, x, y, 0, false);
                }
                entered = c;
                hitX = hx;
                hitY = hy;
                if(c != null && wantsMouse(c))
                    postMouse(c, MouseEvent.MOUSE_ENTERED, when, mods, x, y, 0, false);
            }
            if(c != null && wantsMotion(c))
                postMouse(c, MouseEvent.MOUSE_MOVED, System.currentTimeMillis(), mods, x, y, 0, false);
        }
        
        /** The lightweight component at a place in the window, or c itself */
        private Component inside(Component c, int x, int y) {
            if(!(c instanceof Container)) return c;
            Component in = ((Container)c).findComponentAt(x - hitX, y - hitY);
            return in == null ? c : in;
        }

        /** Rows that one step of the wheel scrolls */
        private static final int WHEEL = 3;

        /**
         * Tells the first component with a listener for the wheel, or one
         * that can scroll, from the one under the mouse up to the window
         */
        private void mouseWheel(final int step, final int mods, final int x, final int y) {
            Component over = find(x, y);
            if(over == null) return;
            final Component from = inside(over, x, y);
            queue.postEvent(new InvocationEvent(component, new Runnable() {
                public void run() {
                    for(Component c = from; c != null; c = c.getParent()) {
                        if(c.getMouseWheelListeners().length > 0) {
                            int cx = x, cy = y;
                            for(Component p = c; p != null && p != component; p = p.getParent()) {
                                cx -= p.getX();
                                cy -= p.getY();
                            }
                            c.dispatchEvent(new MouseWheelEvent(c, MouseEvent.MOUSE_WHEEL, System.currentTimeMillis(), mods, cx, cy, 0,
                                                                false, MouseWheelEvent.WHEEL_UNIT_SCROLL, WHEEL, step));
                            return;
                        }
                        Object peer = c.getPeer();
                        if(peer instanceof IntuiComponentPeer && ((IntuiComponentPeer)peer).wheel(step * WHEEL)) return;
                        if(c == component) return;
                    }
                }
            }));
        }

        /** For which component the right mouse button was set last */
        private Component rightFor;
        private boolean trapped;

        /**
         * In a window with a menu bar the right mouse button shows the menu,
         * except over a component with a popup menu
         */
        private void rightButton(Component c, int x, int y) {
            if(c instanceof java.awt.Window) {
                // not over the title bar and the borders
                Insets in = getInsets();
                if(x < in.left || y < in.top || x >= c.getWidth() - in.right || y >= c.getHeight() - in.bottom) c = null;
            }
            if(c == rightFor && !rightChanged) return;
            boolean trap = c != null && hasPopup(c);
            if(trap != trapped || rightChanged) win.trapRightButton(trap);
            rightChanged = false;
            trapped = trap;
            rightFor = c;
        }
        
        /** AWT modifiers from an Intuition qualifier */
        int modifiers(int qualifier) {
            int m = 0;
            if((qualifier & 0x0003) != 0) m |= InputEvent.SHIFT_MASK;      // left/right shift
            if((qualifier & 0x0008) != 0) m |= InputEvent.CTRL_MASK;       // control
            if((qualifier & 0x0030) != 0) m |= InputEvent.ALT_MASK;        // left/right alt
            if((qualifier & 0x00C0) != 0) m |= InputEvent.META_MASK;       // left/right Amiga
            return m;
        }
        
        /**
         * Stops the listener: it closes the window in its own process and
         * ends. Waits for that unless called from the listener itself.
         */
        public void stopListener() {
            stopping = true;
            this.interrupt();
            if(Thread.currentThread() != this) {
                try {
                    // Not forever: the listener may wait for a lock of
                    // this thread before it sees the interrupt
                    this.join(3000);
                }
                catch (InterruptedException ie) {}
            }
        }
    }
    
    /** Keys of the numeric pad, and their codes */
    private static final String NUMPAD = "\17\35\36\37\55\56\57\75\76\77\74\112\134\135\136";
    private static final char[] NUMPAD_CODES = {
        KeyEvent.VK_NUMPAD0, KeyEvent.VK_NUMPAD1, KeyEvent.VK_NUMPAD2, KeyEvent.VK_NUMPAD3, KeyEvent.VK_NUMPAD4,
        KeyEvent.VK_NUMPAD5, KeyEvent.VK_NUMPAD6, KeyEvent.VK_NUMPAD7, KeyEvent.VK_NUMPAD8, KeyEvent.VK_NUMPAD9,
        KeyEvent.VK_DECIMAL, KeyEvent.VK_SUBTRACT, KeyEvent.VK_DIVIDE, KeyEvent.VK_MULTIPLY, KeyEvent.VK_ADD };

    /** A component has a cursor of its own, see IntuiToolkit.cursorUsed() */
    static volatile boolean cursors;
    /** Events for all components are wanted, see IntuiToolkit.addAWTEventListener() */
    static volatile boolean allMouse, allMotion;

    /** What is being dragged, null: nothing */
    static volatile IntuiDrag drag;
    /** See LightweightDispatcher */
    static volatile boolean dragBegan;
    /** The program has places to drop something, see IntuiToolkit.dropsUsed() */
    static volatile boolean drops;

    /**
     * Waits until all windows have handled the input that they got, so that
     * its events are in the queue: for java.awt.Robot
     */
    static void waitForInput() {
        // Twice, as a message may be in the listener's hands just now
        for(int quiet = 0, i = 0; quiet < 2 && i < 500; i++) {
            try {
                Thread.sleep(20);
            }
            catch(InterruptedException e) {
                Thread.currentThread().interrupt();
                return;
            }
            quiet++;
            for(java.util.Enumeration e = de.jamiga.intuition.Window.getOpenWindows(); quiet > 0 && e.hasMoreElements(); ) {
                de.jamiga.intuition.Window w = (de.jamiga.intuition.Window)e.nextElement();
                if(!(w.userData instanceof IntuiWindowPeer)) continue;
                WindowPortListener l = ((IntuiWindowPeer)w.userData).listener;
                if(l != null && (!l.idle || Input.isPending(w))) quiet = 0;
            }
        }
    }

    /** Something is dragged from this window on; false: that is so already */
    boolean dragBegins(IntuiDrag d) {
        synchronized(focusLock) {
            WindowPortListener l = listener;
            if(l == null || drag != null) return false;
            l.dragBegins(d);
            return true;
        }
    }

    void dragEnds(IntuiDrag d) {
        WindowPortListener l = listener;
        if(l != null && drag == d) l.dragEnds();
        else if(drag == d) drag = null;
    }

    /** Shows the pointer of a drag, null: the normal one again */
    void dragPointer(Cursor c) {
        if(c == null) updateCursorImmediately();
        else if(win != null) setPointer(c);
    }

    /** Component.setCursor() calls this for each component in the window */
    public void updateCursorImmediately() {
        WindowPortListener l = listener;
        if(l == null || win == null) return;
        setPointer(l.pressedOn != null ? l.pressedOn : l.entered != null ? l.entered : component);
    }

    /** Shows the cursor that a component or the ones around it have */
    private void setPointer(Component c) {
        de.jamiga.intuition.Window w = win;
        if(c == null || w == null || drag != null && drag.owner == this) return;
        setPointer(c.getCursor());
    }

    private void setPointer(Cursor cursor) {
        de.jamiga.intuition.Window w = win;
        IntuiCursor own = IntuiCursor.of(cursor);
        if(own != null) own.set(w);
        else w.setPointer(cursor.getType() == Cursor.WAIT_CURSOR ? de.jamiga.intuition.Window.POINTER_BUSY :
                          de.jamiga.intuition.Window.POINTER_NORMAL, 0, 0, 0);
    }

    /** Creates a new instance of IntuiWindowPeer */
    public IntuiWindowPeer(java.awt.Window component) {
        super(component);
    }
    
    /**
     * Hands through the "setVisible" call when coming from a frame
     *
     * @param visible (boolean)
     */
    protected void setVisibleContainer(boolean visible) {
        super.setVisible(visible);
    }
    
    /**
     * This method actually creates the underlying window object.
     * It should be overwritten by subclassers that wish to prepare
     * a different-looking window
     *
     * @return the window object
     */
    protected de.jamiga.intuition.Window createWindow() {
        return new de.jamiga.intuition.Window("", x, y, width, height, Screen.workbenchScreen, WIN_FLAGS, WIN_EVENTS);
    }
    
    /**
     * Shows or hides a window
     *
     * @param visible (boolean)
     */
    public void setVisible(boolean visible) {
        super.setVisible(visible);
        if(visible) {
            if(win == null) win = createWindow();
            if(listener == null) {
                WindowPortListener l = new WindowPortListener(IntuiToolkit.getDefaultToolkit().getSystemEventQueue());
                if(l.opened) listener = l;
            }
        }
        else {
            deactivated(true);
            if(listener != null) {
                listener.stopListener();
                listener = null;
            }
        }
    }
    
    /** The user chose something from the menu, see IntuiFramePeer */
    protected void menuPicked(int code, int modifiers) {}
    
    /** The popup menu that is open, null: none */
    volatile IntuiPopup popup;
    /**
     * The right Amiga key and a letter
     *
     * @return true when it was the shortcut of a menu item
     */
    protected boolean shortcut(char key, int modifiers) {
        return false;
    }

    /** The window got a menu or a popup menu, see rightButton() */
    volatile boolean rightChanged;

    void checkRightButton() {
        rightChanged = true;
    }

    /** Opens a popup menu at a place in this window */
    void showPopup(PopupMenu menu, int x, int y) {
        synchronized(popupLock) {
            WindowPortListener l = listener;
            // One at a time: the open one gets all the input
            if(l == null || popup != null) return;
            try {
                IntuiPopup p = new IntuiPopup(this, menu, x, y);
                popup = p;
                // The button can be up again already
                if(l.pressedButton == 0) p.clicked = true;
            }
            catch(IntuitionException e) {}      // no items, no memory
        }
    }

    private final Object popupLock = new Object();

    /** The program did not see that the window was not active for a moment */
    private volatile boolean skipActive;

    /**
     * A popup menu was closed (listener)
     *
     * @param activate (boolean) its window took the activity from this one
     */
    void popupClosed(boolean activate) {
        popup = null;
        if(!activate) return;
        skipActive = true;
        win.activate();
    }

    /** True while the components get new places that are drawn later */
    boolean quiet = false;
    
    /** Tells if the window is open and draws changes at once */
    boolean canPaint() {
        return listener != null && !quiet;
    }
    
    /*
     * The keyboard focus. Each window remembers the component that has it;
     * the one of the active window gets the keys: KeyboardFocusManager
     * learns about it from the FocusEvents.
     */
    
    /** The component with this window's focus, null: the window itself */
    private Component focusComponent;
    /** The active window, null: none of ours */
    private static IntuiWindowPeer active;
    /** The component that got the last FOCUS_GAINED */
    private static Component focusOwner;
    /** Guards the fields above */
    private static final Object focusLock = new Object();
    
    /** Gives the focus to a component of this window */
    void focus(Component c) {
        if(c instanceof java.awt.Window) {
            c = null;
            if(win != null) win.activate();
        }
        synchronized(focusLock) {
            focusComponent = c;
            if(active == this) moveFocus(c);
        }
    }
    
    private static void moveFocus(Component c) {
        Component old = focusOwner;
        if(old == c) return;
        focusOwner = c;
        EventQueue queue = IntuiToolkit.systemEventQueue;
        if(old != null) queue.postEvent(new FocusEvent(old, FocusEvent.FOCUS_LOST, false, c));
        if(c != null) queue.postEvent(new FocusEvent(c, FocusEvent.FOCUS_GAINED, false, old));
    }
    
    /** A component is removed from this window */
    void forget(Component c) {
        synchronized(focusLock) {
            if(focusComponent == c) focusComponent = null;
            if(focusOwner == c) moveFocus(null);
        }
    }
    
    /** The window is the active one now */
    private void activated() {
        if(listener == null) return;
        Component first = null;
        // A window that was closed and opened again starts with the focus
        // on its first control
        if(focusComponent == null && ((Container)component).getComponentCount() > 0) {
            FocusTraversalPolicy policy = ((Container)component).getFocusTraversalPolicy();
            if(policy != null) first = policy.getInitialComponent((java.awt.Window)component);
            if(first instanceof java.awt.Window) first = null;
        }
        synchronized(focusLock) {
            active = this;
            if(focusComponent == null) focusComponent = first;
            moveFocus(focusComponent);
        }
    }
    
    /** The window is not the active one any more, or is closed */
    private void deactivated(boolean closed) {
        synchronized(focusLock) {
            if(active != this) return;
            active = null;
            moveFocus(null);
        }
        if(!closed) return;
        // Back to the window the closed one belongs to
        java.awt.Window owner = ((java.awt.Window)component).getOwner();
        if(owner != null && owner.getPeer() instanceof IntuiWindowPeer) {
            ((IntuiWindowPeer)owner.getPeer()).activate();
        }
    }

    /** Makes the window the active one, if it is open */
    void activate() {
        if(listener != null) win.activate();
    }
    
    public void handleEvent(AWTEvent e) {
        super.handleEvent(e);
        if(e.getID() == WindowEvent.WINDOW_GAINED_FOCUS) activated();
        else if(e.getID() == WindowEvent.WINDOW_LOST_FOCUS) deactivated(false);
    }
    
    /** The insets the program could see before the window was open */
    Insets assumed;
    
    /** Returns the insets of a window that is not open yet */
    protected Insets assumedInsets() {
        return new Insets(0, 0, 0, 0);
    }

    /**
     * Grows or shrinks the new window by the difference between its real
     * borders and the assumed ones, so the inner size is what the program
     * planned (Intuition limits it to the screen).
     *
     * @return true if the window has another size now
     */
    boolean fitToInsets() {
        Insets a = assumedInsets();
        Insets r = getInsets();
        // when the window is opened again the program knows the real ones
        assumed = r;
        int dw = (r.left + r.right) - (a.left + a.right);
        int dh = (r.top + r.bottom) - (a.top + a.bottom);
        win.updateCoordinates();
        // The screen was too small for the window: no space for more, and
        // no NEWSIZE message would come
        if(win.getWidth() < width || win.getHeight() < height) return false;
        if(dw != 0 || dh != 0) {
            win.setBox(win.getX(), win.getY(), win.getWidth() + dw, win.getHeight() + dh);
            // ChangeWindowBox() is done later by Intuition: wait a moment
            // for the new size (the NEWSIZE message follows as well)
            for(int i = 0; i < 25; i++) {
                win.updateCoordinates();
                if(win.getWidth() != width || win.getHeight() != height) return true;
                try { Thread.sleep(20); } catch (InterruptedException ie) { break; }
            }
        }
        return false;
    }

    /**
     * Changes the size of the window
     *
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     */
    public void setBounds(int x, int y, int width, int height) {
        super.setBounds(x, y, width, height);
        // Not when the window has these bounds already (the listener
        // passes on sizes the user set with the size gadget)
        if(win != null && (win.getX() != x || win.getY() != y ||
                           win.getWidth() != width || win.getHeight() != height))
            win.setBox(x, y, width, height);
    }
    
    /**
     * Overwrites the dispose method, in case the window gets removed by GC
     */
    public void dispose() {
        setVisible(false);
    }
    
    /**
     * Sends a window to the back (behind other windows)
     */
    public void toBack() {
        try {
            if(win != null) win.toBack();
        }
        catch (IntuitionException ie) {}
    }
    
    /**
     * Sends a window to the front
     */
    public void toFront() {
        try {
            if(win != null) win.toFront();
        }
        catch (Exception ie) {}
    }
    
    /**
     * Returns a window's Graphics object
     *
     * @return the graphics object for the window
     */
    public Graphics getGraphics() {
        // A new object each time: after the window was closed and opened
        // again, it has a new RastPort
        IntuiWindowGfx g = windowGraphics();
        if(g != null) setColors(g);
        return g;
    }
    
    /** A Graphics for the whole window, null while it is not open */
    private IntuiWindowGfx graphics;

    IntuiWindowGfx windowGraphics() {
        if(this.win == null) return null;
        IntuiWindowGfx g = graphics;
        try {
            // A window that was opened again has a new RastPort
            if(g == null || g.rastPort != win.getRastPort()) graphics = g = new IntuiWindowGfx(this.win);
        }
        catch(IntuitionException e) {
            return null;    // not open
        }
        // a copy of its own for the caller
        return g.rastPort == null ? null : (IntuiWindowGfx)g.create();
    }
}

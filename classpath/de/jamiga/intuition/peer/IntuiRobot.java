/*
 * IntuiRobot.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.InputEvent;
import java.awt.event.KeyEvent;
import java.awt.peer.RobotPeer;
import de.jamiga.intuition.Input;
import de.jamiga.intuition.Screen;

/** What java.awt.Robot does, see de.jamiga.intuition.Input */
final class IntuiRobot implements RobotPeer {
    /** The keys and buttons that are down, for all robots: there is one mouse */
    private static int qualifier;

    public void mouseMove(int x, int y) {
        synchronized(IntuiRobot.class) {
            Input.move(x, y, qualifier);
        }
    }

    /* ----- buttons ----- */

    private static final int[] BUTTONS = {
        InputEvent.BUTTON1_MASK | InputEvent.BUTTON1_DOWN_MASK, Input.LEFT, Input.Q_LEFT,
        InputEvent.BUTTON2_MASK | InputEvent.BUTTON2_DOWN_MASK, Input.MIDDLE, Input.Q_MIDDLE,
        InputEvent.BUTTON3_MASK | InputEvent.BUTTON3_DOWN_MASK, Input.RIGHT, Input.Q_RIGHT };

    public void mousePress(int buttons) {
        synchronized(IntuiRobot.class) {
            for(int i = 0; i < BUTTONS.length; i += 3) if((buttons & BUTTONS[i]) != 0) {
                qualifier |= BUTTONS[i + 2];
                Input.button(BUTTONS[i + 1], qualifier);
            }
        }
    }

    public void mouseRelease(int buttons) {
        synchronized(IntuiRobot.class) {
            for(int i = 0; i < BUTTONS.length; i += 3) if((buttons & BUTTONS[i]) != 0) {
                qualifier &= ~BUTTONS[i + 2];
                Input.button(BUTTONS[i + 1] + Input.UP, qualifier);
            }
        }
    }

    /** As NewMouse sends it: a key for each step */
    public void mouseWheel(int steps) {
        synchronized(IntuiRobot.class) {
            int code = steps < 0 ? 0x7A : 0x7B;
            for(int i = Math.abs(steps); i > 0; i--) Input.key(code, qualifier);
        }
    }

    /* ----- keys ----- */

    /** Keys that have the same place on all keyboards: VK_ code, raw code */
    private static final int[] KEYS = {
        KeyEvent.VK_ENTER, 0x44, KeyEvent.VK_BACK_SPACE, 0x41, KeyEvent.VK_TAB, 0x42, KeyEvent.VK_ESCAPE, 0x45,
        KeyEvent.VK_SPACE, 0x40, KeyEvent.VK_DELETE, 0x46, KeyEvent.VK_HELP, 0x5F, KeyEvent.VK_CAPS_LOCK, 0x62,
        KeyEvent.VK_SHIFT, 0x60, KeyEvent.VK_CONTROL, 0x63, KeyEvent.VK_ALT, 0x64, KeyEvent.VK_ALT_GRAPH, 0x65,
        KeyEvent.VK_META, 0x66,
        KeyEvent.VK_UP, 0x4C, KeyEvent.VK_DOWN, 0x4D, KeyEvent.VK_RIGHT, 0x4E, KeyEvent.VK_LEFT, 0x4F,
        KeyEvent.VK_F11, 0x4B, KeyEvent.VK_F12, 0x6F, KeyEvent.VK_INSERT, 0x47, KeyEvent.VK_HOME, 0x70,
        KeyEvent.VK_END, 0x71, KeyEvent.VK_PAGE_UP, 0x48, KeyEvent.VK_PAGE_DOWN, 0x49,
        KeyEvent.VK_NUMPAD0, 0x10F, KeyEvent.VK_NUMPAD1, 0x11D, KeyEvent.VK_NUMPAD2, 0x11E, KeyEvent.VK_NUMPAD3, 0x11F,
        KeyEvent.VK_NUMPAD4, 0x12D, KeyEvent.VK_NUMPAD5, 0x12E, KeyEvent.VK_NUMPAD6, 0x12F, KeyEvent.VK_NUMPAD7, 0x13D,
        KeyEvent.VK_NUMPAD8, 0x13E, KeyEvent.VK_NUMPAD9, 0x13F, KeyEvent.VK_DECIMAL, 0x13C, KeyEvent.VK_ADD, 0x15E,
        KeyEvent.VK_SUBTRACT, 0x14A, KeyEvent.VK_MULTIPLY, 0x15D, KeyEvent.VK_DIVIDE, 0x15C,
        KeyEvent.VK_KP_UP, 0x13E, KeyEvent.VK_KP_DOWN, 0x11E, KeyEvent.VK_KP_LEFT, 0x12D, KeyEvent.VK_KP_RIGHT, 0x12F };

    /** Keys named by a character that has another code */
    private static final int[] CHARACTERS = {
        KeyEvent.VK_BACK_QUOTE, '`', KeyEvent.VK_QUOTE, '\'', KeyEvent.VK_AMPERSAND, '&', KeyEvent.VK_ASTERISK, '*',
        KeyEvent.VK_QUOTEDBL, '"', KeyEvent.VK_LESS, '<', KeyEvent.VK_GREATER, '>', KeyEvent.VK_BRACELEFT, '{',
        KeyEvent.VK_BRACERIGHT, '}', KeyEvent.VK_AT, '@', KeyEvent.VK_COLON, ':', KeyEvent.VK_CIRCUMFLEX, '^',
        KeyEvent.VK_DOLLAR, '$', KeyEvent.VK_EXCLAMATION_MARK, '!', KeyEvent.VK_INVERTED_EXCLAMATION_MARK, '\u00A1',
        KeyEvent.VK_LEFT_PARENTHESIS, '(', KeyEvent.VK_NUMBER_SIGN, '#', KeyEvent.VK_PLUS, '+',
        KeyEvent.VK_RIGHT_PARENTHESIS, ')', KeyEvent.VK_UNDERSCORE, '_' };

    private static int find(int[] list, int key) {
        for(int i = 0; i < list.length; i += 2) if(list[i] == key) return list[i + 1];
        return -1;
    }

    /** The raw code for a VK_ code, plus 0x100 for the numeric pad */
    private static int rawCode(int key) {
        int code = find(KEYS, key);
        if(code >= 0) return code;
        if(key >= KeyEvent.VK_F1 && key <= KeyEvent.VK_F10) return 0x50 + key - KeyEvent.VK_F1;
        int c = find(CHARACTERS, key);
        if(key >= KeyEvent.VK_A && key <= KeyEvent.VK_Z) c = key - KeyEvent.VK_A + 'a';
        else if(key >= KeyEvent.VK_0 && key <= KeyEvent.VK_9) c = key;
        else switch(key) {
            case KeyEvent.VK_COMMA: case KeyEvent.VK_MINUS: case KeyEvent.VK_PERIOD: case KeyEvent.VK_SLASH:
            case KeyEvent.VK_SEMICOLON: case KeyEvent.VK_EQUALS: case KeyEvent.VK_OPEN_BRACKET:
            case KeyEvent.VK_BACK_SLASH: case KeyEvent.VK_CLOSE_BRACKET:
                c = key;
        }
        // A key is named after what it gives alone (the digits need shift
        // on French keyboards)
        code = c < 0 ? -1 : Input.findKey((char)c);
        if(code < 0 || code >> 16 != 0 && (c < '0' || c > '9'))
            throw new IllegalArgumentException("Invalid key code");
        return code & 0xFF;
    }

    /** What a key means for the ones after it */
    private static int qualifierOf(int code) {
        switch(code) {
            case 0x60: return 0x0001;
            case 0x62: return 0x0004;
            case 0x63: return 0x0008;
            case 0x64: return 0x0010;
            case 0x65: return 0x0020;
            case 0x66: return 0x0040;
        }
        return 0;
    }

    public void keyPress(int key) {
        int code = rawCode(key);
        synchronized(IntuiRobot.class) {
            qualifier |= qualifierOf(code);
            Input.key(code & 0xFF, qualifier | code & Input.Q_NUMERIC);
        }
    }

    public void keyRelease(int key) {
        int code = rawCode(key);
        synchronized(IntuiRobot.class) {
            qualifier &= ~qualifierOf(code);
            Input.key((code & 0xFF) + Input.UP, qualifier | code & Input.Q_NUMERIC);
        }
    }

    /* ----- the screen ----- */

    public int getRGBPixel(int x, int y) {
        return getRGBPixels(new Rectangle(x, y, 1, 1))[0];
    }

    /** What is outside of the screen is black */
    public int[] getRGBPixels(Rectangle r) {
        Rectangle in = r.intersection(new Rectangle(0, 0, Screen.workbenchScreen.getWidth(), Screen.workbenchScreen.getHeight()));
        int[] all = new int[r.width * r.height];
        if(!in.equals(r)) for(int i = 0; i < all.length; i++) all[i] = 0xFF000000;
        if(in.isEmpty()) return all;
        int[] pixels = in.equals(r) ? all : new int[in.width * in.height];
        if(!Input.readScreen(in.x, in.y, in.width, in.height, pixels)) throw new AWTError("The screen cannot be read");
        if(pixels != all)
            for(int y = 0; y < in.height; y++)
                System.arraycopy(pixels, y * in.width, all, (in.y - r.y + y) * r.width + in.x - r.x, in.width);
        return all;
    }
}

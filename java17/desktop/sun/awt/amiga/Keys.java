/*
 * File:    java17/desktop/sun/awt/amiga/Keys.java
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

import java.awt.event.KeyEvent;

/** The keys of the Amiga and of PC keyboards (AmigaOS 3.5 and later). */
final class Keys {
    static final int CAPS_LOCK = 0x62;

    private Keys() {
    }

    private static final int[] TABLE = {
        0x40, KeyEvent.VK_SPACE, 0x41, KeyEvent.VK_BACK_SPACE, 0x42, KeyEvent.VK_TAB, 0x43, KeyEvent.VK_ENTER,
        0x44, KeyEvent.VK_ENTER, 0x45, KeyEvent.VK_ESCAPE, 0x46, KeyEvent.VK_DELETE, 0x47, KeyEvent.VK_INSERT,
        0x48, KeyEvent.VK_PAGE_UP, 0x49, KeyEvent.VK_PAGE_DOWN, 0x4B, KeyEvent.VK_F11, 0x4C, KeyEvent.VK_UP,
        0x4D, KeyEvent.VK_DOWN, 0x4E, KeyEvent.VK_RIGHT, 0x4F, KeyEvent.VK_LEFT, 0x5F, KeyEvent.VK_HELP,
        0x60, KeyEvent.VK_SHIFT, 0x61, KeyEvent.VK_SHIFT, 0x62, KeyEvent.VK_CAPS_LOCK, 0x63, KeyEvent.VK_CONTROL,
        0x64, KeyEvent.VK_ALT, 0x65, KeyEvent.VK_ALT, 0x66, KeyEvent.VK_META, 0x67, KeyEvent.VK_META,
        0x6F, KeyEvent.VK_F12, 0x70, KeyEvent.VK_HOME, 0x71, KeyEvent.VK_END,
        // the numeric keypad
        0x0F, KeyEvent.VK_NUMPAD0, 0x1D, KeyEvent.VK_NUMPAD1, 0x1E, KeyEvent.VK_NUMPAD2, 0x1F, KeyEvent.VK_NUMPAD3,
        0x2D, KeyEvent.VK_NUMPAD4, 0x2E, KeyEvent.VK_NUMPAD5, 0x2F, KeyEvent.VK_NUMPAD6, 0x3D, KeyEvent.VK_NUMPAD7,
        0x3E, KeyEvent.VK_NUMPAD8, 0x3F, KeyEvent.VK_NUMPAD9, 0x3C, KeyEvent.VK_DECIMAL, 0x4A, KeyEvent.VK_SUBTRACT,
        0x5C, KeyEvent.VK_DIVIDE, 0x5D, KeyEvent.VK_MULTIPLY, 0x5E, KeyEvent.VK_ADD
    };

    /** The VK_ code: a key has the name of what it gives without shift and the others. */
    static int code(int raw, int qualifier, int character, int plain) {
        if (raw >= 0x01 && raw <= 0x0A) plain = raw == 0x0A ? '0' : '0' + raw;     // French ones need shift
        // On many keyboards alt gives @ [ ] { } and others: that must not be
        // the shortcut of a menu
        if ((qualifier & 0x0030) != 0 && character > 32 && character != plain) plain = character;
        if (raw >= 0x50 && raw <= 0x59) return KeyEvent.VK_F1 + (raw - 0x50);
        for (int i = 0; i < TABLE.length; i += 2) if (TABLE[i] == raw) return TABLE[i + 1];
        if (plain >= 'a' && plain <= 'z') return plain - 'a' + KeyEvent.VK_A;
        if (plain >= 'A' && plain <= 'Z' || plain >= '0' && plain <= '9') return plain;
        switch (plain) {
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

    /** The raw code for java.awt.Robot, or -1. */
    static int raw(int code) {
        if (code >= KeyEvent.VK_F1 && code <= KeyEvent.VK_F10) return 0x50 + code - KeyEvent.VK_F1;
        if (code == KeyEvent.VK_ENTER) return 0x44;
        for (int i = 0; i < TABLE.length; i += 2) if (TABLE[i + 1] == code) return TABLE[i];
        if (code >= '1' && code <= '9') return code - '0';
        if (code == '0') return 0x0A;
        int i = "QWERTYUIOP".indexOf(code);
        if (i >= 0) return 0x10 + i;
        i = "ASDFGHJKL".indexOf(code);
        if (i >= 0) return 0x20 + i;
        i = "ZXCVBNM,./".indexOf(code);
        if (i >= 0) return 0x31 + i;
        return code == '-' ? 0x0B : code == '=' ? 0x0C : code == ';' ? 0x29 : code == '[' ? 0x1A : code == ']' ? 0x1B : -1;
    }

    static int location(int raw) {
        switch (raw) {
        case 0x60: case 0x64: case 0x66: return KeyEvent.KEY_LOCATION_LEFT;
        case 0x61: case 0x65: case 0x67: return KeyEvent.KEY_LOCATION_RIGHT;
        case 0x0F: case 0x1D: case 0x1E: case 0x1F: case 0x2D: case 0x2E: case 0x2F: case 0x3D: case 0x3E: case 0x3F:
        case 0x3C: case 0x43: case 0x4A: case 0x5C: case 0x5D: case 0x5E: return KeyEvent.KEY_LOCATION_NUMPAD;
        }
        return KeyEvent.KEY_LOCATION_STANDARD;
    }
}

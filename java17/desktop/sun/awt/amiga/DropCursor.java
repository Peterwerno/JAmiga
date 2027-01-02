/*
 * File:    java17/desktop/sun/awt/amiga/DropCursor.java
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

import java.awt.Cursor;
import java.util.Map;

/**
 * The pointers of DragSource: an arrow and a sign for what happens when the
 * button is released. They have the 16 pixels and three colours of a sprite,
 * which all systems can show.
 */
final class DropCursor extends Cursor {
    private static final long serialVersionUID = 1L;

    // # is colour 17, o is 18 and . is 19
    private static final String[] ARROW = {
        ".", "..", ".o.", ".oo.", ".ooo.", ".oooo.", ".ooooo.", ".oooo...", ".oo.o.", ".o. .o.", "..  .o.", ".    ..." };
    private static final String[] PLUS = {
        ".......", ".oo#oo.", ".oo#oo.", ".#####.", ".oo#oo.", ".oo#oo.", "......." };
    private static final String[] CURVE = {
        ".......", ".oo###.", ".ooo##.", ".oo#o#.", ".o#ooo.", ".#oooo.", "......." };
    private static final String[] FORBIDDEN = {
        " ##### ", "##ooo##", "#ooo###", "#oo#oo#", "###ooo#", "##ooo##", " ##### " };

    private final String[] sign;
    /** The two bitplanes of each row, the first one in the upper half; drawn when it is needed. */
    private transient int[] rows;
    /** Made by Intuition.sprite() when it is needed. */
    private transient int sprite;

    private DropCursor(String name, String[] sign) {
        super(name);
        this.sign = sign;
    }

    /** For Toolkit.getDesktopProperty(), where DragSource looks for them. */
    static void addTo(Map<String, Object> properties) {
        Object[] all = { "CopyDrop", PLUS, "MoveDrop", null, "LinkDrop", CURVE, "CopyNoDrop", FORBIDDEN, "MoveNoDrop", FORBIDDEN, "LinkNoDrop", FORBIDDEN };
        for (int i = 0; i < all.length; i += 2) {
            String name = "DnD.Cursor." + all[i];
            properties.put(name, new DropCursor(name, (String[]) all[i + 1]));
        }
    }

    private void draw(String[] art, int dx, int dy) {
        for (int y = 0; y < art.length; y++) {
            for (int x = 0; x < art[y].length(); x++) {
                int c = " #o.".indexOf(art[y].charAt(x)), shift = 15 - dx - x;
                if (c > 0) rows[y + dy] = rows[y + dy] & ~(0x10001 << shift) | ((c & 1) << 16 | c >> 1) << shift;
            }
        }
    }

    synchronized void show(long window) {
        if (rows == null) {
            rows = new int[sign == null ? ARROW.length : 7 + sign.length];
            draw(ARROW, 0, 0);
            if (sign != null) draw(sign, 8, 7);
        }
        if (sprite == 0) sprite = Intuition.sprite(rows);
        if (sprite != 0) Intuition.setSprite(window, sprite, rows.length);
    }
}

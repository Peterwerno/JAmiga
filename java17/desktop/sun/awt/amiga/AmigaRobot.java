/*
 * File:    java17/desktop/sun/awt/amiga/AmigaRobot.java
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

import java.awt.Rectangle;
import java.awt.event.InputEvent;
import java.awt.peer.RobotPeer;

/** java.awt.Robot: events for the whole system, as from the mouse and the keyboard. */
final class AmigaRobot implements RobotPeer {
    @Override
    public void mouseMove(int x, int y) {
        Intuition.moveMouse(x, y);
    }

    private static void buttons(int buttons, boolean down) {
        if ((buttons & (InputEvent.BUTTON1_DOWN_MASK | InputEvent.BUTTON1_MASK)) != 0) Intuition.press(1, down, true);
        if ((buttons & (InputEvent.BUTTON2_DOWN_MASK | InputEvent.BUTTON2_MASK)) != 0) Intuition.press(2, down, true);
        if ((buttons & (InputEvent.BUTTON3_DOWN_MASK | InputEvent.BUTTON3_MASK)) != 0) Intuition.press(3, down, true);
    }

    @Override
    public void mousePress(int buttons) {
        buttons(buttons, true);
    }

    @Override
    public void mouseRelease(int buttons) {
        buttons(buttons, false);
    }

    @Override
    public void mouseWheel(int amount) {
        for (int i = Math.abs(amount); i > 0; i--) Intuition.press(amount < 0 ? 0x7A : 0x7B, true, false);
    }

    private static void key(int code, boolean down) {
        int raw = Keys.raw(code);
        if (raw < 0) throw new IllegalArgumentException("Invalid key code");
        Intuition.press(raw, down, false);
    }

    @Override
    public void keyPress(int code) {
        key(code, true);
    }

    @Override
    public void keyRelease(int code) {
        key(code, false);
    }

    @Override
    public int getRGBPixel(int x, int y) {
        return getRGBPixels(new Rectangle(x, y, 1, 1))[0];
    }

    @Override
    public int[] getRGBPixels(Rectangle r) {
        int[] pixels = new int[r.width * r.height];
        Intuition.flush();
        Intuition.readScreen(r.x, r.y, r.width, r.height, pixels);
        return pixels;
    }
}

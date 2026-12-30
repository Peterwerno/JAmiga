/*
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
 */


package java.awt;

import gnu.java.awt.ClasspathToolkit;
import java.awt.event.InputEvent;
import java.awt.image.BufferedImage;
import java.awt.image.DataBufferInt;
import java.awt.image.DirectColorModel;
import java.awt.image.Raster;
import java.awt.peer.RobotPeer;

/**
 * Moves the mouse, presses its buttons and keys, and reads the screen: to
 * test programs or to show how they work. The input is that of the whole
 * computer, so other programs get it too.
 */
public class Robot {
    /** The longest delay (milliseconds) */
    private static final int LONGEST = 60000;

    private final RobotPeer peer;
    private boolean waitForIdle;
    private int autoDelay;

    public Robot() throws AWTException {
        this(screen());
    }

    public Robot(GraphicsDevice screen) throws AWTException {
        if(screen.getType() != GraphicsDevice.TYPE_RASTER_SCREEN) throw new IllegalArgumentException("not a valid screen device");
        SecurityManager s = System.getSecurityManager();
        if(s != null) s.checkPermission(new AWTPermission("createRobot"));
        peer = toolkit().createRobot(screen);
    }

    private static GraphicsDevice screen() throws AWTException {
        if(GraphicsEnvironment.isHeadless()) throw new AWTException("headless environment");
        return GraphicsEnvironment.getLocalGraphicsEnvironment().getDefaultScreenDevice();
    }

    private static ClasspathToolkit toolkit() {
        return (ClasspathToolkit)Toolkit.getDefaultToolkit();
    }

    /* ----- input ----- */

    public synchronized void mouseMove(int x, int y) {
        peer.mouseMove(x, y);
        after();
    }

    /** @param buttons InputEvent.BUTTON1_MASK (left), BUTTON2_MASK, BUTTON3_MASK, or several */
    public synchronized void mousePress(int buttons) {
        check(buttons);
        peer.mousePress(buttons);
        after();
    }

    public synchronized void mouseRelease(int buttons) {
        check(buttons);
        peer.mouseRelease(buttons);
        after();
    }

    private static void check(int buttons) {
        if((buttons & ~(InputEvent.BUTTON1_MASK | InputEvent.BUTTON2_MASK | InputEvent.BUTTON3_MASK | InputEvent.BUTTON1_DOWN_MASK |
                        InputEvent.BUTTON2_DOWN_MASK | InputEvent.BUTTON3_DOWN_MASK)) != 0)
            throw new IllegalArgumentException("Invalid combination of button flags");
    }

    /** @param steps less than 0: up, away from the user */
    public synchronized void mouseWheel(int steps) {
        peer.mouseWheel(steps);
        after();
    }

    /** @param key a VK_ constant of KeyEvent */
    public synchronized void keyPress(int key) {
        peer.keyPress(key);
        after();
    }

    public synchronized void keyRelease(int key) {
        peer.keyRelease(key);
        after();
    }

    /* ----- the screen ----- */

    public synchronized Color getPixelColor(int x, int y) {
        return new Color(peer.getRGBPixel(x, y));
    }

    /** A picture of a part of the screen, without the pointer of the mouse */
    public synchronized BufferedImage createScreenCapture(Rectangle r) {
        if(r.width <= 0 || r.height <= 0) throw new IllegalArgumentException("Rectangle width and height must be > 0");
        SecurityManager s = System.getSecurityManager();
        if(s != null) s.checkPermission(new AWTPermission("readDisplayPixels"));
        int[] pixels = peer.getRGBPixels(r), masks = { 0xFF0000, 0xFF00, 0xFF };
        return new BufferedImage(new DirectColorModel(24, masks[0], masks[1], masks[2]),
            Raster.createPackedRaster(new DataBufferInt(pixels, pixels.length), r.width, r.height, r.width, masks, null), false, null);
    }

    /* ----- time ----- */

    public synchronized boolean isAutoWaitForIdle() {
        return waitForIdle;
    }

    /** Wait for the program after each step? */
    public synchronized void setAutoWaitForIdle(boolean on) {
        waitForIdle = on;
    }

    public synchronized int getAutoDelay() {
        return autoDelay;
    }

    /** @param ms how long to wait after each step (milliseconds) */
    public synchronized void setAutoDelay(int ms) {
        checkDelay(ms);
        autoDelay = ms;
    }

    private static void checkDelay(int ms) {
        if(ms < 0 || ms > LONGEST) throw new IllegalArgumentException("Delay must be to 0 to 60,000ms");
    }

    private void after() {
        if(waitForIdle) waitForIdle();
        if(autoDelay > 0) delay(autoDelay);
    }

    public synchronized void delay(int ms) {
        checkDelay(ms);
        try {
            Thread.sleep(ms);
        }
        catch(InterruptedException e) {
            e.printStackTrace();
        }
    }

    /** Waits until this program has handled all events that it got */
    public synchronized void waitForIdle() {
        if(EventQueue.isDispatchThread()) throw new IllegalThreadStateException("Cannot call method from the event dispatcher thread");
        toolkit().waitForInput();
        try {
            EventQueue.invokeAndWait(new Runnable() {
                public void run() {}
            });
        }
        catch(InterruptedException e) {
            e.printStackTrace();
        }
        catch(java.lang.reflect.InvocationTargetException e) {
            e.printStackTrace();
        }
    }

    public String toString() {
        return getClass().getName() + "[ autoDelay = " + autoDelay + ", autoWaitForIdle = " + waitForIdle + " ]";
    }
}

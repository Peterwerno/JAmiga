/*
 * LightweightDispatcher.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt;

import java.awt.event.MouseEvent;
import java.awt.event.MouseWheelEvent;

/**
 * Hands the mouse events of a heavyweight container (mostly the window) to
 * the lightweight components in it, such as those of Swing.
 *
 * The target is the topmost component under the mouse that wants mouse
 * events, or the next one around it that does. A component that got a button
 * press gets everything until the button is released, and learns when the
 * mouse leaves it and comes back.
 */
class LightweightDispatcher implements java.io.Serializable {
    private static final long serialVersionUID = 5184291520170872969L;

    static final long MOUSE = AWTEvent.MOUSE_EVENT_MASK | AWTEvent.MOUSE_MOTION_EVENT_MASK | AWTEvent.MOUSE_WHEEL_EVENT_MASK;

    private final Container container;
    /** Under the mouse: got MOUSE_ENTERED last */
    private transient Component entered;
    /** Got the button press */
    private transient Component pressed;

    LightweightDispatcher(Container c) {
        container = c;
    }

    /**
     * Handles an event of the container
     *
     * @return true when a lightweight component got it
     */
    boolean handleEvent(AWTEvent e) {
        // (the peer of the window finds the right one for the mouse wheel)
        if(!(e instanceof MouseEvent) || e instanceof MouseWheelEvent || e.getSource() != container) return false;
        MouseEvent me = (MouseEvent)e;
        int id = me.getID();
        if(id == MouseEvent.MOUSE_PRESSED) {
            swallow = false;
            dragBegan();
        }
        else if(swallow && (id == MouseEvent.MOUSE_DRAGGED || id == MouseEvent.MOUSE_RELEASED || id == MouseEvent.MOUSE_CLICKED)) return true;
        Component over = id == MouseEvent.MOUSE_EXITED ? null : find(container, me.getX(), me.getY());

        if(over != entered && id != MouseEvent.MOUSE_CLICKED) {
            Component old = entered;
            entered = over;
            // While a button is down only its component is told
            if(old != null && (pressed == null || pressed == old) && inside(old)) send(me, old, MouseEvent.MOUSE_EXITED);
            if(over != null && (pressed == null || pressed == over)) send(me, over, MouseEvent.MOUSE_ENTERED);
        }

        Component target = over;
        switch(id) {
            case MouseEvent.MOUSE_ENTERED:
            case MouseEvent.MOUSE_EXITED:
                return false;           // the container's own
            case MouseEvent.MOUSE_PRESSED:
                pressed = over;
                break;
            case MouseEvent.MOUSE_DRAGGED:
                target = pressed;
                break;
            case MouseEvent.MOUSE_RELEASED:
                target = pressed;
                pressed = null;
                released = target;
                if(target != null && over != target && over != null) {
                    // the one the mouse is over now was not told before
                    send(me, target, id);
                    if(entered == over && inside(over)) send(me, over, MouseEvent.MOUSE_ENTERED);
                    return true;
                }
                break;
            case MouseEvent.MOUSE_CLICKED:
                if(over != released) target = null;
                break;
        }
        if(target == null || !inside(target)) return false;
        send(me, target, id);
        if((id == MouseEvent.MOUSE_DRAGGED || id == MouseEvent.MOUSE_PRESSED) &&
           dragBegan()) {
            // Drag and drop began: what is in the queue for the component
            // is not for it any more
            pressed = null;
            swallow = true;
        }
        return true;
    }

    /** Tells it only once */
    private static boolean dragBegan() {
        return ((gnu.java.awt.ClasspathToolkit)Toolkit.getDefaultToolkit()).dragBegan();
    }

    /** Until the next MOUSE_PRESSED */
    private transient boolean swallow;

    /** Got the last MOUSE_RELEASED: only that one can be clicked */
    private transient Component released;

    /** Tells if a component is still in the container */
    private boolean inside(Component c) {
        while(c != null && c != container) c = c.parent;
        return c != null;
    }

    private static boolean wants(Component c) {
        return (c.eventMask & MOUSE) != 0 || c.mouseListener != null || c.mouseMotionListener != null;
    }

    /** The topmost component at a point of k that wants mouse events */
    private static Component find(Container k, int x, int y) {
        for(int i = 0; i < k.ncomponents; i++) {
            Component c;
            try {
                c = k.component[i];
            }
            catch(ArrayIndexOutOfBoundsException e) {
                break;
            }
            // Heavyweight ones get events of their own
            if(c == null || !c.visible || !c.isLightweight()) continue;
            int cx = x - c.x, cy = y - c.y;
            if(!c.contains(cx, cy)) continue;
            if(c instanceof Container) {
                Component in = find((Container)c, cx, cy);
                if(in != null) return in;
            }
            if(wants(c)) return c;
        }
        return null;
    }

    private void send(MouseEvent e, Component target, int id) {
        int dx = 0, dy = 0;
        for(Component c = target; c != null && c != container; c = c.parent) {
            dx += c.x;
            dy += c.y;
        }
        MouseEvent m = new MouseEvent(target, id, e.getWhen(), e.getModifiers() | e.getModifiersEx(), e.getX() - dx, e.getY() - dy,
                                      e.getClickCount(), e.isPopupTrigger());
        target.dispatchEvent(m);
        if(m.isConsumed()) e.consume();
    }
}

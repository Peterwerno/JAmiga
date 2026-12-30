/*
 * IntuiComponentPeer.java
 *
 * Created on 5. MŠrz 2005, 10:30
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
public class IntuiComponentPeer implements ComponentPeer {
    /** Stores the real life related component */
    protected Component component;
    /** Stores the coordinates and size */
    protected int x, y, width, height;
    /** Stores a flag, if this component is enabled */
    protected boolean enabled = true;
    /** Stores the foreground color */
    protected Color foreGround = null;
    /** Stores the background color */
    protected Color backGround = null;
    /** Stores the object's visibility */
    protected boolean visible = false;
    /** A class of java.awt, not one of the program with a paint() of its own */
    final boolean plain;
    
    /**
     * Creates a new instance of IntuiComponentPeer
     *
     * @param component (Component) the "real life" component
     */
    public IntuiComponentPeer(Component component) {
        this.component = component;
        this.plain = component.getClass().getName().startsWith("java.awt.");
        
        Rectangle rect = component.getBounds();
        
        if(rect != null) {
            this.x = (int)rect.getX();
            this.y = (int)rect.getY();
        }
        this.width = component.getWidth();
        this.height = component.getHeight();
        
        Container parent = component.getParent();
        if(parent != null && parent.getPeer() instanceof IntuiContainerPeer)
            ((IntuiContainerPeer)parent.getPeer()).childAdded = true;
    }
    
    public boolean canDetermineObscurity() {
        return false;   // COME BACK !!!!
    }
    
    public int checkImage(Image img, int width, int height, java.awt.image.ImageObserver ob) {
        return IntuiImage.check(img);
    }
    
    public void coalescePaintEvent(java.awt.event.PaintEvent e) {
        // COME BACK !!!!
    }
    
    public void createBuffers(int x, BufferCapabilities capabilities) throws AWTException {
        throw new AWTException("A window cannot flip pages");
    }
    
    public Image createImage(java.awt.image.ImageProducer prod) {
        return IntuiImage.fromProducer(prod);
    }
    
    /** An image to draw into, in the component's background colour */
    public Image createImage(int width, int height) {
        return IntuiImage.offscreen(width, height, background());
    }

    Color background() {
        Color color = null;
        for(Component c = component; c != null && color == null; c = c.getParent()) {
            if(c.isBackgroundSet()) color = c.getBackground();
            if(c instanceof java.awt.Window) break;
        }
        return color;
    }
    
    public java.awt.image.VolatileImage createVolatileImage(int width, int height) {
        return new IntuiVolatileImage(width, height, background(), null);
    }
    
    public void destroyBuffers() {
        // COME BACK !!!!
    }
    
    public void disable() {
        // COME BACK !!!!
    }
    
    /** The component is removed from its window */
    public void dispose() {
        IntuiWindowPeer w = windowPeer();
        if(w != null) w.forget(component);
    }
    
    public void enable() {
        // COME BACK !!!!
    }
    
    public void flip(java.awt.BufferCapabilities.FlipContents contents) {
        // COME BACK !!!!
    }
    
    public Image getBackBuffer() {
        return null;    // COME BACK !!!!
    }
    
    public java.awt.image.ColorModel getColorModel() {
        return IntuiImage.screenColours();
    }
    
    public FontMetrics getFontMetrics(java.awt.Font f) {
        return new IntuiFontMetrics(f);
    }
    
    /**
     * Finds the peer of the window that this component is in
     *
     * @return the peer, null when there is none
     */
    protected IntuiWindowPeer windowPeer() {
        Component c = component;
        while(c != null && !(c instanceof java.awt.Window)) c = c.getParent();
        Object p = c == null ? null : c.getPeer();
        return p instanceof IntuiWindowPeer ? (IntuiWindowPeer)p : null;
    }
    
    /**
     * Returns a Graphics that draws into the window, moved to this
     * component and clipped to the part of it that its parents show
     */
    public Graphics getGraphics() {
        // the visible part, in coordinates of c
        int x1 = 0, y1 = 0, x2 = component.getWidth(), y2 = component.getHeight();
        int px = 0, py = 0;
        Component c = component;
        while(!(c instanceof java.awt.Window)) {
            int cx = c.getX(), cy = c.getY();
            px += cx; x1 += cx; x2 += cx;
            py += cy; y1 += cy; y2 += cy;
            c = c.getParent();
            if(c == null) return null;
            int left = 0, top = 0, right = c.getWidth(), bottom = c.getHeight();
            if(c.getPeer() instanceof IntuiScrollPanePeer) {
                // its frame and scroll bars are not for the child
                IntuiScrollPanePeer sp = (IntuiScrollPanePeer)c.getPeer();
                left = IntuiScrollPanePeer.FX;
                top = IntuiScrollPanePeer.FY;
                right = sp.viewRight();
                bottom = sp.viewBottom();
            }
            if(x1 < left) x1 = left;
            if(y1 < top) y1 = top;
            if(x2 > right) x2 = right;
            if(y2 > bottom) y2 = bottom;
        }
        Object p = c.getPeer();
        if(!(p instanceof IntuiWindowPeer)) return null;
        IntuiWindowGfx g = ((IntuiWindowPeer)p).windowGraphics();
        if(g == null) return null;
        g.setArea(px, py, x1, y1, x2, y2);
        setColors(g);
        return g;
    }
    
    /** Colours that the program set for this component or one around it */
    protected void setColors(IntuiWindowGfx g) {
        boolean fg = false, bg = false;
        g.setFont(component.getFont());
        for(Component c = component; c != null && !(fg && bg); c = c.getParent()) {
            if(!fg && c.isForegroundSet()) {
                g.setColor(c.getForeground());
                fg = true;
            }
            if(!bg && c.isBackgroundSet()) {
                g.setBackPen(c.getBackground());
                bg = true;
            }
            if(c instanceof java.awt.Window) break;     // its parent is its owner
        }
        g.textPen = g.pen;
    }
    
    /** The pen for the text of a control */
    static int textPen(IntuiWindowGfx g) {
        return g.textPen;
    }
    
    public GraphicsConfiguration getGraphicsConfiguration() {
        return IntuiGraphicsEnvironment.get().getConfiguration();
    }
    
    public Point getLocationOnScreen() {
        int px = 0, py = 0;
        for(Component c = component; c != null; c = c.getParent()) {
            px += c.getX();
            py += c.getY();
            if(c instanceof java.awt.Window) break;
        }
        return new Point(px, py);
    }
    
    /**
     * Returns the minimum size that this object takes. This defaults
     * to 1x1 pixels
     *
     * @return the minimum size (Dimension)
     */
    public Dimension getMinimumSize() {
        return new Dimension(1, 1);
    }
    
    /**
     * returns the preferred dimension for this object: the size it has
     *
     * @return the preferred dimension (Dimension)
     */
    public Dimension getPreferredSize() {
        return new Dimension(Math.max(1, component.getWidth()), Math.max(1, component.getHeight()));
    }
    
    /**
     * Returns the toolkit that generates IntuiPeers
     *
     * @return the toolkit (Toolkit)
     */
    public Toolkit getToolkit() {
        return IntuiToolkit.baseKit;
    }
    
    /**
     * Events end here after the listeners, unless they consumed them:
     * paint events draw the component, input goes to the control
     *
     * @param e (AWTEvent)
     */
    public void handleEvent(AWTEvent e) {
        switch(e.getID()) {
            case PaintEvent.PAINT:
                paintTree(component, false);
                break;
            case PaintEvent.UPDATE:
                paintTree(component, true);
                break;
            case MouseEvent.MOUSE_PRESSED:
                if(component.isEnabled()) mousePressed((MouseEvent)e);
                break;
            case MouseEvent.MOUSE_DRAGGED:
                if(component.isEnabled()) mouseDragged((MouseEvent)e);
                break;
            case MouseEvent.MOUSE_RELEASED:
                if(component.isEnabled()) mouseReleased((MouseEvent)e);
                break;
            case KeyEvent.KEY_PRESSED:
                if(component.isEnabled()) keyPressed((KeyEvent)e);
                break;
            case KeyEvent.KEY_TYPED:
                if(component.isEnabled()) keyTyped((KeyEvent)e);
                break;
            case FocusEvent.FOCUS_GAINED:
                focusChanged(true);
                break;
            case FocusEvent.FOCUS_LOST:
                focusChanged(false);
                break;
            case ComponentEvent.COMPONENT_SHOWN:
                if(!(component instanceof java.awt.Window) && !component.getIgnoreRepaint()) repaintAll();
                break;
            case ComponentEvent.COMPONENT_HIDDEN:
                if(!(component instanceof java.awt.Window)) repaintParent();
                break;
        }
    }
    
    /* What the controls do with their events (event thread) */
    protected void mousePressed(MouseEvent e) {}
    protected void mouseDragged(MouseEvent e) {}
    protected void mouseReleased(MouseEvent e) {}
    protected void keyPressed(KeyEvent e) {}
    protected void keyTyped(KeyEvent e) {}
    protected void focusChanged(boolean gained) {}
    
    /** Draws the control itself, before the program's paint() */
    protected void drawPeer(IntuiWindowGfx g) {}
    
    /**
     * Draws what the peer has to show, before the component's paint()
     */
    void draw(IntuiWindowGfx g) {
        drawPeer(g);
    }

    /** It shows an animation: its background and paint() appear at once */
    private boolean animated;

    /** For a component that gets the next frame of an animation */
    static void showsAnimation(Component c) {
        // One without a peer of its own is drawn by its container
        for(; c != null; c = c.getParent()) {
            Object p = c.getPeer();
            if(p instanceof IntuiComponentPeer) {
                ((IntuiComponentPeer)p).animated = true;
                return;
            }
        }
    }

    /**
     * Draws a component and what is in it (event thread): the peers draw
     * the controls, paint() the rest
     *
     * @param c (Component) the component
     * @param update (boolean) call update() of the component, not paint()
     */
    static void paintTree(Component c, boolean update) {
        if(!c.isVisible()) return;
        Object p = c.getPeer();
        if(p instanceof IntuiComponentPeer) {
            IntuiWindowGfx g = (IntuiWindowGfx)((IntuiComponentPeer)p).getGraphics();
            if(g != null) paint(c, g, update);
        }
        else if(c instanceof Container) {
            Container k = (Container)c;
            for(int i = k.getComponentCount(); --i >= 0; ) paintTree(k.getComponent(i), false);
        }
    }

    static void paint(Component c, IntuiWindowGfx g, boolean update) {
        Container k = c instanceof Container && ((Container)c).getComponentCount() > 0 ? (Container)c : null;
        Object p = c.getPeer();
        if(p instanceof IntuiScrollPanePeer) {
            ((IntuiScrollPanePeer)p).paintAll(g);
            return;
        }
        if(p instanceof IntuiPanelPeer && ((IntuiPanelPeer)p).drawsAll()) {
            g.begin(0, 0, c.getWidth(), c.getHeight());
            record((Container)c, g);
            g.end();
            paintOthers((Container)c, g);
            return;
        }
        // What the children need, before paint() can change it
        IntuiWindowGfx own = k == null ? null : (IntuiWindowGfx)g.create();
        if(p instanceof IntuiComponentPeer && c.getIgnoreRepaint() && !update) showBuffer(c);
        else if(p instanceof IntuiComponentPeer) {
            IntuiComponentPeer peer = (IntuiComponentPeer)p;
            if(peer instanceof IntuiControlPeer) {
                peer.draw(g);
                // Controls draw their background themselves
                if(!peer.plain) {
                    g.setPen(g.textPen);
                    c.paint(g);
                }
            }
            else {
                boolean once = peer.animated && IntuiWindowGfx.beginPaint(g);
                try {
                    peer.draw(g);
                    if(update) c.update(g);
                    else {
                        g.setPen(g.textPen);
                        c.paint(g);
                    }
                }
                finally {
                    if(once) IntuiWindowGfx.endPaint(g);
                }
            }
        }
        // Lightweight components were drawn by their container's paint()
        if(k == null) return;
        IntuiWindowGfx shared = null;
        // the first one is on top
        for(int i = k.getComponentCount(); --i >= 0; ) {
            Component child = k.getComponent(i);
            if(!child.isVisible()) continue;
            // One object is enough for all controls; other components can
            // have a paint() that keeps its Graphics
            boolean control = child.getPeer() instanceof IntuiControlPeer;
            IntuiWindowGfx cg = own.child(child, control ? shared : null);
            if(cg == null) continue;
            if(control) shared = cg;
            paint(child, cg, false);
        }
    }

    /**
     * After setIgnoreRepaint() the program draws when it wants to, and there
     * is only a paint() after its own repaint(). But the container may just have cleared the place: what
     * is in the buffer comes back, if there is one.
     */
    private static void showBuffer(Component c) {
        java.awt.image.BufferStrategy s = c instanceof Canvas ? ((Canvas)c).getBufferStrategy() :
            c instanceof java.awt.Window ? ((java.awt.Window)c).getBufferStrategy() : null;
        if(s != null && !s.contentsLost()) s.show();
    }

    /**
     * Puts the controls of a panel and of the panels in it into the
     * panel's list of commands
     */
    private static void record(Container k, IntuiWindowGfx g) {
        IntuiWindowGfx cg = null;
        for(int i = k.getComponentCount(); --i >= 0; ) {
            Component child = k.getComponent(i);
            Object p = child.getPeer();
            if(!child.isVisible() || !(p instanceof IntuiComponentPeer)) continue;
            IntuiComponentPeer peer = (IntuiComponentPeer)p;
            boolean control = peer.plain && peer instanceof IntuiControlPeer;
            if(!control && !(peer instanceof IntuiPanelPeer && ((IntuiPanelPeer)peer).drawsAll())) continue;
            IntuiWindowGfx next = g.child(child, cg);
            if(next == null) continue;
            cg = next;
            cg.join(g, child.getWidth(), child.getHeight());
            if(control) ((IntuiControlPeer)peer).drawCommands(cg);
            else {
                record((Container)child, cg);
                cg = null;
            }
        }
    }

    /** Draws what record() has left out, on top of it */
    private static void paintOthers(Container k, IntuiWindowGfx g) {
        for(int i = k.getComponentCount(); --i >= 0; ) {
            Component child = k.getComponent(i);
            Object p = child.getPeer();
            if(!child.isVisible() || (p instanceof IntuiControlPeer && ((IntuiControlPeer)p).plain)) continue;
            IntuiWindowGfx cg = g.child(child, null);
            if(cg == null) continue;
            if(p instanceof IntuiPanelPeer && ((IntuiPanelPeer)p).drawsAll()) paintOthers((Container)child, cg);
            else paint(child, cg, false);
        }
    }

    /** Draws the component again soon */
    protected void repaintAll() {
        IntuiWindowPeer w = windowPeer();
        if(w == null || !w.canPaint()) return;
        IntuiToolkit.systemEventQueue.postEvent(
            new PaintEvent(component, PaintEvent.UPDATE, new Rectangle(0, 0, component.getWidth(), component.getHeight())));
    }
    
    /** How many popup menus the component has */
    private int popups;

    void popupAdded(int n) {
        popups += n;
        IntuiWindowPeer w = windowPeer();
        if(w != null) w.checkRightButton();
    }

    /** Tells if the component or one around it has a popup menu */
    static boolean hasPopup(Component c) {
        for(; c != null; c = c.getParent()) {
            if(c.getPeer() instanceof IntuiComponentPeer && ((IntuiComponentPeer)c.getPeer()).popups > 0) return true;
            if(c instanceof java.awt.Window) break;
        }
        return false;
    }

    /** The component left a place in its container: draw that again */
    protected void repaintParent() {
        Container k = component.getParent();
        while(k != null && !(k.getPeer() instanceof IntuiComponentPeer)) k = k.getParent();
        if(k != null) ((IntuiComponentPeer)k.getPeer()).repaintAll();
    }
    
    public boolean handlesWheelScrolling() {
        return false;   // COME BACK !!!!
    }
    
    public void hide() {
        // COME BACK !!!!
    }
    
    public boolean isFocusTraversable() {
        return false;   // COME BACK !!!!
    }
    
    public boolean isFocusable() {
        return false;   // COME BACK !!!!
    }
    
    public boolean isObscured() {
        return false;   // COME BACK !!!!
    }
    
    public Dimension minimumSize() {
        return getMinimumSize();
    }
    
    /**
     * Component.paint() calls this for heavyweight components: the window
     * itself has nothing to draw (calling component.paint() here recursed
     * endlessly)
     */
    public void paint(Graphics graphics) {
    }
    
    /**
     * Returns the preferred size for this component
     *
     * @return the preferred size (Dimension)
     */
    public Dimension preferredSize() {
        return getPreferredSize();
    }
    
    public boolean prepareImage(Image img, int width, int height, java.awt.image.ImageObserver ob) {
        return IntuiImage.prepare(img, ob);
    }
    
    public void print(Graphics graphics) {
        // COME BACK !!!!
    }
    
    /**
     * repaint(): an UPDATE event through the event queue (several are
     * merged into one there)
     */
    public void repaint(long tm, int x, int y, int width, int height) {
        IntuiToolkit.getDefaultToolkit().getSystemEventQueue().postEvent(
            new java.awt.event.PaintEvent(component, java.awt.event.PaintEvent.UPDATE, new Rectangle(x, y, width, height)));
    }
    
    /**
     * Gives the component the keyboard focus of its window
     */
    public void requestFocus() {
        IntuiWindowPeer w = windowPeer();
        if(w != null) w.focus(component);
    }
    
    /** Also for a lightweight component in this one, see Component.requestFocus() */
    public boolean requestFocus(Component source, boolean bool1, boolean bool2, long x) {
        IntuiWindowPeer w = windowPeer();
        if(w != null) w.focus(source);
        return true;
    }
    
    /**
     * Changes the shape/size of the object
     *
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     * @param width (int) the width
     * @param height (int) the height
     */
    public void reshape(int x, int y, int width, int height) {
        setBounds(x, y, width, height);
    }
    
    /**
     * Changes the object's background color
     *
     * @param color (Color) the new background color
     */
    public void setBackground(Color color) {
        this.backGround = color;
        repaintAll();
    }
    
    /**
     * Changes the shape/size of the object
     *
     * @param x (int) the x coordinate
     * @param y (int) the y coordinate
     * @param width (int) the width
     * @param height (int) the height
     */
    public void setBounds(int x, int y, int width, int height) {
        boolean changed = this.x != x || this.y != y || this.width != width || this.height != height;
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
        if(changed && !(component instanceof java.awt.Window)) repaintParent();
    }
    
    public void setCursor(Cursor cursor) {
        // see IntuiWindowPeer.updateCursorImmediately()
    }

    /**
     * The mouse wheel was turned over this component
     *
     * @param rows (int) how far to scroll, less than 0: up
     * @return false if it does not scroll: its container may do it
     */
    protected boolean wheel(int rows) {
        return false;
    }
    
    /**
     * Changes the enabled-status of the object
     *
     * @param enabled (boolean) the new status
     */
    public void setEnabled(boolean enabled) {
        this.enabled = enabled;
        if(this instanceof IntuiControlPeer) repaintAll();
    }
    
    /**
     * Tells which events the component (or a lightweight one in it) has
     * listeners for or has enabled
     */
    public void setEventMask(long mask) {
        mouseWanted = (mask & AWTEvent.MOUSE_EVENT_MASK) != 0;
        motionWanted = (mask & AWTEvent.MOUSE_MOTION_EVENT_MASK) != 0;
    }
    
    /** See setEventMask(); read by the listener of the window */
    volatile boolean mouseWanted, motionWanted;
    
    public void setFont(java.awt.Font font) {
        // drawn with it from now on, see setColors()
    }
    
    /**
     * Changes the object's foreground color
     *
     * @param color (Color) the new foreground color
     */
    public void setForeground(Color color) {
        this.foreGround = color;
        repaintAll();
    }
    
    /**
     * Changes the visibility setting
     *
     * @param visible (boolean)
     */
    public void setVisible(boolean visible) {
        this.visible = visible;
    }
    
    /**
     * Turns an object into the visible mode
     */
    public void show() {
        this.setVisible(true);
    }
    
    public void updateCursorImmediately() {
        // the window does it
    }
    
}

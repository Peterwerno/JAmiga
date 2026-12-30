/*
 * IntuiToolkit.java
 *
 * Created on 5. MŠrz 2005, 09:43
 */

package de.jamiga.intuition.peer;

import de.jamiga.intuition.*;
import de.jamiga.msg.*;
import java.awt.*;
import java.awt.peer.*;
import gnu.java.awt.ClasspathToolkit;
import gnu.java.awt.peer.ClasspathFontPeer;
import gnu.java.awt.peer.ClasspathTextLayoutPeer;

/**
 * IntuiToolkit.java - the Toolkit that returns Intuition objects
 *
 * @author  peter
 */
public class IntuiToolkit extends ClasspathToolkit {
    public static IntuiToolkit baseKit;
    public static EventQueue systemEventQueue = new EventQueue();
    
    /** Creates a new instance of Toolkit */
    public IntuiToolkit() {
        baseKit = this;
    }
    
    /**
     * Lets the workbench screen flash (the AmigaOS way to beep)
     */
    public void beep() {
        Screen.workbenchScreen.displayBeep();
    }
    
    public int checkImage(Image image, int width, int height, java.awt.image.ImageObserver observer) {
        return IntuiImage.check(image);
    }
    
    protected ButtonPeer createButton(Button target) {
        return new IntuiButtonPeer(target);
    }
    
    protected CanvasPeer createCanvas(Canvas target) {
        return new IntuiCanvasPeer(target);
    }
    
    protected CheckboxPeer createCheckbox(Checkbox target) {
        return new IntuiCheckboxPeer(target);
    }
    
    protected CheckboxMenuItemPeer createCheckboxMenuItem(CheckboxMenuItem target) {
        return new IntuiCheckboxMenuItemPeer(target);
    }
    
    protected ChoicePeer createChoice(Choice target) {
        return new IntuiChoicePeer(target);
    }
    
    protected DialogPeer createDialog(Dialog target) {
        return new IntuiDialogPeer(target);
    }
    
    public java.awt.dnd.peer.DragSourceContextPeer createDragSourceContextPeer(java.awt.dnd.DragGestureEvent e) {
        Component c = e.getComponent();
        while(c != null && !(c instanceof java.awt.Window)) c = c.getParent();
        if(c == null || !(c.getPeer() instanceof IntuiWindowPeer))
            throw new java.awt.dnd.InvalidDnDOperationException("The component is in no window");
        return new IntuiDrag((IntuiWindowPeer)c.getPeer());
    }
    
    protected FileDialogPeer createFileDialog(FileDialog target) {
        return new IntuiFileDialogPeer(target);
    }
    
    /**
     * Returns a new frame peer that creates an intuition frame (window)
     *
     * @param target (Frame)
     * @return the new peer (FramePeer)
     */
    protected FramePeer createFrame(Frame target) {
        return new IntuiFramePeer(target);
    }
    
    public Image createImage(String filename) {
        return IntuiImage.fromFile(filename);
    }
    
    public Image createImage(java.net.URL url) {
        return IntuiImage.fromURL(url);
    }
    
    public Image createImage(java.awt.image.ImageProducer producer) {
        return IntuiImage.fromProducer(producer);
    }
    
    public Image createImage(byte[] data, int offset, int len) {
        return IntuiImage.fromData(data, offset, len);
    }
    
    protected LabelPeer createLabel(Label target) {
        return new IntuiLabelPeer(target);
    }
    
    protected ListPeer createList(List target) {
        return new IntuiListPeer(target);
    }
    
    /**
     * This method returns a new Menu Peer class which is the representation
     * for the "real life" menu.
     *
     * @param target (Menu) the AWT Menu Object
     * @return the menu peer (MenuPeer)
     */
    protected MenuPeer createMenu(java.awt.Menu target) {
        return new IntuiMenuPeer(target);
    }
    
    /**
     * This method returns a new MenuBar Peer which is the "container"
     * for a window's menu.
     *
     * @param target (MenuBar) the "real life" representation of the menubar.
     * @return the menu bar
     */
    protected MenuBarPeer createMenuBar(MenuBar target) {
        return new IntuiMenuBarPeer(target);
    }
    
    /**
     * This method returns a new MenuItem Peer which is the representation
     * of the Menu Item in AWT
     *
     * @param target (MenuItem)
     * @return the new menuitem peer (MenuItemPeer)
     */
    protected MenuItemPeer createMenuItem(java.awt.MenuItem target) {
        return new IntuiMenuItemPeer(target);
    }
    
    protected PanelPeer createPanel(Panel target) {
        return new IntuiPanelPeer(target);
    }
    
    protected PopupMenuPeer createPopupMenu(PopupMenu target) {
        return new IntuiPopupMenuPeer(target);
    }
    
    protected ScrollPanePeer createScrollPane(ScrollPane target) {
        return new IntuiScrollPanePeer(target);
    }
    
    protected ScrollbarPeer createScrollbar(Scrollbar target) {
        return new IntuiScrollbarPeer(target);
    }
    
    protected TextAreaPeer createTextArea(TextArea target) {
        return new IntuiTextAreaPeer(target);
    }
    
    protected TextFieldPeer createTextField(TextField target) {
        return new IntuiTextFieldPeer(target);
    }
    
    /**
     * Returns a new window peer object for a window target
     *
     * @param target (Window)
     * @return the window peer (WindowPeer)
     */
    protected WindowPeer createWindow(java.awt.Window target) {
        return new IntuiWindowPeer(target);
    }
    
    public java.awt.image.ColorModel getColorModel() {
        return IntuiImage.screenColours();
    }
    
    public String[] getFontList() {
        return new String[] { "Dialog", "SansSerif", "Serif", "Monospaced", "DialogInput" };
    }
    
    public FontMetrics getFontMetrics(java.awt.Font name) {
        return new IntuiFontMetrics(name);
    }
    
    public ClasspathFontPeer getClasspathFontPeer(String name, java.util.Map attrs) {
        return new IntuiFontPeer(name, attrs);
    }
    
    /** How far the mouse must go with the button down before it is a drag */
    static final int DRAG_THRESHOLD = 5;

    /** Recognizes the begin of a drag */
    public java.awt.dnd.DragGestureRecognizer createDragGestureRecognizer(Class kind, java.awt.dnd.DragSource source,
            Component c, int actions, java.awt.dnd.DragGestureListener listener) {
        if(kind != java.awt.dnd.MouseDragGestureRecognizer.class) return null;
        return new java.awt.dnd.MouseDragGestureRecognizer(source, c, actions, listener) {
            /** What the user wants to do; not with the button for the menus */
            private int action(java.awt.event.MouseEvent e) {
                return (e.getModifiers() & java.awt.event.InputEvent.BUTTON3_MASK) != 0 ? java.awt.dnd.DnDConstants.ACTION_NONE :
                       IntuiDrag.action(e.getModifiers(), getSourceActions());
            }

            public void mousePressed(java.awt.event.MouseEvent e) {
                events.clear();
                if(action(e) != java.awt.dnd.DnDConstants.ACTION_NONE) appendEvent(e);
            }

            public void mouseReleased(java.awt.event.MouseEvent e) {
                events.clear();
            }

            public void mouseDragged(java.awt.event.MouseEvent e) {
                if(events.isEmpty()) return;
                int action = action(e);
                if(action == java.awt.dnd.DnDConstants.ACTION_NONE) return;
                Point p = ((java.awt.event.MouseEvent)events.get(0)).getPoint();
                if(Math.abs(e.getX() - p.x) > DRAG_THRESHOLD || Math.abs(e.getY() - p.y) > DRAG_THRESHOLD)
                    fireDragGestureRecognized(action, p);
                else appendEvent(e);
            }
        };
    }
    
    public ClasspathTextLayoutPeer getClasspathTextLayoutPeer(java.text.AttributedString str, java.awt.font.FontRenderContext frc) {
        return new IntuiTextLayout(str, frc);
    }
    
    public java.awt.Font createFont(int format, java.io.InputStream stream) {
        throw new UnsupportedOperationException();
    }
    
    public GraphicsEnvironment getLocalGraphicsEnvironment() {
        return IntuiGraphicsEnvironment.get();
    }
    
    protected FontPeer getFontPeer(String name, int style) {
        return null;    // COME BACK !!!!
    }
    
    /**
     * The images that getImage() has returned last. A program may call it
     * each time it draws and must get the same one then.
     */
    private final java.util.Vector imageNames = new java.util.Vector(), images = new java.util.Vector();
    private static final int IMAGES = 24;

    private synchronized Image cached(String name, java.net.URL url) {
        int i = imageNames.indexOf(name);
        if(i >= 0) return (Image)images.elementAt(i);
        if(imageNames.size() == IMAGES) {
            imageNames.removeElementAt(0);
            images.removeElementAt(0);
        }
        Image image = url != null ? createImage(url) : createImage(name);
        imageNames.addElement(name);
        images.addElement(image);
        return image;
    }

    public Image getImage(java.net.URL url) {
        return cached(url.toString(), url);
    }
    
    public Image getImage(String name) {
        return cached(name, null);
    }
    
    public PrintJob getPrintJob(Frame frame, String title, java.util.Properties props) {
        return printJob(new Class[] { Frame.class, String.class, java.util.Properties.class }, new Object[] { frame, title, props });
    }

    public PrintJob getPrintJob(Frame frame, String title, JobAttributes job, PageAttributes page) {
        return printJob(new Class[] { Frame.class, String.class, JobAttributes.class, PageAttributes.class },
                        new Object[] { frame, title, job, page });
    }

    /** Printing is in extra.zip, which need not be there */
    private static PrintJob printJob(Class[] types, Object[] args) {
        try {
            return (PrintJob)Class.forName("de.jamiga.print.OldJob").getMethod("get", types).invoke(null, args);
        }
        catch(java.lang.reflect.InvocationTargetException e) {
            Throwable t = e.getTargetException();
            if(t instanceof RuntimeException) throw (RuntimeException)t;
            if(t instanceof Error) throw (Error)t;
            throw new AWTError(t.toString());
        }
        catch(Exception e) {
            throw new AWTError("No printing: " + e);
        }
    }

    /** Before a component is printed: what to draw it with, see PaperGraphics */
    public static Graphics paper(Graphics g) {
        if(!(g instanceof PaperGraphics) || ((PaperGraphics)g).isLikeScreen()) return g;
        g = g.create();
        ((PaperGraphics)g).likeScreen();
        return g;
    }

    /** Draws a text of our own fonts as text; false: v is something else */
    public static boolean draw(Graphics2D g, java.awt.font.GlyphVector v, float x, float y) {
        if(!(v instanceof IntuiGlyphVector)) return false;
        ((IntuiGlyphVector)v).draw(g, x, y);
        return true;
    }
    
    public int getScreenResolution() {
        return 72;   // COME BACK !!!! (find out, what this *should* return
    }
    
    /**
     * Returns the dimensions of the workbench screen.
     * The general assumption is that all windows will be opened in the
     * workbench screen. That way, screens won't be really used by the 
     * Intuition Tookit.
     *
     * @return the dimensions of the workbench screen
     */
    public Dimension getScreenSize() {
        return new Dimension(Screen.workbenchScreen.getWidth(), Screen.workbenchScreen.getHeight());
    }
    
    /** Windows should not hide the title bar of the screen (as high as that of a window) */
    public Insets getScreenInsets(GraphicsConfiguration gc) {
        return new Insets(Screen.workbenchScreen.getWindowBorders()[1], 0, 0, 0);
    }

    private java.awt.datatransfer.Clipboard clipboard;

    public synchronized java.awt.datatransfer.Clipboard getSystemClipboard() {
        if(clipboard == null) clipboard = new IntuiClipboard();
        return clipboard;
    }
    
    /**
     * Returns the system event queue
     *
     * @return the system event queue (EventQueue)
     */
    protected EventQueue getSystemEventQueueImpl() {
/*        System.out.println("IntuiToolkit.getSystemEventQueueImpl");
        if(systemEventQueue == null) systemEventQueue = new EventQueue();
        System.out.println("System eventqueue generated!");*/
        return systemEventQueue;
    }
    
    public java.util.Map mapInputMethodHighlight(java.awt.im.InputMethodHighlight highlight) {
        return null;    // COME BACK !!!!
    }
    
    public boolean prepareImage(Image image, int width, int height, java.awt.image.ImageObserver observer) {
        return IntuiImage.prepare(image, observer);
    }
    
    public void sync() {
        // COME BACK !!!!
    }

    /* ----- the mouse pointer, see IntuiCursor ----- */

    public Cursor createCustomCursor(Image image, Point hotSpot, String name) {
        return IntuiCursor.create(image, hotSpot, name);
    }

    /** For the listeners of the whole AWT all mouse events are posted */
    public void addAWTEventListener(java.awt.event.AWTEventListener listener, long mask) {
        super.addAWTEventListener(listener, mask);
        if((mask & AWTEvent.MOUSE_EVENT_MASK) != 0) IntuiWindowPeer.allMouse = true;
        if((mask & AWTEvent.MOUSE_MOTION_EVENT_MASK) != 0) IntuiWindowPeer.allMotion = true;
    }

    public void cursorUsed() {
        IntuiWindowPeer.cursors = true;
    }

    /* ----- drag and drop, see IntuiDrag ----- */

    protected Object lazilyLoadDesktopProperty(String name) {
        if(name.startsWith("DnD.Cursor.")) return IntuiDrag.cursor(name.substring(11));
        if(name.equals("DnD.gestureMotionThreshold")) return new Integer(DRAG_THRESHOLD);
        return null;
    }

    public void dropsUsed(Object target) {
        // (not for those that Swing makes for each component)
        if(IntuiWindowPeer.drops || target != null && target.getClass().getName().equals("de.jamiga.swing.Drops")) return;
        IntuiWindowPeer.drops = true;
        for(java.util.Enumeration e = de.jamiga.intuition.Window.getOpenWindows(); e.hasMoreElements(); ) {
            de.jamiga.intuition.Window w = (de.jamiga.intuition.Window)e.nextElement();
            if(w.userData instanceof IntuiWindowPeer) w.acceptIcons();
        }
    }

    /* ----- java.awt.Robot ----- */

    public RobotPeer createRobot(GraphicsDevice screen) {
        return new IntuiRobot();
    }

    public void waitForInput() {
        IntuiWindowPeer.waitForInput();
    }

    public boolean dragBegan() {
        boolean b = IntuiWindowPeer.dragBegan;
        if(b) IntuiWindowPeer.dragBegan = false;
        return b;
    }

    public Dimension getBestCursorSize(int width, int height) {
        return new Dimension(IntuiCursor.SIZE, IntuiCursor.SIZE);
    }

    public int getMaximumCursorColors() {
        return 3;
    }
}

/*
 * Window.java
 *
 * Created on 20. Februar 2005, 16:34
 */

package de.jamiga.intuition;

import java.util.Hashtable;
import java.util.Vector;

import de.jamiga.msg.MessagePort;

/**
 *
 * @author  peter
 */
public class Window implements Drawable {
    public static final int WIN_MINWIDTH = 70;
    public static final int WIN_MINHEIGHT = 20;
    
    // Gadgets
    public static final int WINDOW_FLAG_SIZEGADGET      = 0x00000001;
    public static final int WINDOW_FLAG_DRAGBAR         = 0x00000002;
    public static final int WINDOW_FLAG_DEPTHGADGET     = 0x00000004;
    public static final int WINDOW_FLAG_CLOSEGADGET     = 0x00000008;
    
    // Size border positioning
    public static final int WINDOW_FLAG_SIZEBRIGHT      = 0x00000010;
    public static final int WINDOW_FLAG_SIZEBBOTTOM     = 0x00000020;
    
    // refreshing
    public static final int WINDOW_FLAG_REFRESHBITS     = 0x000000C0;
    public static final int WINDOW_FLAG_SMARTREFRESH    = 0x00000000;
    public static final int WINDOW_FLAG_SIMPLEREFRESH   = 0x00000040;
    public static final int WINDOW_FLAG_SUPERBITMAP     = 0x00000080;
    public static final int WINDOW_FLAG_OTHERREFRESH    = 0x000000C0;
    
    // specialties
    public static final int WINDOW_FLAG_BACKDROP        = 0x00000100;
    public static final int WINDOW_FLAG_REPORTMOUSE     = 0x00000200;
    public static final int WINDOW_FLAG_GIMMEZEROZERO   = 0x00000400;
    public static final int WINDOW_FLAG_BORDERLESS      = 0x00000800;
    public static final int WINDOW_FLAG_ACTIVATE        = 0x00001000;
    
    // Other user flags
    public static final int WINDOW_FLAG_RMBTRAP         = 0x00010000;
    public static final int WINDOW_FLAG_NOCAREREFRESH   = 0x00020000;

    /* -------- IDCMP Flags -------- */
    
    // IDCMP Message types
    public static final int WINDOW_EVENT_SIZEVERIFY     = 0x00000001;
    public static final int WINDOW_EVENT_NEWSIZE        = 0x00000002;
    public static final int WINDOW_EVENT_REFRESH        = 0x00000004;
    public static final int WINDOW_EVENT_MOUSEBUTTONS   = 0x00000008;
    public static final int WINDOW_EVENT_MOUSEMOVE      = 0x00000010;
    public static final int WINDOW_EVENT_GADGETDOWN     = 0x00000020;
    public static final int WINDOW_EVENT_GADGETUP       = 0x00000040;
    public static final int WINDOW_EVENT_REQSET         = 0x00000080;
    public static final int WINDOW_EVENT_MENUPICK       = 0x00000100;
    public static final int WINDOW_EVENT_CLOSE          = 0x00000200;
    public static final int WINDOW_EVENT_RAWKEY         = 0x00000400;
    public static final int WINDOW_EVENT_REQVERIFY      = 0x00000800;
    public static final int WINDOW_EVENT_REQCLEAR       = 0x00001000;
    public static final int WINDOW_EVENT_MENUVERIFY     = 0x00002000;
    public static final int WINDOW_EVENT_NEWPREFS       = 0x00004000;
    public static final int WINDOW_EVENT_DISKINSERTED   = 0x00008000;
    public static final int WINDOW_EVENT_DISKREMOVED    = 0x00010000;
    public static final int WINDOW_EVENT_WBENCHMESSAGE  = 0x00020000;
    public static final int WINDOW_EVENT_ACTIVEWINDOW   = 0x00040000;
    public static final int WINDOW_EVENT_INACTIVEWINDOW = 0x00080000;
    public static final int WINDOW_EVENT_DELTAMOVE      = 0x00100000;
    public static final int WINDOW_EVENT_VANILLAKEY     = 0x00200000;
    public static final int WINDOW_EVENT_INTUITICKS     = 0x00400000;
    // V 36 events
    public static final int WINDOW_EVENT_UPDATE         = 0x00800000;
    public static final int WINDOW_EVENT_MENUHELP       = 0x01000000;
    public static final int WINDOW_EVENT_CHANGEWINDOW   = 0x02000000;
    // V 39 events
    public static final int WINDOW_EVENT_GADGETHELP     = 0x04000000;
    
    /** stores the window title */
    String title;
    
    /** These variables store the window coordinates */
    int x, y, width, height;
    
    /** These variables store the extensability information */
    int minWidth, maxWidth, minHeight, maxHeight;
    
    /** This variable stores the pointer to the window structure */
    int windowPtr;
    /** This variable stores the pointer to the title as char array */
    int titlePtr;
    /** This variable stores the screen that this window goes into */
    Screen screen;
    /** This variable stores a messageport that is associated to the window */
    MessagePort messagePort;
    /** This variable stores the associated RastPort */
    RastPort rastPort;
    /** This variable stores the associated VIewPort */
    ViewPort viewPort;
    /** This variable stores the window flags */
    int windowFlags;
    /** This variable stores the event flags */
    int eventFlags;
    /** Stores the left border width */
    int borderLeft;
    /** Stores the top border width */
    int borderTop;
    /** Stores the right border width */
    int borderRight;
    /** Stores the bottom border width */
    int borderBottom;
    /** Stores the gadgets that sit in this window */
    Vector gadgetList = new Vector();
    /** Stores the gadget framework */
    int majorGadgetPtr;
    int gadListPtr;
    /** Stores the menu */
    Menu menu;
    
    /**
     * This Vector contains all open windows (to avoid an open window
     * getting garbage collected
     */
    static Hashtable openWindows = new Hashtable();

    /** All windows that are open (Window) */
    public static java.util.Enumeration getOpenWindows() {
        return ((Hashtable)openWindows.clone()).elements();
    }

    /** Whatever the owner of the window wants to find again */
    public Object userData;
    
    /**
     * opens the native library
     */
    static {
        System.loadLibrary("jamint");
    }
    
    /** Creates a new instance of Window */
    public Window() {
        this("",                        // Title
             0, 0, 100, 100,            // Dimensions
             Screen.workbenchScreen,    // Screen
             WINDOW_FLAG_GIMMEZEROZERO | WINDOW_FLAG_SIZEGADGET | WINDOW_FLAG_DRAGBAR | WINDOW_FLAG_CLOSEGADGET | WINDOW_FLAG_DEPTHGADGET | WINDOW_FLAG_SIZEBBOTTOM,
             WINDOW_EVENT_CLOSE
        );
    }
    
    /**
     * Creates a new instance of Window
     *
     * @param title (String)
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     */
    public Window(String title, int x, int y, int width, int height) {
        this(title,
             x, y, width, height,
             Screen.workbenchScreen,    // Screen
             WINDOW_FLAG_GIMMEZEROZERO | WINDOW_FLAG_SIZEGADGET | WINDOW_FLAG_DRAGBAR | WINDOW_FLAG_CLOSEGADGET | WINDOW_FLAG_DEPTHGADGET | WINDOW_FLAG_SIZEBBOTTOM,
             WINDOW_EVENT_CLOSE
        );
    }
    
    /**
     * Creates a new instance of Window
     *
     * @param title (String)
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     * @param screen (Screen)
     */
    public Window(String title, int x, int y, int width, int height, Screen screen) {
        this(title,
             x, y, width, height,
             screen,
             WINDOW_FLAG_GIMMEZEROZERO | WINDOW_FLAG_SIZEGADGET | WINDOW_FLAG_DRAGBAR | WINDOW_FLAG_CLOSEGADGET | WINDOW_FLAG_DEPTHGADGET | WINDOW_FLAG_SIZEBBOTTOM,
             WINDOW_EVENT_CLOSE
        );
    }
    
    /**
     * Creates a new instance of Window
     * 
     * @param title (String)
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     * @param screen (Screen)
     * @param windowFlags (int)
     * @param eventFlags (int)
     */
    public Window(String title, int x, int y, int width, int height, Screen screen, int windowFlags, int eventFlags) {
        this.title = title;
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
        
        this.windowPtr = 0;
        this.titlePtr = 0;
        
        this.screen = screen;
        
        this.minHeight = WIN_MINHEIGHT;
        this.minWidth = WIN_MINWIDTH;
        
        this.maxHeight = screen.getHeight();
        this.maxWidth = screen.getWidth();
        
        if(width < minWidth) width = minWidth;
        if(width > maxWidth) width = maxWidth;
        if(height < minHeight) height = minHeight;
        if(height > maxHeight) height = maxHeight;
        
        this.windowFlags = windowFlags;
        this.eventFlags = eventFlags;
    }
    
    /**
     * This method opens the window
     */
    public synchronized void open() throws IntuitionException {
        if(this.windowPtr != 0) throw new IntuitionException("Window already open");
        screen.addWindow(this);
        this.windowPtr = openWindow();
        if(this.windowPtr == 0) {
            screen.removeWindow(this);
            throw new IntuitionException("OpenWindow failed: " + x + "," + y + " " + width + "x" + height);
        }
        openWindows.put(new Integer(this.windowPtr), this);
        
        if(this.menu != null) menu.setWindow(this);
    }
    
    /**
     * This method closes the window
     */
    public synchronized void close() throws IntuitionException {
        if(this.windowPtr == 0) throw new IntuitionException("Window not open");
        
        if(icons != 0) nativeRefuseIcons(icons);
        icons = 0;

        // closing rastPort
        if(this.rastPort != null) this.rastPort.close();
        this.rastPort = null;
        
        // closing viewPort
        if(this.viewPort != null) this.viewPort.close();
        this.viewPort = null;
        
        // remove gadgets
        for(int i=0; i<gadgetList.size(); i++) {
            Gadget gadget = (Gadget)gadgetList.get(i);
            gadget.setWindow(null);
            this.nativeRemoveGadget(windowPtr, gadget.getGadgetPtr());
            gadget.close();
        }
        gadgetList.removeAllElements();
        
        // remove menu
        if(menu != null) menu.setWindow(null);
        
        if(shared) nativeUnsharePort(this.windowPtr);
        shared = false;
        
        // close window
        closeWindow(this.windowPtr);
        screen.removeWindow(this);
        openWindows.remove(new Integer(windowPtr));
        this.windowPtr = 0;
        // the IDCMP port is gone with the window
        this.messagePort = null;
    }
    
    /**
     * Sets this window's menu
     *
     * @param menu (Menu)
     */
    public synchronized void setMenu(Menu menu) {
        if(this.windowPtr != 0) {
            if(this.menu != null) this.menu.setWindow(null);
            this.menu = menu;
            if(this.menu != null) this.menu.setWindow(this);
        }
        else this.menu = menu;
    }
    
    /**
     * Makes this the active window, which gets the keys
     */
    public synchronized void activate() {
        if(this.windowPtr != 0) nativeActivate(this.windowPtr);
    }
    
    /**
     * This method starts a refresh run on the window
     */
    public synchronized void beginRefresh() throws IntuitionException {
        if(this.windowPtr != 0)
            nativeBeginRefresh(this.windowPtr);
        else
            throw new IntuitionException("Window not open");
    }
    
    /**
     * This method ends a refresh cycle on the window
     */
    public synchronized void endRefresh() throws IntuitionException {
        if(this.windowPtr != 0)
            nativeEndRefresh(this.windowPtr);
        else
            throw new IntuitionException("Window not open");
    }
    
    /**
     * This method brings the window to the front
     */
    public synchronized void toFront() throws IntuitionException {
        if(this.windowPtr != 0)
            nativeToFront(this.windowPtr);
        else
            throw new IntuitionException("Window not open");
    }
    
    /**
     * This method brings a window to the background
     */
    public synchronized void toBack() throws IntuitionException {
        if(this.windowPtr != 0)
            nativeToBack(this.windowPtr);
        else
            throw new IntuitionException("Window not open");
    }
    
    /**
     * This method returns the MessagePort that is currently associated to
     * this window.
     *
     * @return the message port (MessagePort)
     */
    public synchronized MessagePort getMessagePort() throws IntuitionException {
        if(this.windowPtr == 0) throw new IntuitionException("Window not open");
        if(messagePort == null) messagePort = getMessagePort(this.windowPtr);
        return messagePort;
    }
    
    /**
     * This method replaces the MessagePort of the window with a new port.
     * That way, many windows can be "listened to" concurrently by a single
     * Thread.
     *
     * @param port (MessagePort) the new port
     */
    public synchronized void setMessagePort(MessagePort port) throws IntuitionException {
        if(this.windowPtr == 0) throw new IntuitionException("Window not open");
        this.messagePort = port;
        nativeSetMessagePort(this.windowPtr, port);
    }
    
    /**
     * This method returns the window's rastport
     *
     * @return the rastport (RastPort)
     */
    public synchronized RastPort getRastPort() throws IntuitionException {
        if(this.windowPtr == 0) throw new IntuitionException("Window not open");
        if(rastPort == null) rastPort = nativeGetRastPort(this.windowPtr);
        return rastPort;
    }
    
    /**
     * This method returns the window's underlying viewport
     *
     * @return the viewport (ViewPort)
     */
    public synchronized ViewPort getViewPort() throws IntuitionException {
        if(this.windowPtr == 0) throw new IntuitionException("Window not open");
        if(viewPort == null) viewPort = nativeGetViewPort(this.windowPtr);
        return viewPort;
    }
    
    /**
     * This method changes the events that should be delivered to this
     * window
     *
     * @param events (int) the event bitmap
     */
    public synchronized void setEvents(int events) {
        this.eventFlags = events;
        if(this.windowPtr != 0) nativeSetEvents(this.windowPtr, events);
    }
    
    /**
     * This method returns the current event flags
     *
     * @return the current event flags
     */
    public int getEvents() {
        return this.eventFlags;
    }
    
    /**
     * Returns the left border width
     *
     * @return the left border width (int)
     */
    public int getLeftBorderWidth() {
        return this.borderLeft;
    }
    
    /**
     * Returns the top border width
     *
     * @return the top border width (int)
     */
    public int getTopBorderWidth() {
        return this.borderTop;
    }
    
    /**
     * Returns the right border width
     *
     * @return the right border width (int)
     */
    public int getRightBorderWidth() {
        return this.borderRight;
    }
    
    /**
     * Returns the bottom border width
     *
     * @return the bottom border width (int)
     */
    public int getBottomBorderWidth() {
        return this.borderBottom;
    }
    
    /**
     * Returns the X Coordinate of the top left corner of the window
     *
     * @return the "LeftEdge" value (int)
     */
    public int getX() {
        return this.x;
    }
    
    /**
     * Changes the X Coordinate of the window
     *
     * @param x (int) the new x coordinate
     */
    public synchronized void setX(int x) {
        this.x = x;
        if(this.windowPtr != 0) nativeSetWindowSize(windowPtr, x, y, width, height);
    }

    /**
     * Moves and resizes the window in one step (one ChangeWindowBox())
     *
     * @param x (int)
     * @param y (int)
     * @param width (int)
     * @param height (int)
     */
    public synchronized void setBox(int x, int y, int width, int height) {
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
        if(this.windowPtr != 0) nativeSetWindowSize(windowPtr, x, y, width, height);
    }

    /**
     * Tells if the window has an inner layer of its own (GimmeZeroZero):
     * then drawing into its RastPort never touches the borders, and
     * coordinates count from the top left corner inside the borders.
     *
     * @return true for a GimmeZeroZero window
     */
    public boolean isGimmeZeroZero() {
        return (windowFlags & WINDOW_FLAG_GIMMEZEROZERO) != 0;
    }
    
    /**
     * Returns the Y Coordinate of the top left corner of the window
     *
     * @return the "TopEdge" value (int)
     */
    public int getY() {
        return this.y;
    }
    
    /**
     * Changes the Y Coordinate of the window
     *
     * @param y (int) the new y coordinate
     */
    public synchronized void setY(int y) {
        this.y = y;
        if(this.windowPtr != 0) nativeSetWindowSize(this.windowPtr, x, y, width, height);
    }
    
    /**
     * Returns the width of the window
     *
     * @return the width (int)
     */
    public int getWidth() {
        return this.width;
    }
    
    /**
     * Changes the width of the window
     *
     * @param width (int) the new width
     */
    public synchronized void setWidth(int width) {
        this.width = width;
        if(this.windowPtr != 0) nativeSetWindowSize(this.windowPtr, x, y, width, height);
    }
    
    /**
     * Returns the height of the window
     *
     * @return the height (int)
     */
    public int getHeight() {
        return this.height;
    }
    
    /**
     * Changes the height of the window
     *
     * @param height (int) the new height
     */
    public synchronized void setHeight(int height) {
        this.height = height;
        if(this.windowPtr != 0) nativeSetWindowSize(this.windowPtr, x, y, width, height);
    }
    
    /**
     * Returns the minimum width for the window
     *
     * @return the minimum width (int)
     */
    public int getMinWidth() {
        return this.minWidth;
    }
    
    /**
     * Sets a new minimum width
     *
     * @param minWidth (int)
     */
    public synchronized void setMinWidth(int minWidth) {
        this.minWidth = minWidth;
        if(this.windowPtr != 0) nativeSetWindowLimits(this.windowPtr, minWidth, minHeight, maxWidth, maxHeight);
    }
    
    /**
     * Returns the window's current minimum height
     *
     * @return the min height (int)
     */
    public int getMinHeight() {
        return this.minHeight;
    }
    
    /**
     * Sets the window's minimum height
     *
     * @param minHeight (int)
     */
    public synchronized void setMinHeight(int minHeight) {
        this.minHeight = minHeight;
        if(this.windowPtr != 0) nativeSetWindowLimits(this.windowPtr, minWidth, minHeight, maxWidth, maxHeight);
    }
    
    /**
     * This method returns the window's current maximum width
     *
     * @return the max width (int)
     */
    public int getMaxWidth() {
        return this.maxWidth;
    }
    
    /**
     * Sets a new max width value
     *
     * @param maxWidth (int) the new max width
     */
    public synchronized void setMaxWidth(int maxWidth) {
        this.maxWidth = maxWidth;
        if(this.windowPtr != 0) nativeSetWindowLimits(this.windowPtr, minWidth, minHeight, maxWidth, maxHeight);
    }
    
    /**
     * Returns the window's current maximum height
     *
     * @return the max height (int)
     */
    public int getMaxHeight() {
        return this.maxHeight;
    }
    
    /**
     * Sets the window's new max height
     *
     * @param maxHeight (int)
     */
    public synchronized void setMaxHeight(int maxHeight) {
        this.maxHeight = maxHeight;
        if(this.windowPtr != 0) nativeSetWindowLimits(this.windowPtr, minWidth, minHeight, maxWidth, maxHeight);
    }
    
    /**
     * Updates x, y, widht & height from the window pointer
     */
    public synchronized void updateCoordinates() {
        if(this.windowPtr != 0) nativeUpdateCoordinates(this.windowPtr);
    }
    
    /**
     * Adds a gadget to this window
     *
     * @param gadget (Gadget)
     */
    public synchronized void add(Gadget gadget) throws IntuitionException {
        gadgetList.add(gadget);
        gadget.create(gadListPtr, this.screen);
        gadget.setWindow(this);
        if(this.windowPtr != 0) nativeAddGadget(this.windowPtr, gadget.getGadgetPtr());
    }
    
    /**
     * Removes a gadget from the window
     *
     * @param gadget (Gadget)
     */
    public synchronized void remove(Gadget gadget) throws IntuitionException {
        if(!gadgetList.contains(gadget)) return;
        gadget.setWindow(null);
        gadgetList.remove(gadget);
        if(this.windowPtr != 0) nativeRemoveGadget(this.windowPtr, gadget.getGadgetPtr());
        gadget.close();
    }
    
    /**
     * Returns this window's native pointer (package private)
     *
     * @return the window pointer
     */
    int getWindowPtr() {
        return this.windowPtr;
    }
    
    /**
     * Returns the associated screen object
     *
     * @return the screen (Screen)
     */
    public Screen getScreen() {
        return this.screen;
    }
    
    /**
     * Returns the window's title
     *
     * @return the title (String)
     */
    public String getTitle() {
        return this.title;
    }
    
    /**
     * Sets a (new) window title
     *
     * @param title (String) the new title
     */
    public synchronized void setTitle(String title) {
        if(title == null) title = "";
        this.title = title;
        
        if(this.windowPtr != 0) {
            this.titlePtr = this.nativeSetTitle(windowPtr, titlePtr, title);
        }
    }
    
    /**
     * Finds a window object by its ID
     *
     * @param windowPtr (int)
     * @return the window object (Window)
     */
    public static Window findWindow(int windowPtr) {
        try {
            return (Window)openWindows.get(new Integer(windowPtr));
        }
        catch (Exception e) {
            return null;
        }
    }
    
    /* --------------------------------------------------------------
     * Native Methods
     * -------------------------------------------------------------- */
    
    /**
     * This method shows the window
     */
    protected native int openWindow();
    
    /**
     * This method hides/closes the window again
     */
    protected native void closeWindow(int windowPtr);
    
    /**
     * This method obtains the messageport from a window
     */
    protected native MessagePort getMessagePort(int windowPtr);
    
    /**
     * This method returns the window's rastport
     */
    protected native RastPort nativeGetRastPort(int windowPtr);
    
    /**
     * This method returns the window's viewport
     * 
     * @param windowPtr (int) the window pointer
     * @return the viewport (ViewPort)
     */
    protected native ViewPort nativeGetViewPort(int windowPtr);
    
    /**
     * This method changes the IDCMP Events that this window wants to
     * receive
     *
     * @param windowPtr (int) the window pointer
     * @param events (int) the new events flag
     */
    protected native void nativeSetEvents(int windowPtr, int events);
    
    /**
     * This method updates the coordinates from the window structure.
     * It should be called when a NEWSIZE message has been received
     *
     * @param windowPtr (int) the window pointer
     */
    protected native void nativeUpdateCoordinates(int windowPtr);
    
    /**
     * This method starts a refresh cycle on the window
     *
     * @param windowPtr (int) the window pointer
     */
    protected native void nativeBeginRefresh(int windowPtr);
    
    /**
     * This method ends a refresh cycle on the window
     *
     * @param windowPtr(int) the window pointer
     */
    protected native void nativeEndRefresh(int windowPtr);
    
    /**
     * This method sets the UserPort to a user-defined MessagePort
     *
     * @param windowPtr (int) the window pointer
     * @param port (MessagePort) the messageport
     */
    protected native void nativeSetMessagePort(int windowPtr, MessagePort port);
    
    /**
     * This method brings a window to the front
     *
     * @param windowPtr (int) the window pointer
     */
    protected native void nativeToFront(int windowPtr);
    
    /**
     * This method brings a window to the back
     *
     * @param windowPtr (int) the window pointer
     */
    protected native void nativeToBack(int windowPtr);
    
    /**
     * This method changes the window size
     *
     * @param windowPtr (int) the window pointer
     * @param x (int) the new x coordinate
     * @param y (int) the new y coordinate
     * @param width (int) the new width
     * @param height (int) the new height
     */
    protected native void nativeSetWindowSize(int windowPtr, int x, int y, int width, int height);
    
    /**
     * This method adds a gadget to the window
     *
     * @param windowPtr (int)
     * @param gadgetPtr (int)
     */
    protected native void nativeAddGadget(int windowPtr, int gadgetPtr);
    
    /**
     * This method removes a gadget from the window
     *
     * @param windowPtr (int)
     * @param gadgetPtr (int)
     */
    protected native void nativeRemoveGadget(int windowPtr, int gadgetPtr);
    
    /**
     * Sets the window limits for this window
     *
     * @param windowPtr (int)
     * @param minWidth (int)
     * @param minHeight (int)
     * @param maxWidth (int)
     * @param maxHeight (int)
     */
    protected native void nativeSetWindowLimits(int windowPtr, int minWidth, int minHeight, int maxWidth, int maxHeight);
    
    /**
     * This method sets a new title within an already created window
     *
     * @param windowPtr (int) a pointer to the window structure
     * @param titlePtr (int) a pointer to the previous title
     * @param title (String) the new title as java-string
     */
    protected native int nativeSetTitle(int windowPtr, int titlePtr, String title);
    
    /**
     * This method is called on finalization and should close an eventually
     * open window
     */
    protected void finalize() throws Throwable {
        super.finalize();
        if(windowPtr != 0) close();
    }

    /**
     * Makes the window the active one
     */
    protected native void nativeActivate(int windowPtr);

    /** Events go to the port of another window, see openWith() */
    private boolean shared = false;

    /**
     * Opens this window as an addition to another one, e.g. for a popup
     * menu: its messages arrive at the port of the other window, see
     * isSource(). It must be closed by the process that reads the port.
     *
     * @param other (Window) the other window, which is open
     * @param events (int) the events
     */
    public void openWith(Window other, int events) throws IntuitionException {
        synchronized(other) {
            if(other.windowPtr == 0) throw new IntuitionException("Window not open");
            synchronized(this) {
                this.eventFlags = 0;
                open();
                this.eventFlags = events;
                nativeSharePort(this.windowPtr, other.windowPtr, events);
                shared = true;
            }
        }
    }

    /**
     * Tells if a message comes from this window
     *
     * @param ptr (int) the result of IntuiMessage.getWindowPtr()
     */
    public boolean isSource(int ptr) {
        return ptr != 0 && ptr == this.windowPtr;
    }

    /**
     * Sets what the right mouse button does while this window is active
     *
     * @param trap (boolean) true: it sends MOUSEBUTTONS events, false: it
     *             shows the menu
     */
    public synchronized void trapRightButton(boolean trap) {
        if(this.windowPtr != 0) nativeTrapRightButton(this.windowPtr, trap);
    }

    /**
     * Makes a picture for the mouse pointer. It stays in memory until the
     * program ends.
     *
     * @param rows (int[]) the bitplanes of each row, the first in the upper
     *                     16 bits
     * @return a pointer for setPointer(), 0 when out of memory
     */
    public static int createPointer(int[] rows) {
        return nativeCreatePointer(rows);
    }

    /** What setPointer() has set: 0 the normal pointer, -1 the busy one */
    private int pointer;
    public static final int POINTER_NORMAL = 0, POINTER_BUSY = -1;

    /**
     * Sets the mouse pointer that is shown while this window is active
     *
     * @param pointer (int) POINTER_NORMAL, POINTER_BUSY or from createPointer()
     * @param height (int) the number of rows
     * @param x (int) the pixel that points
     * @param y (int)
     */
    public synchronized void setPointer(int pointer, int height, int x, int y) {
        if(windowPtr == 0 || pointer == this.pointer) return;
        nativeSetPointer(windowPtr, pointer, height, x, y);
        this.pointer = pointer;
    }

    protected static native int nativeCreatePointer(int[] rows);

    protected native void nativeSetPointer(int windowPtr, int pointer, int height, int x, int y);

    protected native void nativeSharePort(int windowPtr, int otherPtr, int events);

    protected native void nativeUnsharePort(int windowPtr);

    protected native void nativeTrapRightButton(int windowPtr, boolean trap);

    /* ----- drag and drop, see de.jamiga.intuition.peer.IntuiDrag ----- */

    /**
     * Finds the window that is on top at a place of this window's screen
     *
     * @param x (int) the place on the screen
     * @param y (int)
     * @return the window; null: none, or that of another program
     */
    public Window windowAt(int x, int y) {
        int ptr;
        synchronized(this) {
            if(windowPtr == 0) return null;
            ptr = nativeWindowAt(windowPtr, x, y);
        }
        return ptr == 0 ? null : (Window)openWindows.get(new Integer(ptr));
    }

    /** From nativeAcceptIcons(), 0: no icons */
    private int icons;

    /**
     * From now on the user can drop icons of the Workbench on the window. The
     * process that waits at its port gets them with getIcons().
     */
    public synchronized void acceptIcons() {
        if(windowPtr != 0 && icons == 0 && !shared) icons = nativeAcceptIcons(windowPtr);
    }

    /**
     * Tells which icons were dropped on the window
     *
     * @param place (int[]) gets the place in the window, x and y
     * @return the names of the files, with null for what is no file; null:
     *         nothing was dropped
     */
    public synchronized String[] getIcons(int[] place) {
        return icons == 0 ? null : nativeGetIcons(icons, place);
    }

    protected native int nativeWindowAt(int windowPtr, int x, int y);
    protected native int nativeAcceptIcons(int windowPtr);
    protected native void nativeRefuseIcons(int icons);
    protected native String[] nativeGetIcons(int icons, int[] place);
}

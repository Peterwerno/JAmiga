/*
 * Gadget.java
 *
 * Created on 20. Februar 2005, 21:13
 */

package org.jamiga.intuition;

import java.util.Hashtable;

/**
 * This class represents Gadgets
 *
 * @author  peter
 */
public class Gadget {
    /** The KINDS of Gagdgets available */
    public static final int GADGET_KIND_GENERIC     = 0;
    public static final int GADGET_KIND_BUTTON      = 1;
    public static final int GADGET_KIND_CHECKBOX    = 2;
    public static final int GADGET_KIND_INTEGER     = 3;
    public static final int GADGET_KIND_LISTVIEW    = 4;
    public static final int GADGET_KIND_MX          = 5;
    public static final int GADGET_KIND_NUMBER      = 6;
    public static final int GADGET_KIND_CYCLE       = 7;
    public static final int GADGET_KIND_PALETTE     = 8;
    public static final int GADGET_KIND_SCROLLER    = 9;
    public static final int GADGET_KIND_SLIDER      = 11;
    public static final int GADGET_KIND_STRING      = 12;
    public static final int GADGET_KIND_TEXT        = 13;
    
    /** Definitions for the flags */
    public static final int GADGET_FLAG_ALIGNLEFT   = 0x0001;
    public static final int GADGET_FLAG_ALIGNRIGHT  = 0x0002;
    public static final int GADGET_FLAG_ALIGNABOVE  = 0x0004;
    public static final int GADGET_FLAG_ALIGNBELOW  = 0x0008;
    public static final int GADGET_FLAG_CENTER      = 0x0010;
    
    public static final int GADGET_FLAG_HIGHLIGHT   = 0x0020;
    
    /** Stores the "previous" Gadget that this Gadget is attached to */
    Gadget previous, next;
    /** Stores info, what *KIND* of object this is */
    int kind;
    /** Stores the position and size of the gadget */
    int x, y, width, height;
    /** Stores an (optional) text of the gadget */
    String text;
    /** The font for the text */
    Font font;
    /** The Gadget Flags */
    int flags;
    /** Additional Tags */
    Tag[] tags;
    /** stores a pointer to the gadget structure */
    int gadgetPtr;
    /** stores an additional pointer to the text */
    int textPtr;
    /** stores the window that this gadget sits in */
    Window win;
    /** stores the enabled state */
    boolean enabled = true;
    
    /** Stores a list of all gadgets */
    static Hashtable gadgetContainer = new Hashtable();
    
    /**
     * Load the library and initialize the gadgets
     */
    static {
        System.loadLibrary("jamint");
    }
    
    /** Creates a new instance of Gadget */
    public Gadget(Gadget previous, int kind, int x, int y, int width, int height, String text, Font font, int flags, Tag[] tags) throws IntuitionException {
        this.previous = previous;
        this.next = null;
        this.kind = kind;
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
        this.text = text;
        this.font = font;
        this.flags = flags;
        this.tags = tags;
        this.textPtr = 0;
        
        if(tags == null) this.tags = new Tag[0];
        
        if(previous != null) previous.attach(this);
    }
    
    /**
     * This method creates the actual gadget (e.g. when it is inserted into
     * a window)
     *
     * @param screen (Screen) the underlying screen to get the visual info
     */
    void create(int previousGadPtr, Screen screen) throws IntuitionException {
        this.gadgetPtr = this.nativeCreateGadget(previousGadPtr, screen.getVisualInfo());
        if(this.gadgetPtr != 0) {
            addObject(gadgetPtr, this);
            try {
                if(!enabled) nativeDisable(this.gadgetPtr, this.win.getWindowPtr());
            }
            catch (Exception e) {
            }
        }
        else
            throw new IntuitionException("Cannot create Gadget");
    }
    
    /**
     * Sets the window object that this gadget is placed in
     *
     * @param win (Window)
     */
    public synchronized void setWindow(Window win) throws IntuitionException {
        if(gadgetPtr == 0) throw new IntuitionException("Gadget already removed");
        this.win = win;
    }
    
    /**
     * Removes this gadget from memory again
     */
    public synchronized void close() throws IntuitionException {
        if(gadgetPtr == 0) throw new IntuitionException("Gadget already removed");
        if(win != null) {
            win.remove(this);
            win = null;
        }
        if(this.gadgetPtr != 0) {
            nativeDeleteGadget(this.gadgetPtr);
            removeObject(this.gadgetPtr);
        }
        this.gadgetPtr = 0;
    }
    
    /**
     * Attaches another gadget to this gadget
     *
     * @param next (Gadget)
     */
    public synchronized void attach(Gadget next) throws IntuitionException {
        if(this.next != null)
            throw new IntuitionException("Cannot attach Gadget");
        else
            this.next = next;
    }
    
    /**
     * This method sets the gadget into the disabled state
     */
    public synchronized void disable() {
        if(this.gadgetPtr != 0) nativeDisable(this.gadgetPtr, this.win.getWindowPtr());
        this.enabled = false;
    }
    
    /**
     * This method sets the gadget into the enabled state
     */
    public synchronized void enable() {
        if(this.gadgetPtr != 0) nativeEnable(this.gadgetPtr, this.win.getWindowPtr());
        this.enabled = true;
    }
    
    /**
     * Returns the gadget pointer. Package-private, as it should only be
     * needed from within the Window object
     *
     * @return the gadget pointer (int)
     */
    int getGadgetPtr() {
        return this.gadgetPtr;
    }
    
    /**
     * Returns the x-coordinate of the gadget
     *
     * @return the x-coordinate (int)
     */
    public int getX() {
        return this.x;
    }
    
    /**
     * Returns the y-coordinate of the gadget
     *
     * @return the y-coordinate (int)
     */
    public int getY() {
        return this.y;
    }
    
    /**
     * Returns the width of the gadget
     *
     * @return the width (int)
     */
    public int getWidth() {
        return this.width;
    }
    
    /**
     * Returns the height of the gadget
     *
     * @return the gadget (int)
     */
    public int getHeight() {
        return this.height;
    }
    
    /**
     * returns the kind of gadget
     *
     * @return the kind (int)
     */
    public int getKind() {
        return this.kind;
    }
    
    /**
     * Returns the gadget's text
     *
     * @return the text (String)
     */
    public String getText() {
        return this.text;
    }
    
    /**
     * Returns the gadget's font
     *
     * @return the font (Font)
     */
    public Font getFont() {
        return this.font;
    }
    
    /**
     * Returns the gadget-flags
     *
     * @return the flags (int)
     */
    public int getFlags() {
        return this.flags;
    }
    
    /**
     * Returns the tags that this Gadget has
     *
     * @return the gadget-tags (Tag[])
     */
    public Tag[] getTags() {
        return this.tags;
    }
    
    /**
     * Returns the window-pointer that this gadget is attached to
     *
     * @return the Window (Window)
     */
    public Window getWindow() {
        return this.win;
    }
    
    /**
     * Returns if this gadget is enabled
     *
     * @return if this gadget is enabled (boolean)
     */
    public boolean isEnabled() {
        return this.enabled;
    }
    
    /**
     * The finalizer
     */
    protected void finalize() throws Throwable {
        super.finalize();
        if(this.gadgetPtr != 0) close();
    }
    
    /**
     * This method adds a gadget to the static collection
     *
     * @param pointer (int) the native pointer
     * @param obj (Object) the object
     */
    public static void addObject(int pointer, Object obj) {
        Integer myRef = new Integer(pointer);
        gadgetContainer.put(myRef, obj);
    }
    
    /**
     * This method removes a gadget from the static collection
     * (e.g. when the window is closed or the gadget removed)
     *
     * @param pointer (int) the native pointer
     */
    public static void removeObject(int pointer) {
        Integer myRef = new Integer(pointer);
        Object ref = gadgetContainer.get(myRef);
        
        if(ref != null)
            gadgetContainer.remove(ref);
    }
    
    /**
     * This method returns a gadget, identified by its pointer
     *
     * @param pointer (int) the native pointer
     * @return the related gadget (Object)
     */
    public static Object findObject(int pointer) {
        Integer myRef = new Integer(pointer);
        return gadgetContainer.get(myRef);
    }
    
    /* -----------------------------------------------------------------
     * Native methods
     * ----------------------------------------------------------------- */
    
    /**
     * This method initializes the gadget creation
     */
    protected static native void nativeInit();
    
    /**
     * This method creates a new Gadget
     *
     * @return the pointer to the gadget structure as int (int)
     */
    protected native int nativeCreateGadget(int prevGadPtr, int vi);
    
    /**
     * This method delets a gadget again
     *
     * @param gadgetPtr (int) the gadget pointer
     */
    protected native void nativeDeleteGadget(int gadgetPtr);
    
    /**
     * Puts a gadget in the disabled state
     *
     * @param gadgetPtr (int) the gadget pointer
     */
    protected native void nativeDisable(int gadgetPtr, int windowPtr);
    
    /**
     * Puts a gadget back in enabled state
     *
     * @param gadgetPtr (int) the gadget pointer
     */
    protected native void nativeEnable(int gadgetPtr, int windowPtr);
}

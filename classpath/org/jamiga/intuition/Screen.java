/*
 * Screen.java
 *
 * Created on 20. Februar 2005, 21:30
 */

package org.jamiga.intuition;

import java.util.Vector;

/**
 *
 * @author  peter
 */
public class Screen implements Drawable {
    public static final int SCREENTYPE_WORKBENCH = 1;
    public static final int SCREENTYPE_PUBLIC = 2;
    public static final int SCREENTYPE_CUSTOM = 0xF;
    
    private static final int SCREENTYPE_SCREENBEHIND = 0x0080;
    
    /** This variable contains the workbench screen */
    public final static Screen workbenchScreen;
    
    /** Contains the screen structure pointer */
    int screenPtr;
    int titlePtr;
    boolean isWorkbench = false;
    
    /** Contains the coordinates of the screen */
    int x, y, width, height;
    
    /** The number of bitplanes */
    int depth;
    
    /** Stores the screen type (see defines above) */
    int type;
    
    /** Contains the title of the screen */
    String title;
    
    /** Contains the screen font */
    Font font;
    
    /** stores, if this screen is opened behind */
    boolean behind;
    
    /** Stores all the windows that are currently on this screen */
    Vector windows = new Vector();
    
    /** Stores the rastport */
    RastPort rastPort;
    
    /** Stores the viewport */
    ViewPort viewPort;
    
    /** Stores the visual info pointer */
    int vi;
    
    /**
     * This initializes the native library
     */
    static {
        System.loadLibrary("jamint");
        workbenchScreen = new Screen(true);
    }
    
    /** Creates a new instance of Screen */
    public Screen() throws IntuitionException {
        this("", 0, 0, -1, -1, 4, SCREENTYPE_PUBLIC, null, false);
    }
    
    /**
     * Creates a new instance of Screen where all data can be preset
     *
     */
    public Screen(String title, int x, int y, int width, int height, int depth, int type, Font font, boolean behind) throws IntuitionException {
        this.title = title;
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
        this.depth = depth;
        this.type = type;
        this.font = font;
        this.behind = behind;
        
        if(behind) type |= SCREENTYPE_SCREENBEHIND;
        
        this.screenPtr = openScreen();
        if(this.screenPtr == 0) throw new IntuitionException("Error opening Screen");
    }
    
    /**
     * Creates a new instance of Screen that represents the 
     * Workbench screen
     *
     * @param isWorkbench (boolean)
     */
    protected Screen(boolean isWorkbench) {
        this.screenPtr = 0;  // set to NULL to reference workbench screen
        this.depth = 0;
        this.type = SCREENTYPE_WORKBENCH;
        this.behind = false;
        this.font = null;
        this.isWorkbench = true;
        obtainWorkbenchScreen();
    }
    
    /**
     * Removes a previously opened screen again
     */
    public void close() throws IntuitionException {
        if(screenPtr != 0) {
            if(windows.size() == 0) {
                closeScreen(screenPtr);
            }
            else
                throw new IntuitionException("Screen is not empty");
        }
        else
            throw new IntuitionException("Screen not open or Workbench Screen");
    }
    
    /**
     * This method returns the width of the screen
     *
     * @return the width (int)
     */
    public int getWidth() {
        return this.width;
    }
    
    /**
     * This method returns the height of the screen
     *
     * @return the height (int)
     */
    public int getHeight() {
        return this.height;
    }
    
    /**
     * This method force closes a screen. It will close all windows
     * that are in this screen!
     */
    public synchronized void destroy() {
        // close rastport
        if(this.rastPort != null) this.rastPort.close();
        this.rastPort = null;
        
        // close viewport
        if(this.viewPort != null) this.viewPort.close();
        this.viewPort = null;
        
        for(int i=0; i<windows.size(); i++) {
            try {
                Window win = (Window)windows.get(i);
                win.close();
            }
            catch (IntuitionException ie) {
            }
        }
        
        if(vi != 0) nativeFreeVisualInfo(vi);
        
        if(screenPtr != 0) closeScreen(screenPtr);
    }
    
    /**
     * Adds a window to the screen
     *
     * @param win (Window) the new window
     */
    synchronized void addWindow(Window win) throws IntuitionException {
        if((screenPtr == 0) && !isWorkbench) throw new IntuitionException("Screen already closed!");
        windows.add(win);
    }
    
    /**
     * Removes a window from the screen
     *
     * @param win (Window) the window
     */
    synchronized void removeWindow(Window win) {
        windows.remove(win);
    }
    
    /**
     * Returns the screen's rastport
     *
     * @return the rastport (RastPort)
     */
    public RastPort getRastPort() {
        if(rastPort == null) rastPort = nativeGetRastPort(screenPtr);
        return rastPort;
    }
    
    /**
     * Returns the screen's viewport
     *
     * @return the viewport (ViewPort)
     */
    public ViewPort getViewPort() {
        if(viewPort == null) viewPort = nativeGetViewPort(screenPtr);
        return viewPort;
    }
    
    /**
     * Flashes the video display
     */
    public void displayBeep() {
        nativeDisplayBeep(this.screenPtr);
    }
        
    
    /**
     * This package private method returns the screen pointer
     *
     * @return the screen pointer (int)
     */
    int getScreenPtr() {
        return this.screenPtr;
    }
    
    /**
     * Returns the screen's visual info
     *
     * @return the visual info
     */
    public int getVisualInfo() {
        if(this.vi == 0) this.vi = this.nativeGetVisualInfo(this.screenPtr);
        return this.vi;
    }
    
    /* ------------------------------------------------------------
     * Native methods
     * ------------------------------------------------------------ */
    
    /**
     * This native method fills all the variables with data from the 
     * Workbench screen
     */
    protected native void obtainWorkbenchScreen();
    
    /**
     * This native method creates a new screen as it is requested in
     * the details
     */
    protected native int openScreen();
    
    /**
     * This native method closes a screen again
     */
    protected native void closeScreen(int screenPtr);
    
    /**
     * Returns the screen's rastport
     *
     * @param screenPtr (int) the screen pointer
     * @return the rastport (RastPort)
     */
    protected native RastPort nativeGetRastPort(int screenPtr);
    
    /**
     * Returns the screen's viewport
     *
     * @param screenPtr (int) the screen Pointer
     * @return the viewport (ViewPort)
     */
    protected native ViewPort nativeGetViewPort(int screenPtr);
    
    /**
     * Lets the display blink/flash
     *
     * @param screenPtr (int) the screen Pointer
     */
    protected native void nativeDisplayBeep(int screenPtr);
    
    /**
     * This method returns the pointer to the screen's visual info
     *
     * @return the screen's visual info
     */
    protected native int nativeGetVisualInfo(int screenPtr);
    
    /**
     * This method frees the visual info again
     *
     * @param the visual info pointer
     */
    protected native void nativeFreeVisualInfo(int viPtr);
    
    /**
     * The finalizer makes sure that a screen gets closed when the
     * VM quits
     */
    protected void finalize() throws Throwable {
        super.finalize();
        if(screenPtr != 0) destroy();
    }

    /** Indices for getDrawPens() */
    public static final int PEN_TEXT = 0, PEN_SHINE = 1, PEN_SHADOW = 2, PEN_FILL = 3, PEN_FILLTEXT = 4, PEN_BACKGROUND = 5;
    /** The pens (see getDrawPens) */
    private int[] drawPens;

    /**
     * Returns the pens that the user chose for gadgets on this screen
     *
     * @return pen numbers, see PEN_TEXT and the others (int[])
     */
    public int[] getDrawPens() {
        // (not synchronized: asked for often, and always the same)
        if(drawPens == null) {
            int[] pens = { 1, 2, 1, 3, 1, 0 };
            nativeGetDrawPens(this.screenPtr, pens);
            drawPens = pens;
        }
        return drawPens;
    }

    /**
     * Fills in the pen numbers
     */
    protected native void nativeGetDrawPens(int screenPtr, int[] pens);

    /**
     * Returns the borders of a window with a title bar on this screen
     *
     * @return top, left, bottom, right, bottom with a size gadget (int[])
     */
    public int[] getWindowBorders() {
        int[] sizes = { 11, 4, 2, 4, 10 };
        nativeGetBorders(this.screenPtr, sizes);
        return sizes;
    }

    /**
     * Fills in the border sizes
     */
    protected native void nativeGetBorders(int screenPtr, int[] sizes);
}

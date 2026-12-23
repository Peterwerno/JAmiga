/*
 * Font.java
 *
 * Created on 20. Februar 2005, 21:57
 */

package org.jamiga.intuition;

import java.util.Vector;

/**
 * This class represents intuition fonts and implements methods to load fonts,
 * scan available fonts, etc.
 * To actually USE a font, the RastPort.setFont method must be used and a
 * Font object (instance) must be provided as parameter.
 *
 * @author  Peter Werno
 */
public class Font {
    /** Font flags */
    public static final int FONT_TYPE_MEMORY = 1;
    public static final int FONT_TYPE_DISK = 2;
    public static final int FONT_TYPE_SCALED = 4;
    public static final int FONT_TYPE_BITMAP = 8;
    public static final int FONT_TYPE_TAGGED = 65536;
    
    /** Font styles */
    public static final int FONT_STYLE_NORMAL       = 0x00;
    public static final int FONT_STYLE_UNDERLINED   = 0x01;
    public static final int FONT_STYLE_BOLD         = 0x02;
    public static final int FONT_STYLE_ITALIC       = 0x04;
    public static final int FONT_STYLE_EXTENDED     = 0x08;
    public static final int FONT_STYLE_COLORFONT    = 0x40;
    public static final int FONT_STYLE_TAGGED       = 0x80;
    
    /** Font flags */
    public static final int FONT_FLAG_ROMFONT       = 0x01;
    public static final int FONT_FLAG_DISKFONT      = 0x02;
    public static final int FONT_FLAG_REVPATH       = 0x04;
    public static final int FONT_FLAG_TALLDOT       = 0x08;
    public static final int FONT_FLAG_WIDEDOT       = 0x10;
    public static final int FONT_FLAG_PROPORTIONAL  = 0x20;
    public static final int FONT_FLAG_DESIGNED      = 0x40;
    public static final int FONT_FLAG_REMOVED       = 0x80;
    
    /** Stores the font name */
    String name;
    /** Stores the font height/size */
    int height;
    /** Stores the font style */
    int style;
    /** Stores the font flags */
    int flags;
    /** Stores type information about the font */
    int type;
    /** Stores a pointer to testfont structure */
    int textFontPtr;
    
    /** Stores the previously opened fonts */
    static Vector fonts = new Vector();
    static Font[] availCache = null;
    
    /**
     * Static initializer
     */
    static {
        System.loadLibrary("jamint");
    }
    
    /**
     * Creates a new instance of Font. This is a protected method as it should
     * only ever be called by internal methods. It requires the parameters that
     * a TextAttr structure will return.
     *
     * @param name (String) the font name
     * @param height (int) the font size/height
     * @param style (int)
     * @param flags (int)
     * @param type (int)
     */
    protected Font(String name, int height, int style, int flags, int type) {
        this.name = name;
        this.height = height;
        this.style = style;
        this.flags = flags;
        this.type = type;
    }
    
    /**
     * Creates a new instance of Font. This method does not require the type
     * attribute, as it can be determined by flags & style
     *
     * @param name (String)
     * @param height (int)
     * @param style (int)
     * @param flags (int)
     */
    Font(String name, int height, int style, int flags) {
        this.name = name;
        this.height = height;
        this.style = style;
        this.flags = flags;
        
        int assignType = 0;
        if((flags & FONT_FLAG_DISKFONT) != 0)
            assignType |= FONT_TYPE_DISK;
        else
            assignType |= FONT_TYPE_MEMORY;
        
        if((flags & (FONT_FLAG_TALLDOT | FONT_FLAG_WIDEDOT)) != 0)
            assignType |= FONT_TYPE_SCALED;
        
        if((style & FONT_STYLE_TAGGED) != 0)
            assignType |= FONT_TYPE_TAGGED;
        
        this.type = assignType;
    }
    
    /**
     * Returns the font's name
     *
     * @return the name (String)
     */
    public String getName() {
        return this.name;
    }
    
    /**
     * Return the font height
     *
     * @return the height (int)
     */
    public int getHeight() {
        return this.height;
    }
    
    /**
     * Return the font style info
     *
     * @return the style (int)
     */
    public int getStyle() {
        return this.style;
    }
    
    /**
     * Return the font flags
     *
     * @return the flags (int)
     */
    public int getFlags() {
        return this.flags;
    }
    
    /**
     * Returns the font's type information
     *
     * @return the type (int)
     */
    public int getType() {
        return this.type;
    }
    
    /**
     * This method returns a list of all available fonts in memory or on disk
     *
     * @return the fonts (Font[])
     */
    public synchronized static Font[] getAvailableFonts() {
        if(availCache != null) return availCache;
        
        Font[] list = nativeGetAvailableFonts(FONT_TYPE_MEMORY | FONT_TYPE_DISK);
        
        for(int i=0; i<list.length; i++) {
            boolean equals = false;
            for(int j=0; j<fonts.size(); j++) {
                Font currFont = (Font)fonts.get(j);
                if(currFont.equals(list[i])) {
                    equals = true;
                    break;
                }
            }
            if(!equals) fonts.add(list[i]);
        }
        availCache = list;
        return list;
    }
    
    /**
     * This method opens the font
     */
    public synchronized void open() throws IntuitionException {
        int ptr = 0;
        if((this.type & FONT_TYPE_DISK) != 0)
            ptr = nativeOpenDiskFont(name, height, style, flags);
        else
            ptr = nativeOpenFont(name, height, style, flags);
        
        if(ptr == 0) throw new IntuitionException("Cannot open font");
        this.textFontPtr = ptr;
    }
    
    /**
     * Closes a font
     */
    public synchronized void close() {
        if(textFontPtr != 0) {
            nativeCloseFont(textFontPtr);
            textFontPtr = 0;
        }
    }
    
    /**
     * This package-private method returns the text Font pointer.
     * It is not accessible outside the intuition package, but it is
     * (e.g.) called by the RastPort.setFont method
     *
     * @return the text Font structure pointer (int)
     */
    int getTextFontPtr() throws IntuitionException {
        if(textFontPtr == 0) open();
        return textFontPtr;
    }
    
    /**
     * This method compares two fonts for their "equalness"
     *
     * @param obj (Object)
     * @return if the two are equal
     */
    public boolean equals(Object obj) {
        if(obj instanceof Font) {
            Font other = (Font)obj;
            if(this.name.equalsIgnoreCase(other.getName()) &&
               (this.height == other.getHeight()) &&
               (this.style == other.getStyle()) &&
               (this.flags == other.getFlags()))
                return true;
        }
        return false;
    }
    
    /**
     * The finalizer
     */
    protected void finalize() throws Throwable {
        super.finalize();
        if(textFontPtr != 0) close();
    }
    
    /**
     * Creates a new Font object or loads from "cache"
     *
     * @param name (String)
     * @param height (int)
     * @param style (int)
     * @param flags (int)
     */
    public synchronized static Font createFont(String name, int height, int style, int flags) {
        // try to find Font in static list first
        for(int i=0; i<fonts.size(); i++) {
            Font checkFont = (Font)fonts.get(i);
            
            if(checkFont.getName().equalsIgnoreCase(name) &&
               (checkFont.getHeight() == height) &&
               (checkFont.getStyle() == style) &&
               (checkFont.getFlags() == flags))
                return checkFont;
        }
        
        // Only if execution gets here, new font instance is needed
        Font retVal = new Font(name, height, style, flags);
        fonts.add(retVal);
        return retVal;
    }
    
    /* ---------------------------------------------------------------------
     * NATIVE METHODS
     * --------------------------------------------------------------------- */
    
    /**
     * This method returns an array of Font objects of all available fonts
     *
     * @return the available fonts
     */
    protected static native Font[] nativeGetAvailableFonts(int flags);
    
    /**
     * This method natively opens a font that is already in memory
     *
     * @param name (String) the font name
     * @param height (int) the font height
     * @param style (int) the font style
     * @param flags (int) the flags
     */
    protected static native int nativeOpenFont(String name, int height, int style, int flags);
    
    /**
     * This method natively loads a font from disk and opens it
     *
     * @param name (String) the font name
     * @param height (int) the font height
     * @param style (int) the font style
     * @param flags (int) the flags
     */
    protected static native int nativeOpenDiskFont(String name, int height, int style, int flags);
    
    /**
     * This method closes the font after it has been used.
     *
     * @param textFontPtr (int) a pointer to the textfont structure
     */
    protected static native void nativeCloseFont(int textFontPtr);

    /** Sizes of the default font (see getDefaultMetrics) */
    private static int[] defaultMetrics;

    /**
     * Returns the sizes of the font that windows draw with
     *
     * @return height, baseline and the widths of the characters 0 - 255
     */
    public static int[] getDefaultMetrics() {
        // (not synchronized: asked for often, and the same for all)
        if(defaultMetrics == null) {
            int[] m = new int[258];
            nativeMetrics(0, m);
            defaultMetrics = m;
        }
        return defaultMetrics;
    }

    /**
     * Returns the sizes of this font, which must be open
     *
     * @return the same values as getDefaultMetrics()
     */
    public int[] getMetrics() {
        int[] m = new int[258];
        nativeMetrics(textFontPtr, m);
        return m;
    }

    /** Is it a colour font? They need more than one pen. */
    public boolean isColorFont() {
        return (nativeGetStyle(textFontPtr) & FONT_STYLE_COLORFONT) != 0;
    }

    /**
     * Opens a font without the list of all fonts, which takes long to read
     *
     * @param name (String) with ".font" at the end
     * @param height (int) the size in pixels
     * @param designed (boolean) the nearest size that there is, instead of
     *                 changing the size of the letters
     * @return the font, null when there is none of this name
     */
    public static Font open(String name, int height, boolean designed) {
        int ptr = nativeOpenDiskFont(name, height, FONT_STYLE_NORMAL, designed ? FONT_FLAG_DESIGNED : 0);
        if(ptr == 0) return null;
        Font f = new Font(name, height, FONT_STYLE_NORMAL, 0);
        f.textFontPtr = ptr;
        return f;
    }

    /**
     * Fills in height, baseline and 256 character widths of a font (0: the
     * default font)
     */
    protected static native void nativeMetrics(int textFontPtr, int[] sizes);

    /** The style bits of an open font */
    protected static native int nativeGetStyle(int textFontPtr);
}

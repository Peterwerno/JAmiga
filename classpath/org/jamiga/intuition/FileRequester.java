/*
 * FileRequester.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition;

/**
 * The file requester of the system (asl.library): lets the user choose a
 * file. An object is good for one request.
 */
public class FileRequester {
    private final String title, startDrawer, startFile;
    private final boolean save, filter;
    private final int x, y;
    /** The native requester, 0: none */
    private int requesterPtr;
    private boolean aborted;
    private String drawer, file;

    static {
        System.loadLibrary("jamint");
    }

    /**
     * Prepares a request
     *
     * @param title (String) the title of the requester
     * @param drawer (String) the drawer to show first
     * @param file (String) the file name to start with
     * @param save (boolean) true for a file to write, false: to read
     * @param filter (boolean) ask accept() which files to show
     * @param x (int) where the requester opens
     * @param y (int)
     */
    public FileRequester(String title, String drawer, String file, boolean save, boolean filter, int x, int y) {
        this.title = title;
        this.startDrawer = drawer;
        this.startFile = file;
        this.save = save;
        this.filter = filter;
        this.x = x;
        this.y = y;
    }

    /**
     * Shows the requester and waits until the user has chosen
     *
     * @return true when the user has chosen a file, false after "Cancel"
     *         or abort()
     */
    public boolean request() throws IntuitionException {
        synchronized(this) {
            if(aborted) return false;
            requesterPtr = nativeCreate(title, startDrawer, startFile, save, filter, x, y);
            if(requesterPtr == 0) throw new IntuitionException("No file requester (asl.library, memory)");
        }
        try {
            if(!nativeRequest(requesterPtr) || aborted) return false;
            drawer = nativeResult(requesterPtr, false);
            file = nativeResult(requesterPtr, true);
            return true;
        }
        finally {
            synchronized(this) {
                nativeFree(requesterPtr);
                requesterPtr = 0;
            }
        }
    }

    /** Closes the requester; for other threads than the one in request() */
    public synchronized void abort() {
        aborted = true;
        if(requesterPtr != 0) nativeAbort(requesterPtr);
    }

    /** Returns the drawer that was chosen, as the user sees it */
    public String getDrawer() {
        return drawer;
    }

    /** Returns the name of the file that was chosen */
    public String getFile() {
        return file;
    }

    /**
     * Tells if the requester shows a file (called by nativeRequest())
     *
     * @param drawer (String) the drawer
     * @param name (String) the file
     */
    protected boolean accept(String drawer, String name) {
        return true;
    }

    private native int nativeCreate(String title, String drawer, String file, boolean save, boolean filter, int x, int y);

    private native boolean nativeRequest(int ptr);

    private native String nativeResult(int ptr, boolean file);

    private native void nativeAbort(int ptr);

    private native void nativeFree(int ptr);
}

/*
 * StartupThread.java
 *
 * Created on 24. Januar 2004, 09:53
 */

package org.jamiga.startup;

/**
 *
 * @author  Peter Werno
 */
public class StartupThread extends Thread {
    /** Creates a new instance of StartupThread */
    public StartupThread() {
    }
    
    public native void run();
}

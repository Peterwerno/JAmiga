/*
 * JAmigaAWTThread.java
 *
 * Created on 23. Januar 2004, 20:53
 */

package org.jamiga.awt;

import java.util.Vector;
import java.util.Iterator;
import java.util.EventObject;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaAWTThread extends Thread {
    boolean running;
    Vector windowList;
    Vector eventList;

    /** Creates a new instance of JAmigaAWTThread */
    public JAmigaAWTThread() {
        running = false;
        windowList = new Vector();
    }
    
    public void run() {
        if(running) return;
        running = true;
        System.out.println("Entering JAmiga AWT Thread");
        while(windowList.size() > 0) {
            synchronized(windowList) {
                try {
                    windowList.wait();
                }
                catch(Exception e) {}
            }
            if(eventList.size() > 0) {
                Iterator evIt = eventList.iterator();
                while(evIt.hasNext()) {
                    Object event = evIt.next();
                    if(event instanceof java.awt.AWTEvent) {
                        JAmigaToolkit.systemQueue.postEvent((java.awt.AWTEvent)event);
                    }
                }
            }
        }
        running = false;
    }
    
    public void addWindow(JAmigaWindowPeer win) {
	synchronized(windowList) {
            windowList.add(win);
            windowList.notify();
        }
    }
    
    public void delWindow(JAmigaWindowPeer win) {
        synchronized(windowList) {
            windowList.remove(win);
            windowList.notify();
        }
    }

    public void addMessage(EventObject event) {
    }
    
    public void disposeWindows() {
        Iterator myIt = windowList.iterator();
        while(myIt.hasNext()) {
            JAmigaWindowPeer jwp = (JAmigaWindowPeer)myIt.next();
            jwp.dispose();
        }
    }
    
    public static void main(String[] args) {
        System.out.println("Trying to start Thread...");
        JAmigaAWTThread myThread = new JAmigaAWTThread();
//        myThread.start();
        myThread.run();
    }
}

/*
 * MessagePort.java
 *
 * Created on 21. Februar 2005, 20:17
 */

package de.jamiga.msg;

/**
 *
 * @author  peter
 */
public class MessagePort {
    
    /** Stores the name of a named port */
    String name;
    /** Stores the pointer to the port encoded in an int */
    int portPtr;
    /** Stores, if this port should be closed when the object gets destructed */
    boolean closePort;
    
    /**
     * Loads the native library
     */
    static {
        System.loadLibrary("jammsg");
    }
    
    /**
     * Creates a new instance of MessagePort
     */
    public MessagePort() throws MessagingException {
        this(null);
    }
    
    /**
     * Creates a new instance of MessagePort by supplying the port
     * pointer. This should usually only be called by the native part
     *
     * @param portPtr (int)
     */
    protected MessagePort(int portPtr) {
        this.portPtr = portPtr;
        this.closePort = false;
    }
    
    /**
     * Creates a new named messageport
     */
    public MessagePort(String name) throws MessagingException {
        this.name = name;
        portPtr = openPort(name);
        this.closePort = true;
    }
    
    /**
     * Returns the name of this port
     *
     * @return the port name (String) or null for an unnamed port
     */
    public String getName() {
        return this.name;
    }
    
    /**
     * Finds a named message port
     *
     * @param name (String) name of the port that should be found
     * @return the messageport
     */
    public static native MessagePort findPort(String name) throws MessagingException;
    
    /**
     * Silently waits for messages to arrive at this port
     */
    public void waitPort() throws MessagingException {
        if(portPtr == 0) throw new MessagingException("Port not open");
        nativeWaitPort(portPtr);
    }
    
    /**
     * Send a message to the port
     *
     * @param msg (Message) the message to send
     */
    public void putMsg(Message msg) throws MessagingException {
        if(portPtr == 0) throw new MessagingException("Port not open");
        nativePutMsg(portPtr, msg);
    }
    
    /**
     * Gets the first message from the messageport. If no message is
     * available, it will return null.
     *
     * @return the message (Message) or null
     */
    public Message getMsg() throws MessagingException {
        if(portPtr == 0) throw new MessagingException("Port not open");
        return nativeGetMsg(portPtr, -1);
    }
    
    /**
     * This method can be called by classes that extend this basic
     * messageport and want to always request a certain length of messages
     *
     * @param expectedLength (int)
     * @return the message (Message) or null
     */
    protected Message getMsg(int expectedLength) throws MessagingException {
        if(portPtr == 0) throw new MessagingException("Port not open");
        return nativeGetMsg(portPtr, expectedLength);
    }
    
    /**
     * Waits for the next message of Intuition and replies to it at once.
     * Movements of the mouse that were not read yet are merged.
     *
     * @param data (int[]) gets class, code, qualifier, mouse x, mouse y,
     *             the pointer to the window and two characters of a key,
     *             see WindowMessagePort.waitMsg()
     */
    protected void waitIntuiMsg(int[] data) throws MessagingException, InterruptedException {
        if(portPtr == 0) throw new MessagingException("Port not open");
        nativeWaitIntuiMsg(portPtr, data);
    }
    
    /**
     * closes the port
     */
    public synchronized void close() throws MessagingException {
        if(portPtr == 0) throw new MessagingException("Port not open");
        if(!closePort) throw new MessagingException("this port cannot be closed");
        
        nativeClose(portPtr);
        portPtr = 0;
    }
    
    /**
     * The finalizer needs to make sure that a port is closed when this
     * object gets garbage collected
     */
    protected void finalize() throws Throwable {
        super.finalize();
        if((portPtr != 0) && closePort) close();
    }
    
    /**
     * A package-accessable method to obtain the port pointer
     *
     * @return the port pointer
     */
    int getPortPtr() {
        return this.portPtr;
    }
    
    /* ----------------------------------------------------------------
     * This is where the "nativeXXX" messages begin
     * ---------------------------------------------------------------- */
    
    /**
     * Opens a port and returns the pointer as int
     *
     * @param name (String) the port name
     */
    protected static native int openPort(String name);
    
    /**
     * waits for a message to arrive at the port
     *
     * @param portPtr (int) the port pointer
     */
    protected static native void nativeWaitPort(int portPtr);
    
    /**
     * waits for a message of Intuition, see waitIntuiMsg()
     *
     * @param portPtr (int) the port pointer
     * @param data (int[]) gets the parts of the message
     */
    protected static native void nativeWaitIntuiMsg(int portPtr, int[] data) throws InterruptedException;
    
    /**
     * sends a message to a port
     *
     * @param portPtr (int) the port pointer
     * @param message (Message) the message
     */
    protected static native void nativePutMsg(int portPtr, Message message);
    
    /**
     * Reads a message from the port
     *
     * @param portPtr (int) the port pointer
     * @return the message (Message) or null
     */
    protected static native Message nativeGetMsg(int portPtr, int expectedLength);
    
    /**
     * Closes a message port again
     *
     * @param portPtr (int) the port pointer
     */
    protected static native void nativeClose(int portPtr);
}

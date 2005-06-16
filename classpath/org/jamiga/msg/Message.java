/*
 * Message.java
 *
 * Created on 21. Februar 2005, 20:18
 */

package org.jamiga.msg;

/**
 *
 * @author  peter
 */
public class Message {
    /** stores the content of the message */
    byte[] content;
    /** stores an eventual reply port */
    MessagePort replyPort;
    /** store a pointer to the underlying message structure */
    int messagePtr;
    /** stores a flag if the underlying message structure must be deallocated */
    boolean deallocateMsg;
    
    /**
     * loads the native library
     */
    static {
        System.loadLibrary("jammsg");
    }
    
    /**
     * Creates a new instance of Message
     *
     * @param content (byte[]) what should go into the message
     * @param replyPort (MessagePort) the port that a reply is expected
     */
    public Message(byte[] content, MessagePort replyPort) {
        this.content = content;
        this.replyPort = replyPort;
        this.messagePtr = nativeCreateMessage(content, replyPort);
        this.deallocateMsg = true;
    }
    
    /**
     * Creates a new instance of Message where the message already
     * existed and should not be deallocated
     *
     * @param content (byte[]) the actual content of the message
     * @param replyPort (MessagePort) a port to send a reply on (or null)
     * @param messagePtr (int) the pointer to the message structure
     */
    public Message(byte[] content, MessagePort replyPort, int messagePtr) {
        this.content = content;
        this.replyPort = replyPort;
        this.messagePtr = messagePtr;
        this.deallocateMsg = false;
    }
    
    /**
     * Returns the content of the message
     *
     * @return the content (byte[])
     */
    public byte[] getContent() {
        return this.content;
    }
    
    /**
     * Returns the reply port messageport
     *
     * @return the reply port (MessagePort)
     */
    public MessagePort getReplyPort() {
        return this.replyPort;
    }
    
    /**
     * Sends a reply to the message
     */
    public void reply() {
        if(replyPort == null) return;
        nativeReply(messagePtr);
        replyPort = null;
    }
    
    /**
     * removes a message from memory
     */
    public void close() {
        this.replyPort = null;
        if(this.deallocateMsg) nativeDeallocateMessage(messagePtr);
        this.deallocateMsg = false;
    }
    
    /**
     * The finalizer makes sure that all allocated memory is released
     * appropriately
     */
    protected void finalize() throws Throwable {
        super.finalize();
        if(deallocateMsg)
            nativeDeallocateMessage(messagePtr);
        else
            reply();
    }
    
    /**
     * This package private method returns the message pointer
     *
     * @return the message pointer (int)
     */
    int getMessagePtr() {
        return this.messagePtr;
    }
    
    /* ----------------------------------------------------------------
     * This is where the native stuff begins
     * ---------------------------------------------------------------- */
    
    /**
     * This method creates a new message structure and returns a pointer
     * to it as integer
     *
     * @param content (byte[]) the message content
     * @param replyPort (MessagePort) an optional reply port
     * @return the message structure (int)
     */
    protected static native int nativeCreateMessage(byte[] content, MessagePort replyPort);
    
    /**
     * This message replies to the replyport of the message
     *
     * @param messagePtr (int) the message pointer
     */
    protected static native void nativeReply(int messagePtr);
    
    /**
     * This method makes sure that a message is appropriately deallocated
     * from memory
     *
     * @param messagePtr (int)
     */
    protected static native void nativeDeallocateMessage(int messagePtr);
}

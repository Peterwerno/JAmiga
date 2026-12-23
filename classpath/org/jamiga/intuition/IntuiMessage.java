/*
 * IntuiMessage.java
 *
 * Created on 26. Februar 2005, 10:37
 */

package org.jamiga.intuition;

import org.jamiga.msg.Message;
import org.jamiga.msg.MessagePort;

/**
 *
 * @author  peter
 */
public class IntuiMessage extends Message {
    public static final int MOUSE_CODE_LBUTTON      = 0x68;
    public static final int MOUSE_CODE_RBUTTON      = 0x69;
    public static final int MOUSE_CODE_MBUTTON      = 0x6A;
    public static final int MOUSE_CODE_BUTTONUP     = 0x80;
    
    /** Stores the IDCMP Message type */
    int messageType;
    /** Code field, e.g. for menu number */
    int code;
    /** The inputEvent's qualifier */
    int qualifier;
    /** The object that caused the event (e.g. Gadget, Screen, ...) */
    int causePtr;
    Object cause;
    /** The mouse coordinates */
    int mouseX, mouseY;
    /** The time when this event occurred */
    int seconds, micros;
    /** some window pointer reference */
    int windowPtr;
    /** Some special link pointer */
    int specialLink;
    /** Additional pointer (occasionally) */
    boolean hasAdditionalInfo;
    int additionalInfo;
    
    /** Stores a base message, or null */
    Message base;
    
    /**
     * Creates a new instance of IntuiMessage, based on a message that has
     * already been created before
     *
     * @param base (Message)
     */
    public IntuiMessage(Message base) {
        super(base.getContent(), base.getReplyPort(), 0);
        byte[] content = base.getContent();
        this.base = base;
        
        if(content.length >= 32) parseMessage(content);
    }
    
    /**
     * Creates a new instance of IntuiMessage
     *
     * @param content (byte[])
     * @param replyPort (MessagePort)
     * @messagePtr (int)
     */
    public IntuiMessage(byte[] content, MessagePort replyPort, int messagePtr) {
        super(content, replyPort, messagePtr);
        
        if(content.length < 32) return;
        // Now browse through the content to fill properties
        parseMessage(content);
    }
        
    /**
     * Parses a byte array for the intuimessage properties
     *
     * @param content (byte[])
     */
    protected void parseMessage(byte[] content) {
        messageType = ((((int)content[0]) & 0x000000FF) << 24) | ((((int)content[1]) & 0x000000FF) << 16) |
                      ((((int)content[2]) & 0x000000FF) << 8) | ((((int)content[3]) & 0x000000FF));
        
        code = ((((int)content[4]) & 0x000000FF) << 8) | (((int)content[5]) & 0x000000FF);
        
        qualifier = ((((int)content[6]) & 0x000000FF) << 8) | (((int)content[7]) & 0x000000FF);
       
        causePtr = ((((int)content[8]) & 0x000000FF) << 24) | ((((int)content[9]) & 0x000000FF) << 16) |
                   ((((int)content[10]) & 0x000000FF) << 8) | ((((int)content[11]) & 0x000000FF));
        cause = Gadget.findObject(causePtr);
        
        mouseX = (((int)content[12]) << 8) | (((int)content[13]) & 0x000000FF);    // signed: left of or above the window
        
        mouseY = (((int)content[14]) << 8) | (((int)content[15]) & 0x000000FF);
        
        seconds = ((((int)content[16]) & 0x000000FF) << 24) | ((((int)content[17]) & 0x000000FF) << 16) |
                  ((((int)content[18]) & 0x000000FF) << 8) | ((((int)content[19]) & 0x000000FF));

        micros = ((((int)content[20]) & 0x000000FF) << 24) | ((((int)content[21]) & 0x000000FF) << 16) |
                 ((((int)content[22]) & 0x000000FF) << 8) | ((((int)content[23]) & 0x000000FF));
        
        windowPtr = ((((int)content[24]) & 0x000000FF) << 24) | ((((int)content[25]) & 0x000000FF) << 16) |
                    ((((int)content[26]) & 0x000000FF) << 8) | ((((int)content[27]) & 0x000000FF));
        
        specialLink = ((((int)content[28]) & 0x000000FF) << 24) | ((((int)content[29]) & 0x000000FF) << 16) |
                      ((((int)content[30]) & 0x000000FF) << 8) | ((((int)content[31]) & 0x000000FF));
        
        if(content.length > 32) {
            hasAdditionalInfo = true;
            additionalInfo = ((((int)content[32]) & 0x000000FF) << 24) | ((((int)content[33]) & 0x000000FF) << 16) |
                             ((((int)content[34]) & 0x000000FF) << 8) | ((((int)content[35]) & 0x000000FF));
        }
    }
    
    /**
     * Returns the type of the message
     *
     * @return the messageType (int)
     */
    public int getMessageType() {
        return this.messageType;
    }
    
    /**
     * Returns the code (i.e. for menus)
     *
     * @return the (menu) code
     */
    public int getCode() {
        return this.code;
    }
    
    /**
     * Returns the message qualifier
     *
     * @return the qualifier (int)
     */
    public int getQualifier() {
        return this.qualifier;
    }
    
    /**
     * Returns the cause Pointer
     *
     * @return the cause pointer (int)
     */
    public int getCausePtr() {
        return this.causePtr;
    }
    
    /**
     * Returns the cause object
     *
     * @return the cause (Object)
     */
    public Object getCause() {
        return this.cause;
    }
    
    /**
     * Returns the mouse X Coordinate
     *
     * @return the x coordinate (int)
     */
    public int getMouseX() {
        return this.mouseX;
    }
    
    /**
     * Returns the mouse Y Coordinate
     *
     * @return the y coordinate (int)
     */
    public int getMouseY() {
        return this.mouseY;
    }
    
    /**
     * Returns the seconds when the event occurred
     *
     * @return the seconds (int)
     */
    public int getSeconds() {
        return this.seconds;
    }
    
    /**
     * Returns the microseconds when the event occurred
     *
     * @return the micros (int)
     */
    public int getMicros() {
        return this.micros;
    }
    
    /**
     * Returns the window pointer
     *
     * @return the window pointer (int)
     */
    public int getWindowPtr() {
        return this.windowPtr;
    }
    
    /**
     * Returns the special link pointer
     *
     * @return the special link (int)
     */
    public int getSpecialLink() {
        return this.specialLink;
    }
    
    /**
     * Returns, if this message has additional info
     *
     * @return if this message has additional info (boolean)
     */
    public boolean hasAdditionalInfo() {
        return this.hasAdditionalInfo;
    }
    
    /**
     * Returns the additional info
     *
     * @return the additional info (int)
     */
    public int getAdditionalInfo() {
        return this.additionalInfo;
    }
    
    /**
     * Overwrites the reply method to check if base is set
     */
    public void reply() {
        if(base != null)
            base.reply();
        else
            super.reply();
    }
}

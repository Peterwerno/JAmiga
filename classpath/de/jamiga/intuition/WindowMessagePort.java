/*
 * WindowMessagePort.java
 *
 * Created on 26. Februar 2005, 11:21
 */

package de.jamiga.intuition;

import de.jamiga.msg.Message;
import de.jamiga.msg.MessagePort;
import de.jamiga.msg.MessagingException;

/**
 * This class implements a messageport that listens on windows and
 * returns IntuiMessages
 *
 * @author  peter
 */
public class WindowMessagePort extends MessagePort {
    public static final int INTUIMESSAGESIZE = 56;
    
    /**
     * Creates a new instance of WindowMessagePort
     *
     * @param portPtr (int) the native pointer to the msg port
     */
    protected WindowMessagePort(int portPtr) {
        super(portPtr);
    }
    
    /**
     * Creates a new instance of WindowMessagePort
     */
    public WindowMessagePort() throws MessagingException {
    }
    
    /**
     * returns a message on the port as IntuiMessage
     *
     * @return the message as intuiMessage
     */
    public IntuiMessage getIntuiMsg() throws MessagingException {
        return (IntuiMessage)getMsg(INTUIMESSAGESIZE);
    }
    
    /**
     * Returns an IntuiMessage, covered as Message
     *
     * @return the message (Message)
     */
    public Message getMsg() throws MessagingException {
        Message msg = super.getMsg(INTUIMESSAGESIZE);
        if(msg == null) return null;
        IntuiMessage retVal = new IntuiMessage(msg);
        
        return retVal;
    }
    
    /** What waitMsg() puts into its array */
    public static final int CLASS = 0, CODE = 1, QUALIFIER = 2, MOUSE_X = 3, MOUSE_Y = 4, WINDOW = 5,
                            KEY = 6, PLAIN_KEY = 7, SIZE = 8;
    
    /**
     * Waits for the next message and replies to it, without an object for
     * it: getMsg() makes four, too many for each movement of the mouse.
     * Movements that nobody has read yet become one. CLASS is 0 when the
     * signal came without a message: see Window.getIcons(). When a key went
     * down (WINDOW_EVENT_RAWKEY), KEY is its character in the keymap of the
     * user, and PLAIN_KEY the one it has without shift, alt and the others;
     * -1 when it has none.
     *
     * @param data (int[]) SIZE values, see CLASS and the others
     */
    public void waitMsg(int[] data) throws MessagingException, InterruptedException {
        waitIntuiMsg(data);
    }
}

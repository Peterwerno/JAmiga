/*
 * WindowMessagePort.java
 *
 * Created on 26. Februar 2005, 11:21
 */

package org.jamiga.intuition;

import org.jamiga.msg.Message;
import org.jamiga.msg.MessagePort;
import org.jamiga.msg.MessagingException;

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
        System.out.println("New Window Message port at address: " + portPtr);
    }
    
    /**
     * Creates a new instance of WindowMessagePort
     */
    public WindowMessagePort() throws MessagingException {
        System.out.println("new dynamic message port");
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
}

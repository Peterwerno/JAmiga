/*
 * TestMessage.java
 *
 * Created on 21. Februar 2005, 22:28
 */

import org.jamiga.msg.*;

/**
 *
 * @author  peter
 */
public class TestMessage extends Thread{
    public static MessagePort port;
    
    /** Creates a new instance of TestMessage */
    public TestMessage() {
    }
    
    public void run() {
        try {
            System.out.println("SUB: Creating replyport");
            MessagePort replyPort = new MessagePort();
            System.out.println("SUB: Generating message");
            byte[] content = new byte[1];
            content[0] = 6;
            Message msg = new Message(content, replyPort);
            System.out.println("SUB: Waiting 5 seconds");
            Thread.sleep(5000);
            System.out.println("SUB: Sending message");
            port.putMsg(msg);
            System.out.println("SUB: Now waiting for reply");
            replyPort.waitPort();
            System.out.println("SUB: Reply arrived, now removing message");
            msg.close();
            System.out.println("SUB: Removing reply port");
            replyPort.close();
            System.out.println("SUB: Done, EXITING");
        }
        catch (Exception e) {}
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        System.out.println("MAIN: Creating port");
        port = new MessagePort();
        System.out.println("MAIN: Success. Now staring subthread");
        TestMessage myMsg = new TestMessage();
        myMsg.start();
        
        System.out.println("MAIN: Now waiting for message on port");
        port.waitPort();
        System.out.println("MAIN: Message has arrived");
        Message msg = port.getMsg();
        byte[] content = msg.getContent();
        for(int i=0; i<content.length; i++) {
            System.out.println("MAIN: content at " + i +" is: " + content[i]);
        }
        System.out.println("MAIN: Sending reply");
        msg.reply();
        System.out.println("MAIN: Done, now closing port");
        port.close();
        System.out.println("MAIN: EXITING");
    }
    
}

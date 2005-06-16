/*
 * Test10Windows.java
 *
 * Created on 28. MŠrz 2005, 20:04
 */

import org.jamiga.intuition.*;
import org.jamiga.msg.*;

/**
 *
 * @author  peter
 */
public class Test10Windows extends Thread {
    int winNum;
    
    /** Creates a new instance of Test10Windows */
    public Test10Windows(int winNum) {
        this.winNum = winNum;
    }
    
    public void run() {
        try {
            System.out.println(winNum + ": Creating new window object");
            Window win = new Window("Window number " + winNum, winNum*10, winNum*10, 500, 400, Screen.workbenchScreen, Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_DRAGBAR, Window.WINDOW_EVENT_CLOSE);
            System.out.println(winNum + ": Opening window");
            win.open();
            System.out.println(winNum + ": Obtaining Port");
            MessagePort port = win.getMessagePort();
            // wait for next message, can only be close message!
            System.out.println(winNum + ": Waiting for closing");
            port.waitPort();
            System.out.println(winNum + ": Closing window again");
            win.close();
        }
        catch (Throwable e) {}
        System.out.println(winNum + ": Exiting Process");
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) {
        Screen myScreen = Screen.workbenchScreen;
        System.out.println("Now opening 10 windows. Close them all to end the application");
        for(int i=0; i<10; i++) {
            Test10Windows win = new Test10Windows(i);
            win.start();
        }
    }
    
}

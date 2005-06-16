/*
 * TestGadgets.java
 *
 * Created on 27. Februar 2005, 18:37
 */

import org.jamiga.intuition.*;
import org.jamiga.msg.*;

/**
 *
 * @author  peter
 */
public class TestGadgets {
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        Window myWin = new Window("Gadget Test", 10, 10, 500, 300, Screen.workbenchScreen, Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_DEPTHGADGET | Window.WINDOW_FLAG_DRAGBAR | Window.WINDOW_FLAG_GIMMEZEROZERO | Window.WINDOW_FLAG_SIZEBBOTTOM | Window.WINDOW_FLAG_SIZEGADGET, Window.WINDOW_EVENT_CLOSE | Window.WINDOW_EVENT_GADGETUP);
        
        myWin.open();
        System.out.println("Adding a gadget");
        Gadget myGad = new Gadget(null, Gadget.GADGET_KIND_BUTTON, 50, 50, 100, 30, "Button", null, Gadget.GADGET_FLAG_CENTER, null);
        myWin.add(myGad);
        System.out.println("adding a second gadget");
        Gadget myGad2 = new Gadget(null, Gadget.GADGET_KIND_CHECKBOX, 50, 100, 100, 30, "Checkbox", null, Gadget.GADGET_FLAG_ALIGNRIGHT, null);
        myWin.add(myGad2);
        
        for(int i=0; i<3; i++) {
            for (int j=0; j<3; j++) {
                myWin.add(new Gadget(null, Gadget.GADGET_KIND_BUTTON, 150 + i * 30, 50 + j * 30, 30, 30, "" + (i + j*3), null, Gadget.GADGET_FLAG_CENTER, null));
            }
        }
        
        MessagePort port = myWin.getMessagePort();
        boolean stop = false;
        int count = 1;
        while(!stop) {
            port.waitPort();
            IntuiMessage msg = (IntuiMessage)port.getMsg();
            
            if((msg.getMessageType() & Window.WINDOW_EVENT_CLOSE) != 0) {
                stop = true;
            }
            if((msg.getMessageType() & Window.WINDOW_EVENT_GADGETUP) != 0) {
                Object theGadget = msg.getCause();
                System.out.println("A gadget has been released!! Code: " + msg.getCode() + ", special link: " + msg.getSpecialLink() + ", window: " + Integer.toHexString(msg.getWindowPtr()) + ", qualifier: " + msg.getQualifier() + ", objPtr: " + msg.getCausePtr());
                
                if((theGadget != null) && (theGadget instanceof Gadget)) {
                    System.out.println("The cause is a GADGET !!!");
                    Gadget gad = (Gadget)theGadget;
                    System.out.println("Gadget text is: " + gad.getText());
                }
                Window eventWin = Window.findWindow(msg.getWindowPtr());
                if(eventWin != null) {
                    eventWin.setTitle("Button Clicked .. " + (count++));
                }
            }
            msg.reply();
            System.gc();
        }
//        myWin.remove(myGad2);
//        myWin.remove(myGad);
        myWin.close();
    }
    
}

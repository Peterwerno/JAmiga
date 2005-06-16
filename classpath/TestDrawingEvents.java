/*
 * TestDrawingEvents.java
 *
 * Created on 26. Februar 2005, 11:30
 */

import org.jamiga.intuition.*;
import org.jamiga.msg.*;

/**
 *
 * @author  peter
 */
public class TestDrawingEvents {
    
    /** Creates a new instance of TestDrawingEvents */
    public TestDrawingEvents() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        Window myWin = new Window("Drawing Window", 10, 10, 500, 300, Screen.workbenchScreen, Window.WINDOW_FLAG_ACTIVATE | Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_DEPTHGADGET | Window.WINDOW_FLAG_DRAGBAR | Window.WINDOW_FLAG_GIMMEZEROZERO | Window.WINDOW_FLAG_REPORTMOUSE, Window.WINDOW_EVENT_CLOSE | Window.WINDOW_EVENT_MOUSEBUTTONS | Window.WINDOW_EVENT_MOUSEMOVE);
        
        myWin.open();
        
        int xOffset = myWin.getRightBorderWidth();
        int yOffset = myWin.getTopBorderWidth();
        
        RastPort rp = myWin.getRastPort();
        ViewPort vp = myWin.getViewPort();
        
        Pen white = vp.getPen(255,255,255);
        Pen black = vp.getPen(0,0,0);
        
        rp.setColor(white);
        rp.rectFill(0, 0, 500, 300);
        rp.setColor(black);
        
        MessagePort msgPort = myWin.getMessagePort();
        
        boolean close = false;
        boolean button = false;
        
        while(!close) {
            msgPort.waitPort();
            IntuiMessage msg = (IntuiMessage)msgPort.getMsg();
            
            if(msg != null) {
                if((msg.getMessageType()  & Window.WINDOW_EVENT_CLOSE) != 0)
                    close = true;
                else if((msg.getMessageType() & Window.WINDOW_EVENT_MOUSEBUTTONS) != 0) {
                    if(msg.getCode() == 104) {
                        if(!button) {
                            rp.move(msg.getMouseX() - xOffset, msg.getMouseY() - yOffset);
                        }
                        button = true;
                    }
                    else if(msg.getCode() == 232){
                        button = false;
                        rp.draw(msg.getMouseX() - xOffset, msg.getMouseY() - yOffset);
                    }
                }
                else if((msg.getMessageType() & Window.WINDOW_EVENT_MOUSEMOVE) != 0) {
                    if(button) {
                        rp.draw(msg.getMouseX() - xOffset, msg.getMouseY() - yOffset);
                    }
                }
                
                msg.reply();
            }
        }
        
        myWin.close();
    }
    
}

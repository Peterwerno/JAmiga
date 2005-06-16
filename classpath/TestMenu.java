/*
 * TestMenu.java
 *
 * Created on 4. MŠrz 2005, 21:52
 */

import org.jamiga.intuition.*;
import org.jamiga.msg.*;

/**
 *
 * @author  peter
 */
public class TestMenu {
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        Window myWin = new Window("Window with Menu",30, 30, 400, 300, Screen.workbenchScreen,Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_DEPTHGADGET | Window.WINDOW_FLAG_DRAGBAR | Window.WINDOW_FLAG_SIZEBBOTTOM | Window.WINDOW_FLAG_SIZEGADGET | Window.WINDOW_FLAG_ACTIVATE, Window.WINDOW_EVENT_CLOSE | Window.WINDOW_EVENT_MENUPICK);
        
        Menu myMenu = new Menu();
        MenuItem fileMenu = new MenuItem("File", "F", 0, 0);
        MenuItem fileOpenMenu = new MenuItem("Open", "O", 0, 1);
        MenuItem fileQuitMenu = new MenuItem("Quit", "Q", 0, 0);
        fileMenu.addMenuItem(fileOpenMenu);
        fileMenu.addMenuItem(fileQuitMenu);
        myMenu.addMenuItem(fileMenu);
        
        myWin.setMenu(myMenu);
        
        myWin.open();
        
        MessagePort port = myWin.getMessagePort();
        boolean stop = false;
        while(!stop) {
            port.waitPort();
            IntuiMessage msg = (IntuiMessage)port.getMsg();
            
            if((msg.getMessageType() & Window.WINDOW_EVENT_CLOSE) != 0) {
                stop = true;
            }
            if((msg.getMessageType() & Window.WINDOW_EVENT_MENUPICK) != 0) {
                System.out.println("Menu pick, code: " + msg.getCode());
            }
        }
        
        myWin.close();
    }
    
}

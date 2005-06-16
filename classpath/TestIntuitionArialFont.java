/*
 * TestIntuitionArialFont.java
 *
 * Created on 7. Mai 2005, 17:05
 */

import org.jamiga.intuition.*;

/**
 *
 * @author  peter
 */
public class TestIntuitionArialFont {
    
    /** Creates a new instance of TestIntuitionArialFont */
    public TestIntuitionArialFont() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        System.out.println("Opening Window first");
        
        Window win = new Window("Testing Fonts", 10, 10, 500, 400, Screen.workbenchScreen, Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_GIMMEZEROZERO, Window.WINDOW_EVENT_CLOSE);
        win.open();
        
        RastPort rp = win.getRastPort();
        
        Font arialFont = Font.createFont("Arial Latin2.font", 15, 0, 34);
        
        rp.setFont(arialFont);
        
        for(int i=0; i<100; i++) {
            int x = (int)(Math.random() * 500.0);
            int y = (int)(Math.random() * 400.0);
            rp.setColor((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255.0));
            
            rp.drawString("Hello World", x, y);
        }
        
        System.out.println("Waiting for close button to be clicked!");
        try {
            win.getMessagePort().waitPort();
        }
        catch (Exception e) {}
        
        win.close();
        arialFont.close();
    }
    
}

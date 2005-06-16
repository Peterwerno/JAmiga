/*
 * TestIntuitionFonts.java
 *
 * Created on 29. April 2005, 20:22
 */

import org.jamiga.intuition.*;

/**
 *
 * @author  peter
 */
public class TestIntuitionFonts {
    
    /** Creates a new instance of TestIntuitionFonts */
    public TestIntuitionFonts() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        Font[] allFonts = Font.getAvailableFonts();
        
        System.out.println("Number of fonts: " + allFonts.length);
        for(int i=0; i<allFonts.length; i++) {
            System.out.println("font " + i + ", name: " + allFonts[i].getName() + ", size: " + allFonts[i].getHeight() + ", style: " + allFonts[i].getStyle() + ", flags: " + allFonts[i].getFlags() + ", type: " + allFonts[i].getType());
        }
        
        if(args.length > 0) return;
        
        Window win = new Window("Testing Fonts", 10, 10, 500, 400, Screen.workbenchScreen, Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_GIMMEZEROZERO, Window.WINDOW_EVENT_CLOSE);
        win.open();
        
        RastPort rp = win.getRastPort();
        
        for(int i=0; i<1000; i++) {
            int fontID = (int)(Math.random() * (double)allFonts.length);
            int x = (int)(Math.random() * 500.0);
            int y = (int)(Math.random() * 400.0);
            rp.setColor((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255.0));
            
            try {
                allFonts[fontID].open();
                rp.setFont(allFonts[fontID]);
                allFonts[fontID].close();
            }
            catch (Exception e) {}
            rp.drawString("Hello World", x, y);
        }
        
        System.out.println("Waiting for close button to be clicked!");
        try {
            win.getMessagePort().waitPort();
        }
        catch (Exception e) {}
        
        win.close();
        for(int i=0; i<allFonts.length; allFonts[i++].close());
    }
    
}

/*
 * TestScreen.java
 *
 * Created on 27. Februar 2005, 15:54
 */

import org.jamiga.intuition.*;

/**
 *
 * @author  peter
 */
public class TestScreen {
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        System.out.println("Opening new screen");
        Screen myScreen = new Screen("test Screen", 0, 0, 640, 400, 4, Screen.SCREENTYPE_PUBLIC, null, false);
        if(myScreen != null) {
            System.out.println("Getting the screen's rastport");
            RastPort rp = myScreen.getRastPort();
            System.out.println("Getting the viewport");
            ViewPort vp = myScreen.getViewPort();
            if((rp != null) && (vp != null)) {
                System.out.println("drawing a few hundred lines");
                for(int i=0; i<1000; i++) {
                    int x1 = (int)(Math.random() * 640.0);
                    int y1 = (int)(Math.random() * 400.0);
                    int x2 = (int)(Math.random() * 640.0);
                    int y2 = (int)(Math.random() * 400.0);
                    
                    Pen pen = vp.getPen((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255));
                    
                    rp.setColor(pen);
                    rp.line(x1, y1, x2, y2);
                }
            }
            myScreen.close();
        }
    }
}

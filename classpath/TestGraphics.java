/*
 * TestGraphics.java
 *
 * Created on 15. MŠrz 2005, 22:12
 */

import java.awt.*;
import java.awt.event.*;

/**
 *
 * @author  peter
 */
public class TestGraphics {
    
    /** Creates a new instance of TestGraphics */
    public TestGraphics() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        Frame myFrame = new Frame("Graphics test");
        myFrame.setBounds(10, 10, 500, 400);
        myFrame.show();
        Graphics g = myFrame.getGraphics();
        
        myFrame.addWindowListener(new java.awt.event.WindowAdapter() {
            public void windowClosing(WindowEvent event) {
                System.exit(1);
            }
        });
        
        lap(null);
        System.out.println("Now drawing 100 lines!");
        for(int i=0; i<100; i++) {
            int x1 = (int)(Math.random() * 500.0);
            int y1 = (int)(Math.random() * 400.0);
            int x2 = (int)(Math.random() * 500.0);
            int y2 = (int)(Math.random() * 400.0);
            Color col = new Color((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255.0));
            
            g.setColor(col);
            g.drawLine(x1, y1, x2, y2);
        }
        System.gc();
        
        lap("lines");
        System.out.println("Now drawing 100 texts");
        for(int i=0; i<100; i++) {
            int x1 = (int)(Math.random() * 400.0);
            int y1 = (int)(Math.random() * 400.0);
            Color col = new Color((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255.0));
            
            g.setColor(col);
            g.drawString("Hello World", x1, y1);
        }
        
        System.gc();
        
        lap("texts");
        System.out.println("Now drawing 100 boxes");
        for(int i=0; i<100; i++) {
            int x1 = (int)(Math.random() * 500.0);
            int y1 = (int)(Math.random() * 400.0);
            int x2 = (int)(Math.random() * 500.0);
            int y2 = (int)(Math.random() * 400.0);
            Color col = new Color((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255.0));
            
            g.setColor(col);
            g.fillRect(x1, y1, x2, y2);
        }
        
        lap("boxes");
        System.out.println("Now drawing 100 arcs");
        for(int i=0; i<100; i++) {
            int x = (int)(Math.random() * 500.0);
            int y = (int)(Math.random() * 400.0);
            int width = (int)(Math.random() * 250.0);
            int height = (int)(Math.random() * 200.0);
            int sa = (int)(Math.random() * 360.0);
            int aa = (int)(Math.random() * 360.0);
            
            Color col = new Color((int)(Math.random() * 255.0), (int)(Math.random() * 255.0), (int)(Math.random() * 255.0));
            
            g.setColor(col);
            g.drawArc(x, y, width, height, sa, aa);
        }
        
        lap("arcs");
        // Waiting a few seconds
        try { Thread.sleep(5000); } catch (Exception e) {}
        
        System.gc();
        System.exit(0);
    }
    
    private static long lapStart;

    /** Prints how long the previous step took (in ms) */
    private static void lap(String step) {
        long now = System.currentTimeMillis();
        if (step != null) System.out.println("Time for " + step + ": " + (now - lapStart) + " ms");
        lapStart = now;
    }
}

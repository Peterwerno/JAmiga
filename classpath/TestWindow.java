/*
 * TestWindow.java
 *
 * Created on 20. Februar 2005, 21:05
 */

import org.jamiga.intuition.Window;
import org.jamiga.intuition.Screen;
import org.jamiga.intuition.RastPort;
import org.jamiga.intuition.Pen;
import org.jamiga.intuition.IntuiMessage;
import org.jamiga.msg.*;
/**
 *
 * @author  peter
 */
public class TestWindow {
    public static final int LINE_COUNT = 20;
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        System.out.println("Now creating new Window object");
        Window myWin = new Window("Hello World", 10, 10, 500, 300, Screen.workbenchScreen, Window.WINDOW_FLAG_ACTIVATE | Window.WINDOW_FLAG_CLOSEGADGET | Window.WINDOW_FLAG_DEPTHGADGET | Window.WINDOW_FLAG_DRAGBAR | Window.WINDOW_FLAG_GIMMEZEROZERO | Window.WINDOW_FLAG_SIZEBBOTTOM | Window.WINDOW_FLAG_SIZEGADGET, Window.WINDOW_EVENT_CLOSE | Window.WINDOW_EVENT_NEWSIZE | Window.WINDOW_EVENT_REFRESH);
        System.out.println("now opening the window");
        myWin.open();
        System.out.println("Now obtaining rastport");
        RastPort rp = myWin.getRastPort();
        System.out.println("Getting message port");
        MessagePort port = myWin.getMessagePort();
        if((rp != null) && (port != null)) {
            System.out.println("Now drawing lines, until close button is pressed");
            IntuiMessage msg = null;
            boolean stop = false;
            
            int maxX = myWin.getWidth() - myWin.getLeftBorderWidth() - myWin.getRightBorderWidth();
            int maxY = myWin.getHeight() - myWin.getTopBorderWidth() - myWin.getBottomBorderWidth();
            
            Pen white = myWin.getViewPort().getPen(255, 255, 255);
            Pen linecolor = myWin.getViewPort().getPen(255, 0, 0);
            
            int[] x1s = new int[LINE_COUNT];
            int[] y1s = new int[LINE_COUNT];
            int[] x2s = new int[LINE_COUNT];
            int[] y2s = new int[LINE_COUNT];
            int pos = 0;
            
            int dx1 = 0;
            while(dx1==0) dx1 = (int)(Math.random() * 20.0 - 10.0);
            int dy1 = 0;
            while(dy1==0) dy1 = (int)(Math.random() * 20.0 - 10.0);
            int dx2 = 0;
            while(dx2==0) dx2 = (int)(Math.random() * 20.0 - 10.0);
            int dy2 = 0;
            while(dy2==0) dy2 = (int)(Math.random() * 20.0 - 10.0);
            
            x1s[0] = (int)(Math.random() * (double)maxX);
            y1s[0] = (int)(Math.random() * (double)maxY);
            x2s[0] = (int)(Math.random() * (double)maxX);
            y2s[0] = (int)(Math.random() * (double)maxY);
            
            rp.setColor(white);
            rp.rectFill(0, 0, maxX, maxY);
            rp.setColor(linecolor);
            
            while(!stop) {
                Thread.sleep(50);
                msg = (IntuiMessage)port.getMsg();
                if(msg != null) {
                    System.out.println("A message has arrived, length: " + msg.getContent().length);
                    if((msg.getMessageType() & Window.WINDOW_EVENT_CLOSE) != 0) {
                        stop = true;
                    }
                    if((msg.getMessageType() & Window.WINDOW_EVENT_REFRESH) != 0) myWin.beginRefresh();
                    if(((msg.getMessageType() & Window.WINDOW_EVENT_NEWSIZE) != 0) ||
                       ((msg.getMessageType() & Window.WINDOW_EVENT_REFRESH) != 0)) {
                        myWin.updateCoordinates();
                        
                        maxX = myWin.getWidth() - myWin.getLeftBorderWidth() - myWin.getRightBorderWidth();
                        maxY = myWin.getHeight() - myWin.getTopBorderWidth() - myWin.getBottomBorderWidth();
                        
                        rp.setColor(white);
                        rp.rectFill(0, 0, maxX, maxY);
                        rp.setColor(linecolor);
                        
                        for(int i=0; i<LINE_COUNT; i++)
                            rp.line(x1s[i], y1s[i], x2s[i], y2s[i]);
                    }
                    if((msg.getMessageType() & Window.WINDOW_EVENT_REFRESH) != 0) myWin.endRefresh();
                }
                
                if((msg==null) || ((msg.getMessageType() & Window.WINDOW_EVENT_INTUITICKS) != 0)) {
                    rp.setColor(white);
                    rp.line(x1s[(pos+1)%LINE_COUNT], y1s[(pos+1)%LINE_COUNT], x2s[(pos+1)%LINE_COUNT], y2s[(pos+1)%LINE_COUNT]);
                    rp.setColor(linecolor);
                    
                    x1s[(pos+1)%LINE_COUNT] = x1s[pos] + dx1;
                    y1s[(pos+1)%LINE_COUNT] = y1s[pos] + dy1;
                    x2s[(pos+1)%LINE_COUNT] = x2s[pos] + dx2;
                    y2s[(pos+1)%LINE_COUNT] = y2s[pos] + dy2;
                    
                    if(x1s[(pos+1)%LINE_COUNT] < 0) {
                        x1s[(pos+1)%LINE_COUNT] = 0;
                        dx1 = -dx1;
                    }
                    if(x1s[(pos+1)%LINE_COUNT] > maxX) {
                        x1s[(pos+1)%LINE_COUNT] = maxX;
                        dx1 = -dx1;
                    }
                    if(y1s[(pos+1)%LINE_COUNT] < 0) {
                        y1s[(pos+1)%LINE_COUNT] = 0;
                        dy1 = -dy1;
                    }
                    if(y1s[(pos+1)%LINE_COUNT] > maxY) {
                        y1s[(pos+1)%LINE_COUNT] = maxY;
                        dy1 = -dy1;
                    }
                    
                    if(x2s[(pos+1)%LINE_COUNT] < 0) {
                        x2s[(pos+1)%LINE_COUNT] = 0;
                        dx2 = -dx2;
                    }
                    if(x2s[(pos+1)%LINE_COUNT] > maxX) {
                        x2s[(pos+1)%LINE_COUNT] = maxX;
                        dx2 = -dx2;
                    }
                    if(y2s[(pos+1)%LINE_COUNT] < 0) {
                        y2s[(pos+1)%LINE_COUNT] = 0;
                        dy2 = -dy2;
                    }
                    if(y2s[(pos+1)%LINE_COUNT] > maxY) {
                        y2s[(pos+1)%LINE_COUNT] = maxY;
                        dy2 = -dy2;
                    }
                    
                    rp.line(x1s[(pos+1)%LINE_COUNT], y1s[(pos+1)%LINE_COUNT], x2s[(pos+1)%LINE_COUNT], y2s[(pos+1)%LINE_COUNT]);
                    
                    pos++;
                    if(pos >= LINE_COUNT) pos = 0;
                }
                if(msg != null)msg.reply();
                System.gc();
            }
        }
        System.out.println("now hiding the window again");
        myWin.close();
        System.out.println("done");
    }
}

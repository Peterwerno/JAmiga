/*
 * TestAWTMenu.java
 *
 * Created on 26. MŠrz 2005, 17:35
 */

import java.awt.*;
import java.awt.event.*;

/**
 *
 * @author  peter
 */
public class TestAWTMenu implements ActionListener {
    static Frame myFrame;
    
    static class OpenMenuPick implements ActionListener {
        static int count = 0;
        public synchronized void actionPerformed(ActionEvent evt) {
            count++;
            Frame newFrame = new Frame("Window " + count);
            newFrame.setBounds(10*count, 10*count, 500, 400);
            newFrame.show();
	}
    }
    
    /** Creates a new instance of TestAWTMenu */
    public TestAWTMenu() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) throws Exception {
        myFrame = new Frame("AWT Menu Test");
        myFrame.setBounds(10, 10, 500, 400);
        myFrame.show();
        
        MenuBar mb = new MenuBar();
        Menu fileMenu = new Menu("File");
        MenuItem openMenu = new MenuItem("Open");
        MenuItem quitMenu = new MenuItem("Quit");
        openMenu.addActionListener(new OpenMenuPick());
        quitMenu.addActionListener(new TestAWTMenu());
        fileMenu.add(openMenu);
        fileMenu.add(quitMenu);
        mb.add(fileMenu);
        mb.add(new Menu("Test"));
        
        myFrame.setMenuBar(mb);
        
        System.out.println("Finished main task, please select 'File'->'Quit' from the menu");
    }
    
    public void actionPerformed(ActionEvent e) {
        System.out.println("<<<< MENU QUIT ACTION PERFORMED >>>>");
        myFrame.dispose();
        System.exit(0);
    }
    
}

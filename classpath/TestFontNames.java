/*
 * TestFontNames.java
 *
 * Created on 25. April 2005, 22:06
 */

import java.awt.*;

/**
 *
 * @author  peter
 */
public class TestFontNames {
    
    /** Creates a new instance of TestFontNames */
    public TestFontNames() {
    }
    
    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) {
        Toolkit tk = Toolkit.getDefaultToolkit();
        
        String[] fonts = tk.getFontList();
        for(int i=0; i<fonts.length; i++) {
            System.out.println("font " + i + " = " + fonts[i]);
        }
    }
}

/*
 * JAmigaTextFieldPeer.java
 *
 * Created on 15. Januar 2004, 17:31
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaTextFieldPeer extends JAmigaTextComponentPeer implements TextFieldPeer {
    
    /** Creates a new instance of JAmigaTextFieldPeer */
    public JAmigaTextFieldPeer(TextField target) {
        super(target);
    }
    
    public Dimension getMinimumSize(int columns) {
        System.out.println("In TextFieldPeer::getMinimumSize(" + columns + ")");
        return null;
    }
    
    public Dimension getPreferredSize(int columns) {
        System.out.println("In TextFieldPeer::getPreferredSize(" + columns + ")");
        return null;
    }
    
    /** DEPRECATED:  Replaced by getMinimumSize(int).
     *
     */
    public Dimension minimumSize(int cols) {
        System.out.println("In TextFieldPeer::minimumSize(" + cols + ")");
        return getMinimumSize(cols);
    }
    
    /** DEPRECATED:  Replaced by getPreferredSize(int).
     *
     */
    public Dimension preferredSize(int cols) {
        System.out.println("In TextFieldPeer::preferredSize(" + cols + ")");
        return getPreferredSize(cols);
    }
    
    public void setEchoChar(char echoChar) {
        System.out.println("In TextFieldPeer::setEchoChar(" + echoChar + ")");
    }
    
    /** DEPRECATED:  Replaced by setEchoChar(char echoChar).
     *
     */
    public void setEchoCharacter(char c) {
        System.out.println("In TextFieldPeer::setEchoCharacter(" + c + ")");
        setEchoChar(c);
    }
    
}

/*
 * JAmigaTextComponentPeer.java
 *
 * Created on 15. Januar 2004, 17:12
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaTextComponentPeer extends JAmigaComponentPeer implements TextComponentPeer {
    
    /** Creates a new instance of JAmigaTextComponentPeer */
    public JAmigaTextComponentPeer(TextComponent target) {
        super(target);
    }
    
    public long filterEvents(long mask) {
        System.out.println("In TextComponentPeer::filterEvents(" + mask + ")");
        return 0L;
    }
    
    public int getCaretPosition() {
        System.out.println("In TextComponentPeer::getCaretPosition()");
        return 0;
    }
    
    public Rectangle getCharacterBounds(int i) {
        System.out.println("In TextComponentPeer::getCharacterBounds(" + i + ")");
        return null;
    }
    
    public int getIndexAtPoint(int x, int y) {
        System.out.println("In TextComponentPeer::getIndexAtPoint(" + x + "," + y + ")");
        return 0;
    }
    
    public int getSelectionEnd() {
        System.out.println("In TextComponentPeer::getSelectionEnd()");
        return 0;
    }
    
    public int getSelectionStart() {
        System.out.println("In TextComponentPeer::getSelectionStart()");
        return 0;
    }
    
    public String getText() {
        System.out.println("In TextComponentPeer::getText()");
        return "";
    }
    
    public void select(int selStart, int selEnd) {
        System.out.println("In TextComponentPeer::select(" + selStart + "," + selEnd + ")");
    }
    
    public void setCaretPosition(int pos) {
        System.out.println("In TextComponentPeer::setCaretPosition(" + pos + ")");
    }
    
    public void setEditable(boolean editable) {
        System.out.println("In TextComponentPeer::setEditable(" + editable + ")");
    }
    
    public void setText(String l) {
        System.out.println("In TextComponentPeer::setText(\"" + l + "\")");
    }
}

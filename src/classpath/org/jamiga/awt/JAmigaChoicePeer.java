/*
 * JAmigaChoicePeer.java
 *
 * Created on 12. Januar 2004, 22:14
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaChoicePeer extends JAmigaComponentPeer implements ChoicePeer {
    
    /** Creates a new instance of JAmigaChoicePeer */
    public JAmigaChoicePeer(Choice target) {
        super(target);
    }
    
    public void add(String item, int index) {
        System.out.println("In JAmigaChoicePeer::add(\"" + item + "\"," + index + ")");
    }
    
    public void addItem(String item, int index) {
        System.out.println("In JAmigaChoicePeer::addItem(\"" + item + "\"," + index + ")");
    }
    
    public void remove(int index) {
        System.out.println("In JAmigaChoicePeer::remove(" + index + ")");
    }
    
    public void removeAll() {
        System.out.println("In JAmigaChoicePeer::removeAll()");
    }
    
    public void select(int index) {
        System.out.println("In JAmigaChoicePeer::select(" + index + ")");
    }
}

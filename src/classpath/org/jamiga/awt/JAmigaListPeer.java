/*
 * JAmigaListPeer.java
 *
 * Created on 12. Januar 2004, 22:31
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaListPeer extends JAmigaComponentPeer implements ListPeer {
    
    /** Creates a new instance of JAmigaListPeer */
    public JAmigaListPeer(List target) {
        super(target);
    }
    
    public void add(String item, int index) {
        System.out.println("In ListPeer::add(\"" + item + "\"," + index + ")");
    }
    
    /** DEPRECATED:  Replaced by add(String, int).
     *
     */
    public void addItem(String item, int index) {
        System.out.println("In ListPeer::addItem(\"" + item + "\"," + index + ")");
    }
    
    /** DEPRECATED:  Replaced by removeAll().
     *
     */
    public void clear() {
        System.out.println("In ListPeer::clear()");
        removeAll();
    }
    
    public void delItems(int start, int end) {
        System.out.println("In ListPeer::delItems(" + start + "," + end + ")");
    }
    
    public void deselect(int index) {
        System.out.println("In ListPeer::deselect(" + index + ")");
    }
    
    public Dimension getMinimumSize(int rows) {
        System.out.println("In ListPeer::getMinimumSize(" + rows + ")");
        return null;
    }
    
    public Dimension getPreferredSize(int rows) {
        System.out.println("In ListPeer::getPreferredSize(" + rows + ")");
        return null;
    }
    
    public int[] getSelectedIndexes() {
        System.out.println("In ListPeer::getSelectedIndexes()");
        return null;
    }
    
    public void makeVisible(int index) {
        System.out.println("In ListPeer::makeVisible(" + index + ")");
    }
    
    /** DEPRECATED:  Replaced by getMinimumSize(int).
     *
     */
    public Dimension minimumSize(int v) {
        System.out.println("In ListPeer::minimumSize(" + v + ")");
        return getMinimumSize(v);
    }
    
    /** DEPRECATED:  Replaced by getPreferredSize(int).
     *
     */
    public Dimension preferredSize(int v) {
        System.out.println("In ListPeer::preferredSize(" + v + ")");
        return getPreferredSize(v);
    }
    
    public void removeAll() {
        System.out.println("In ListPeer::removeAll()");
    }
    
    public void select(int index) {
        System.out.println("In ListPeer::select(" + index + ")");
    }
    
    public void setMultipleMode(boolean b) {
        System.out.println("In ListPeer::setMultipleMode(" + b + ")");
    }
    
    /** DEPRECATED:  Replaced by setMultipleMode(boolean).
     *
     */
    public void setMultipleSelections(boolean v) {
        System.out.println("In ListPeer::setMultipleSelections(" + v + ")");
        setMultipleMode(v);
    }
}

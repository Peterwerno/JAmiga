/*
 * JAmigaTextAreaPeer.java
 *
 * Created on 15. Januar 2004, 17:11
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaTextAreaPeer extends JAmigaTextComponentPeer implements TextAreaPeer {
    
    /** Creates a new instance of JAmigaTextAreaPeer */
    public JAmigaTextAreaPeer(TextArea target) {
        super(target);
    }
    
    public Dimension getMinimumSize(int rows, int columns) {
        System.out.println("In TextComponentPeer::getMinimumSize(" + rows + "," + columns + ")");
        return null;
    }
    
    public Dimension getPreferredSize(int rows, int columns) {
        System.out.println("In TextComponentPeer::getPreferredSize(" + rows + "," + columns + ")");
        return null;
    }
    
    public void insert(String text, int pos) {
        System.out.println("In TextComponentPeer::insert(\"" + text + "\"," + pos + ")");
    }
    
    /** DEPRECATED:  Replaced by insert(String, int).
     *
     */
    public void insertText(String txt, int pos) {
        System.out.println("In TextComponentPeer::insertText(\"" + txt + "\"," + pos + ")");
        insert(txt, pos);
    }
    
    /** DEPRECATED:  Replaced by getMinimumSize(int, int).
     *
     */
    public Dimension minimumSize(int rows, int cols) {
        System.out.println("In TextComponentPeer::minimumSize(" + rows + "," + cols + ")");
        return getMinimumSize(rows, cols);
    }
    
    /** DEPRECATED:  Replaced by getPreferredSize(int, int).
     *
     */
    public Dimension preferredSize(int rows, int cols) {
        System.out.println("In TextComponentPeer::preferredSize(" + rows + "," + cols + ")");
        return getPreferredSize(rows, cols);
    }
    
    public void replaceRange(String text, int start, int end) {
        System.out.println("In TextComponentPeer::replaceRange(\"" + text + "\"," + start + "," + end + ")");
    }
    
    /** DEPRECATED:  Replaced by ReplaceRange(String, int, int).
     *
     */
    public void replaceText(String txt, int start, int end) {
        System.out.println("In TextComponentPeer::replaceText(\"" + txt + "," + start + "," + end + ")");
        replaceRange(txt, start, end);
    }
}

/*
 * JAmigaComponentPeer.java
 *
 * Created on 12. Januar 2004, 21:09
 */

package org.jamiga.awt;

import java.awt.*;
import java.awt.peer.*;
import java.awt.im.*;
import java.awt.image.*;
import java.awt.event.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaComponentPeer implements ComponentPeer {
    public static Toolkit myJAmigaToolkit = new JAmigaToolkit();

    int x, y, width, height;
    int boopsi;
    Component target;
    
    /** Creates a new instance of JAmigaComponentPeer */
    public JAmigaComponentPeer(Component target) {
        this.target = target;
    }
    
    public boolean canDetermineObscurity() {
        System.out.println("In ComponentPeer::canDetermineObscurity()");
        return false;
    }
    
    public void createAndAdd(int winPtr) {
        System.out.println("in ComponentPeer:createAndAdd(" + winPtr + ")");
    }
    
    public int checkImage(Image img, int w, int h, ImageObserver o) {
        System.out.println("In ComponentPeer::checkImage(img,w,h,o)");
        return 0;
    }
    
    public void coalescePaintEvent(PaintEvent e) {
        System.out.println("In ComponentPeer::coalescePaintEvent(e)");
    }
    
    public void createBuffers(int numBuffers, BufferCapabilities caps) throws AWTException {
        System.out.println("In ComponentPeer::createBuffers(numBuffers,caps)");
    }
    
    public Image createImage(ImageProducer producer) {
        System.out.println("In ComponentPeer::createImage(producer)");
        return null;
    }
    
    public Image createImage(int width, int height) {
        System.out.println("In ComponentPeer::createImage(width,height)");
        return null;
    }
    
    public VolatileImage createVolatileImage(int width, int height) {
        System.out.println("In ComponentPeer::createVolativeImage(width,height)");
        return null;
    }
    
    public void destroyBuffers() {
        System.out.println("In ComponentPeer::destroyBuffers()");
    }
    
    /** DEPRECATED:  Replaced by setEnabled(boolean).
     *
     */
    public void disable() {
        System.out.println("In ComponentPeer::disable()");
    }
    
    public void dispose() {
        System.out.println("In ComponentPeer::dispose()");
    }
    
    /** DEPRECATED:  Replaced by setEnabled(boolean).
     *
     */
    public void enable() {
        System.out.println("In ComponentPeer::enable()");
    }
    
    public void flip(BufferCapabilities.FlipContents flipAction) {
        System.out.println("In ComponentPeer::flip(flipAction)");
    }
    
    public Image getBackBuffer() {
        System.out.println("In ComponentPeer::getBackBuffer()");
        return null;
    }
    
    public ColorModel getColorModel() {
        System.out.println("In ComponentPeer::getColorModel()");
        return null;
    }
    
    public FontMetrics getFontMetrics(Font font) {
        System.out.println("In ComponentPeer::getFontMetrics(font)");
        return null;
    }
    
    public Graphics getGraphics() {
        System.out.println("In ComponentPeer::getGraphics()");
        return null;
    }
    
    public GraphicsConfiguration getGraphicsConfiguration() {
        System.out.println("In ComponentPeer::getGraphicsConfiguration()");
        return null;
    }
    
    public Point getLocationOnScreen() {
        System.out.println("In ComponentPeer::getLocationOnScreen()");
        return null;
    }
    
    public Dimension getMinimumSize() {
        System.out.println("In ComponentPeer::getMinimumSize()");
        return null;
    }
    
    public Dimension getPreferredSize() {
        System.out.println("In ComponentPeer::getPreferredSize()");
        return null;
    }
    
    public Toolkit getToolkit() {
        System.out.println("In ComponentPeer::getToolkit()");
        return myJAmigaToolkit;
    }
    
    public void handleEvent(AWTEvent e) {
        System.out.println("In ComponentPeer::handleEvent(e)");
    }
    
    public boolean handlesWheelScrolling() {
        System.out.println("In ComponentPeer::handlesWheelScrolling()");
        return false;
    }
    
    /** DEPRECATED:  Replaced by setVisible(boolean).
     *
     */
    public void hide() {
        System.out.println("In ComponentPeer::hide()");
        setVisible(false);
    }
    
    public boolean isFocusable() {
        System.out.println("In ComponentPeer::isFocusable()");
        return false;
    }
    
    public boolean isObscured() {
        System.out.println("In ComponentPeer::isObscured()");
        return false;
    }
    
    /** DEPRECATED:  Replaced by getMinimumSize().
     *
     */
    public Dimension minimumSize() {
        System.out.println("In ComponentPeer::minimumSize()");
        return getMinimumSize();
    }
    
    public void paint(Graphics g) {
        System.out.println("In ComponentPeer::paint(g)");
    }
    
    /** DEPRECATED:  Replaced by getPreferredSize().
     *
     */
    public Dimension preferredSize() {
        System.out.println("In ComponentPeer::preferredSize()");
        return getPreferredSize();
    }
    
    public boolean prepareImage(Image img, int w, int h, ImageObserver o) {
        System.out.println("In ComponentPeer::prepareImage(img,w,h,o)");
        return false;
    }
    
    public void print(Graphics g) {
        System.out.println("In ComponentPeer::print(g)");
    }
    
    public void repaint(long tm, int x, int y, int width, int height) {
        System.out.println("In ComponentPeer::repaint(tm,x,y,width,height)");
    }
    
    public boolean requestFocus(Component lightweightChild, boolean temporary, boolean focusedWindowChangeAllowed, long time) {
        System.out.println("In ComponentPeer::requestFocus(lightweightChild,temporary,focusedWindowChangeAllowed,time)");
        return false;
    }
    
    /** DEPRECATED:  Replaced by setBounds(int, int, int, int).
     *
     */
    public void reshape(int x, int y, int width, int height) {
        System.out.println("In ComponentPeer::reshape(x,y,width,height)");
        setBounds(x,y,width,height);
    }
    
    public void setBackground(Color c) {
        System.out.println("In ComponentPeer::setBackGround(c)");
    }
    
    public void setBounds(int x, int y, int width, int height) {
        System.out.println("In ComponentPeer::setBounds(x,y,width,height)");
        this.x = x;
        this.y = y;
        this.width = width;
        this.height = height;
    }
    
    public void setEnabled(boolean b) {
        System.out.println("In ComponentPeer::setEnabled(b)");
    }
    
    public void setFont(Font f) {
        System.out.println("In ComponentPeer::setFont(f)");
    }
    
    public void setForeground(Color c) {
        System.out.println("In ComponentPeer::setForeground(c)");
    }
    
    public void setVisible(boolean b) {
        System.out.println("In ComponentPeer::setVisible(b)");
    }
    
    /** DEPRECATED:  Replaced by setVisible(boolean).
     *
     */
    public void show() {
        System.out.println("In ComponentPeer::show()");
        setVisible(true);
    }
    
    public void updateCursorImmediately() {
        System.out.println("In ComponentPeer::updateCursorImmediately()");
    }
    
    public void setEventMask(long mask) {
        System.out.println("In ComponentPeer::setEventMask(mask)");
    }
    
}

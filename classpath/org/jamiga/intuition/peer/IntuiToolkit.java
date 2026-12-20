/*
 * IntuiToolkit.java
 *
 * Created on 5. MŠrz 2005, 09:43
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.*;
import org.jamiga.msg.*;
import java.awt.*;
import java.awt.peer.*;

/**
 * IntuiToolkit.java - the Toolkit that returns Intuition objects
 *
 * @author  peter
 */
public class IntuiToolkit extends Toolkit {
    public static IntuiToolkit baseKit;
    public static EventQueue systemEventQueue = new EventQueue();
    
    /** Creates a new instance of Toolkit */
    public IntuiToolkit() {
        baseKit = this;
    }
    
    /**
     * Lets the workbench screen flash (the AmigaOS way to beep)
     */
    public void beep() {
        Screen.workbenchScreen.displayBeep();
    }
    
    public int checkImage(Image image, int width, int height, java.awt.image.ImageObserver observer) {
        return 0;   // COME BACK !!!!
    }
    
    protected ButtonPeer createButton(Button target) {
        return null;    // COME BACK !!!!
    }
    
    protected CanvasPeer createCanvas(Canvas target) {
        return null;    // COME BACK !!!!
    }
    
    protected CheckboxPeer createCheckbox(Checkbox target) {
        return null;    // COME BACK !!!!
    }
    
    protected CheckboxMenuItemPeer createCheckboxMenuItem(CheckboxMenuItem target) {
        return null;    // COME BACK !!!!
    }
    
    protected ChoicePeer createChoice(Choice target) {
        return null;    // COME BACK !!!!
    }
    
    protected DialogPeer createDialog(Dialog target) {
        return null;    // COME BACK !!!!
    }
    
    public java.awt.dnd.peer.DragSourceContextPeer createDragSourceContextPeer(java.awt.dnd.DragGestureEvent e) {
        return null;    // COME BACK !!!!
    }
    
    protected FileDialogPeer createFileDialog(FileDialog target) {
        return null;    // COME BACK !!!!
    }
    
    /**
     * Returns a new frame peer that creates an intuition frame (window)
     *
     * @param target (Frame)
     * @return the new peer (FramePeer)
     */
    protected FramePeer createFrame(Frame target) {
        return new IntuiFramePeer(target);
    }
    
    public Image createImage(String filename) {
        return null;    // COME BACK !!!!
    }
    
    public Image createImage(java.net.URL url) {
        return null;    // COME BACK !!!!
    }
    
    public Image createImage(java.awt.image.ImageProducer producer) {
        return null;    // COME BACK !!!!
    }
    
    public Image createImage(byte[] data, int offset, int len) {
        return null;    // COME BACK !!!!
    }
    
    protected LabelPeer createLabel(Label target) {
        return null;    // COME BACK !!!!
    }
    
    protected ListPeer createList(List target) {
        return null;    // COME BACK !!!!
    }
    
    /**
     * This method returns a new Menu Peer class which is the representation
     * for the "real life" menu.
     *
     * @param target (Menu) the AWT Menu Object
     * @return the menu peer (MenuPeer)
     */
    protected MenuPeer createMenu(java.awt.Menu target) {
        return new IntuiMenuPeer(target);
    }
    
    /**
     * This method returns a new MenuBar Peer which is the "container"
     * for a window's menu.
     *
     * @param target (MenuBar) the "real life" representation of the menubar.
     * @return the menu bar
     */
    protected MenuBarPeer createMenuBar(MenuBar target) {
        return new IntuiMenuBarPeer(target);
    }
    
    /**
     * This method returns a new MenuItem Peer which is the representation
     * of the Menu Item in AWT
     *
     * @param target (MenuItem)
     * @return the new menuitem peer (MenuItemPeer)
     */
    protected MenuItemPeer createMenuItem(java.awt.MenuItem target) {
        return new IntuiMenuItemPeer(target);
    }
    
    protected PanelPeer createPanel(Panel target) {
        return null;    // COME BACK !!!!
    }
    
    protected PopupMenuPeer createPopupMenu(PopupMenu target) {
        return null;    // COME BACK !!!!
    }
    
    protected ScrollPanePeer createScrollPane(ScrollPane target) {
        return null;    // COME BACK !!!!
    }
    
    protected ScrollbarPeer createScrollbar(Scrollbar target) {
        return null;    // COME BACK !!!!
    }
    
    protected TextAreaPeer createTextArea(TextArea target) {
        return null;    // COME BACK !!!!
    }
    
    protected TextFieldPeer createTextField(TextField target) {
        return null;    // COME BACK !!!!
    }
    
    /**
     * Returns a new window peer object for a window target
     *
     * @param target (Window)
     * @return the window peer (WindowPeer)
     */
    protected WindowPeer createWindow(java.awt.Window target) {
        return new IntuiWindowPeer(target);
    }
    
    public java.awt.image.ColorModel getColorModel() {
        return null;    // COME BACK !!!!
    }
    
    public String[] getFontList() {
        return null;    // COME BACK !!!!
    }
    
    public FontMetrics getFontMetrics(java.awt.Font name) {
        return null;    // COME BACK !!!!
    }
    
    protected FontPeer getFontPeer(String name, int style) {
        return null;    // COME BACK !!!!
    }
    
    public Image getImage(java.net.URL url) {
        return null;    // COME BACK !!!!
    }
    
    public Image getImage(String name) {
        return null;    // COME BACK !!!!
    }
    
    public PrintJob getPrintJob(Frame frame, String title, java.util.Properties props) {
        return null;    // COME BACK !!!!
    }
    
    public int getScreenResolution() {
        return 72;   // COME BACK !!!! (find out, what this *should* return
    }
    
    /**
     * Returns the dimensions of the workbench screen.
     * The general assumption is that all windows will be opened in the
     * workbench screen. That way, screens won't be really used by the 
     * Intuition Tookit.
     *
     * @return the dimensions of the workbench screen
     */
    public Dimension getScreenSize() {
        return new Dimension(Screen.workbenchScreen.getWidth(), Screen.workbenchScreen.getHeight());
    }
    
    public java.awt.datatransfer.Clipboard getSystemClipboard() {
        return null;    // COME BACK !!!!
    }
    
    /**
     * Returns the system event queue
     *
     * @return the system event queue (EventQueue)
     */
    protected EventQueue getSystemEventQueueImpl() {
/*        System.out.println("IntuiToolkit.getSystemEventQueueImpl");
        if(systemEventQueue == null) systemEventQueue = new EventQueue();
        System.out.println("System eventqueue generated!");*/
        return systemEventQueue;
    }
    
    public java.util.Map mapInputMethodHighlight(java.awt.im.InputMethodHighlight highlight) {
        return null;    // COME BACK !!!!
    }
    
    public boolean prepareImage(Image image, int width, int height, java.awt.image.ImageObserver observer) {
        return false;   // COME BACK !!!!
    }
    
    public void sync() {
        // COME BACK !!!!
    }
    
}

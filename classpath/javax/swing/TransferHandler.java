/*
 * TransferHandler.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.swing;

import java.awt.Toolkit;
import java.awt.datatransfer.Clipboard;
import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.awt.datatransfer.UnsupportedFlavorException;
import java.awt.event.ActionEvent;
import java.awt.event.InputEvent;
import java.awt.event.MouseEvent;
import java.io.IOException;
import java.io.Serializable;
import java.lang.reflect.Method;

/**
 * Moves data to and from a component of Swing: by drag and drop (see
 * de.jamiga.swing.Drops for what is dropped) and through the clipboard. This
 * one does it with a property of the component, others are subclasses.
 */
public class TransferHandler implements Serializable {
    private static final long serialVersionUID = -967749805571669910L;

    public static final int NONE = 0;
    public static final int COPY = 1;
    public static final int MOVE = 2;
    public static final int COPY_OR_MOVE = COPY | MOVE;

    private String propertyName;

    public TransferHandler(String property) {
        propertyName = property;
    }

    protected TransferHandler() {
    }

    /* ----- the property ----- */

    private static Method method(JComponent c, String name, Class[] types) {
        try {
            return c.getClass().getMethod(name, types);
        }
        catch(NoSuchMethodException e) {
            return null;
        }
    }

    /** null: there is no such property */
    private Method getter(JComponent c) {
        if(propertyName == null || propertyName.length() == 0) return null;
        String name = Character.toUpperCase(propertyName.charAt(0)) + propertyName.substring(1);
        Method m = method(c, "get" + name, new Class[0]);
        if(m == null) {
            m = method(c, "is" + name, new Class[0]);
            if(m != null && m.getReturnType() != Boolean.TYPE) m = null;
        }
        return m == null || m.getReturnType() == Void.TYPE ? null : m;
    }

    private Method setter(JComponent c) {
        Method m = getter(c);
        return m == null ? null : method(c, "set" + m.getName().substring(m.getName().startsWith("is") ? 2 : 3),
                                         new Class[] { m.getReturnType() });
    }

    private static DataFlavor flavor(Class type, DataFlavor[] flavors) {
        for(int i = 0; i < flavors.length; i++)
            if(flavors[i].isMimeTypeEqual(DataFlavor.javaJVMLocalObjectMimeType) &&
               type.isAssignableFrom(flavors[i].getRepresentationClass())) return flavors[i];
        return null;
    }

    static class PropertyTransferable implements Transferable {
        private final Method getter;
        private final JComponent component;

        PropertyTransferable(Method getter, JComponent component) {
            this.getter = getter;
            this.component = component;
        }

        public DataFlavor[] getTransferDataFlavors() {
            try {
                return new DataFlavor[] { new DataFlavor(DataFlavor.javaJVMLocalObjectMimeType + "; class=\"" +
                                                         getter.getReturnType().getName() + "\"", null,
                                                         getter.getDeclaringClass().getClassLoader()) };
            }
            catch(ClassNotFoundException e) {
                return new DataFlavor[0];
            }
        }

        public boolean isDataFlavorSupported(DataFlavor f) {
            return flavor(getter.getReturnType(), new DataFlavor[] { f }) != null;
        }

        public Object getTransferData(DataFlavor f) throws UnsupportedFlavorException, IOException {
            if(!isDataFlavorSupported(f)) throw new UnsupportedFlavorException(f);
            try {
                return getter.invoke(component, null);
            }
            catch(Exception e) {
                throw new IOException("Property read failed: " + getter.getName());
            }
        }
    }

    public boolean importData(JComponent comp, Transferable t) {
        Method m = setter(comp);
        if(m == null) return false;
        DataFlavor f = flavor(m.getParameterTypes()[0], t.getTransferDataFlavors());
        if(f == null) return false;
        try {
            m.invoke(comp, new Object[] { t.getTransferData(f) });
            return true;
        }
        catch(Exception e) {
            return false;
        }
    }

    public boolean canImport(JComponent comp, DataFlavor[] transferFlavors) {
        Method m = setter(comp);
        return m != null && flavor(m.getParameterTypes()[0], transferFlavors) != null;
    }

    public int getSourceActions(JComponent c) {
        return getter(c) != null ? COPY : NONE;
    }

    protected Transferable createTransferable(JComponent c) {
        Method m = getter(c);
        return m == null ? null : new PropertyTransferable(m, c);
    }

    public Icon getVisualRepresentation(Transferable t) {
        return null;
    }

    protected void exportDone(JComponent source, Transferable data, int action) {
    }

    /* ----- drag and drop, and the clipboard ----- */

    public void exportAsDrag(JComponent comp, InputEvent e, int action) {
        int possible = getSourceActions(comp);
        if(e instanceof MouseEvent && (action == COPY || action == MOVE || action == 0x40000000) && (possible & action) != 0)
            Drag.start(comp, (MouseEvent)e, possible, action);
        else exportDone(comp, null, NONE);
    }

    /** One drag from a component of Swing */
    private static class Drag extends java.awt.dnd.DragGestureRecognizer
                              implements java.awt.dnd.DragGestureListener, java.awt.dnd.DragSourceListener {
        private TransferHandler handler;
        private Transferable data;
        private boolean scrolls;

        private Drag(JComponent c, int actions) {
            super(java.awt.dnd.DragSource.getDefaultDragSource(), c, actions);
        }

        static void start(JComponent c, MouseEvent e, int possible, int action) {
            Drag d = new Drag(c, possible);
            d.handler = c.getTransferHandler();
            try {
                d.addDragGestureListener(d);
            }
            catch(java.util.TooManyListenersException x) {}     // the first one
            d.appendEvent(e);
            d.fireDragGestureRecognized(action, e.getPoint());
        }

        protected void registerListeners() {}

        protected void unregisterListeners() {}

        public void dragGestureRecognized(java.awt.dnd.DragGestureEvent e) {
            JComponent c = (JComponent)getComponent();
            data = handler.createTransferable(c);
            if(data != null) {
                scrolls = c.getAutoscrolls();
                c.setAutoscrolls(false);
                try {
                    e.startDrag(null, data, this);
                    return;
                }
                catch(RuntimeException x) {
                    c.setAutoscrolls(scrolls);
                }
            }
            handler.exportDone(c, data, NONE);
        }

        public void dragDropEnd(java.awt.dnd.DragSourceDropEvent e) {
            JComponent c = (JComponent)getComponent();
            c.setAutoscrolls(scrolls);
            handler.exportDone(c, data, e.getDropSuccess() ? e.getDropAction() : NONE);
        }

        public void dragEnter(java.awt.dnd.DragSourceDragEvent e) {}

        public void dragOver(java.awt.dnd.DragSourceDragEvent e) {}

        public void dragExit(java.awt.dnd.DragSourceEvent e) {}

        public void dropActionChanged(java.awt.dnd.DragSourceDragEvent e) {}
    }

    public void exportToClipboard(JComponent comp, Clipboard clip, int action) throws IllegalStateException {
        if((action == COPY || action == MOVE) && (getSourceActions(comp) & action) != 0) {
            Transferable t = createTransferable(comp);
            if(t != null) {
                try {
                    clip.setContents(t, null);
                }
                catch(IllegalStateException e) {
                    exportDone(comp, t, NONE);
                    throw e;
                }
                exportDone(comp, t, action);
                return;
            }
        }
        exportDone(comp, null, NONE);
    }

    private static final Action cutAction = new TransferAction("cut"), copyAction = new TransferAction("copy"),
                                pasteAction = new TransferAction("paste");

    public static Action getCutAction() {
        return cutAction;
    }

    public static Action getCopyAction() {
        return copyAction;
    }

    public static Action getPasteAction() {
        return pasteAction;
    }

    static class TransferAction extends AbstractAction {
        TransferAction(String name) {
            super(name);
        }

        public void actionPerformed(ActionEvent e) {
            if(!(e.getSource() instanceof JComponent)) return;
            JComponent c = (JComponent)e.getSource();
            TransferHandler h = c.getTransferHandler();
            boolean ok = h != null;
            try {
                Clipboard clipboard = c.getToolkit().getSystemClipboard();
                String name = (String)getValue(Action.NAME);
                if(!ok) {}
                else if(name.equals("cut")) h.exportToClipboard(c, clipboard, MOVE);
                else if(name.equals("copy")) h.exportToClipboard(c, clipboard, COPY);
                else {
                    Transferable t = clipboard.getContents(null);
                    if(t != null) h.importData(c, t);
                }
            }
            catch(IllegalStateException x) {
                ok = false;             // somebody else uses the clipboard
            }
            catch(SecurityException x) {
                ok = false;
            }
            if(!ok) Toolkit.getDefaultToolkit().beep();
        }
    }
}

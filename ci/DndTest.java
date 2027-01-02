/*
 * DndTest.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.dnd.*;
import java.awt.event.*;
import java.io.*;
import java.util.*;
import javax.swing.*;
import javax.swing.tree.DefaultMutableTreeNode;

/**
 * Tests drag and drop. All it prints must be the same as with the JDK, see
 * ci/dnd-test.sh and ci/gui-test.sh:
 *
 *   java DndTest flavors             the classes without a mouse
 *   java DndTest mouse [MouseRun]    drags with the mouse, on the Amiga by
 *                                    tools/MouseRun.c, else with java.awt.Robot
 */
public class DndTest {
    static String last = "";

    /** The same event many times counts once */
    static synchronized void log(String s) {
        if(!s.equals(last)) System.out.println(s);
        last = s;
    }

    static String act(int a) {
        return a == 0 ? "none" : a == 1 ? "copy" : a == 2 ? "move" : a == 3 ? "copy+move" : a == 0x40000000 ? "link" :
               a == 0x40000003 ? "all" : Integer.toHexString(a);
    }

    /* ----- without a mouse ----- */

    static void flavor(String name, DataFlavor f) {
        String mime = f.getMimeType();
        int i = mime.indexOf(';');
        System.out.println(name + ": " + mime.substring(0, i) + " " + f.getRepresentationClass().getName() + " " + f.getHumanPresentableName() +
            " charset=" + f.getParameter("charset") + " " + f + " text=" + f.isFlavorTextType() + " files=" + f.isFlavorJavaFileListType() +
            " object=" + f.isFlavorSerializedObjectType() + " " + f.isMimeTypeSerializedObject() + " " + f.isRepresentationClassInputStream() +
            f.isRepresentationClassSerializable() + f.isRepresentationClassReader() + f.isRepresentationClassCharBuffer());
    }

    static void bad(String mime) {
        try {
            System.out.println(mime + ": " + new DataFlavor(mime).getMimeType());
        }
        catch(Exception e) {
            System.out.println(mime + ": " + e.getClass().getName());
        }
    }

    static String read(Reader r) throws IOException {
        StringBuffer b = new StringBuffer();
        for(int c; (c = r.read()) >= 0; ) b.append((char)c);
        return b.toString();
    }

    public static class Value implements Serializable {
        public int n;
    }

    static void flavors() throws Exception {
        DataFlavor[] all = {
            DataFlavor.stringFlavor, DataFlavor.imageFlavor, DataFlavor.plainTextFlavor, DataFlavor.javaFileListFlavor,
            new DataFlavor("text/plain; charset=utf-8; class=java.io.InputStream", "a"),
            new DataFlavor("text/plain; charset=UTF-8; class=java.io.InputStream", "b"),
            new DataFlavor("text/plain; charset=\"iso-8859-1\"; class=java.io.InputStream"),
            new DataFlavor("TEXT/Plain;class=java.lang.String", null),
            new DataFlavor("text/plain;class=java.lang.String;charset=unicode", null),
            new DataFlavor("text/plain;class=java.io.Reader", "Reader"),
            new DataFlavor("text/html;class=java.lang.String", null),
            new DataFlavor("text/html;charset=utf-8;class=\"[B\"", null),
            new DataFlavor("application/x-java-serialized-object; class=java.lang.String", null),
            new DataFlavor("application/x-java-jvm-local-objectref; class=java.lang.String", null),
            new DataFlavor("application/x-java-jvm-local-objectref; class=java.util.List", null),
            new DataFlavor(java.util.List.class, null),
            new DataFlavor("image/gif", "GIF"),
            new DataFlavor("image/gif; humanPresentableName=Bild; x=1"),
            new DataFlavor("image/*; class=java.io.InputStream", null),
        };
        for(int i = 0; i < all.length; i++) flavor(i + "", all[i]);
        for(int i = 0; i < all.length; i++) {
            StringBuffer b = new StringBuffer(i + " equals");
            for(int j = 0; j < all.length; j++) {
                if(all[i].equals(all[j])) b.append(' ').append(j);
                if(all[i].equals(all[j]) && all[i].hashCode() != all[j].hashCode()) b.append("(another hash code)");
            }
            System.out.println(b);
        }
        System.out.println(all[4].isMimeTypeEqual("text/plain; x=y") + " " + all[4].isMimeTypeEqual("text/html") + " " +
                           all[16].isMimeTypeEqual("image/*") + " " + all[4].isMimeTypeEqual(all[5]) + " " + all[4].isMimeTypeEqual("nonsense"));
        bad("nonsense");
        bad("text/");
        bad("text/plain; charset=");
        bad("text/plain; class=no.such.Class");
        bad("application/x-java-serialized-object");
        System.out.println(DataFlavor.selectBestTextFlavor(new DataFlavor[] { all[1], all[6], all[9], all[16] }).getHumanPresentableName());
        System.out.println(DataFlavor.selectBestTextFlavor(new DataFlavor[] { all[1], all[16] }) + " " + DataFlavor.selectBestTextFlavor(null));

        StringSelection s = new StringSelection("Gr\u00fc\u00dfe");
        System.out.println(s.getTransferDataFlavors().length + " " + s.isDataFlavorSupported(DataFlavor.stringFlavor) +
                           s.isDataFlavorSupported(DataFlavor.plainTextFlavor) + s.isDataFlavorSupported(DataFlavor.imageFlavor));
        System.out.println((int)((String)s.getTransferData(DataFlavor.stringFlavor)).charAt(2) + " " +
                           (int)read(DataFlavor.plainTextFlavor.getReaderForText(s)).charAt(2));
        try {
            s.getTransferData(DataFlavor.imageFlavor);
        }
        catch(UnsupportedFlavorException e) {
            System.out.println(e.getMessage());
        }
        final byte[] utf = "\u20ac 5".getBytes("UTF-8");
        Transferable t = new Transferable() {
            public DataFlavor[] getTransferDataFlavors() { return null; }
            public boolean isDataFlavorSupported(DataFlavor f) { return true; }
            public Object getTransferData(DataFlavor f) { return new ByteArrayInputStream(utf); }
        };
        System.out.println((int)read(all[4].getReaderForText(t)).charAt(0));

        // Serialized and back
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        ObjectOutputStream oo = new ObjectOutputStream(out);
        for(int i = 0; i < all.length; i++) oo.writeObject(all[i]);
        oo.close();
        ObjectInputStream oi = new ObjectInputStream(new ByteArrayInputStream(out.toByteArray()));
        boolean same = true;
        for(int i = 0; i < all.length; i++) {
            DataFlavor f = (DataFlavor)oi.readObject();
            same &= f.equals(all[i]) && f.getHumanPresentableName().equals(all[i].getHumanPresentableName());
        }
        System.out.println("serialized: " + same + " " + ((DataFlavor)all[3].clone()).equals(all[3]));

        SystemFlavorMap m = (SystemFlavorMap)SystemFlavorMap.getDefaultFlavorMap();
        DataFlavor own = new DataFlavor("application/x-jamiga-test; class=java.lang.String", null);
        m.addUnencodedNativeForFlavor(own, "JAMIGA");
        m.addFlavorForUnencodedNative("JAMIGA", own);
        System.out.println(m.getNativesForFlavor(own) + " " + m.getFlavorsForNative("JAMIGA").contains(own) + " " +
                           m.getNativesForFlavors(new DataFlavor[] { own }).get(own) + " " + SystemFlavorMap.isJavaMIMEType("JAMIGA") + " " +
                           SystemFlavorMap.encodeJavaMIMEType("a/b") + " " + SystemFlavorMap.decodeJavaMIMEType("JAVA_DATAFLAVOR:a/b"));

        // TransferHandler for a property
        JLabel a = new JLabel("eins"), b = new JLabel("zwei");
        Handler h = new Handler("text"), none = new Handler("nothing"), bool = new Handler("enabled"), read = new Handler("width");
        System.out.println(h.getSourceActions(a) + " " + none.getSourceActions(a) + " " + bool.getSourceActions(a) + " " + read.getSourceActions(a));
        Transferable data = h.create(a);
        System.out.println(data.getTransferDataFlavors()[0].getRepresentationClass() + " " + data.getTransferDataFlavors()[0].getHumanPresentableName() +
                           " " + data.getTransferDataFlavors().length + " " + data.isDataFlavorSupported(DataFlavor.stringFlavor));
        System.out.println(h.canImport(b, data.getTransferDataFlavors()) + " " + none.canImport(b, data.getTransferDataFlavors()) + " " +
                           read.canImport(b, read.create(a).getTransferDataFlavors()));
        System.out.println(h.importData(b, data) + " " + b.getText());
        a.setEnabled(false);
        System.out.println(bool.importData(b, bool.create(a)) + " " + b.isEnabled());
        Clipboard clip = new Clipboard("test");
        h.exportToClipboard(a, clip, TransferHandler.COPY);
        System.out.println(clip.getContents(null) != null);
        h.exportToClipboard(a, clip, TransferHandler.MOVE);

        // The handlers that components have
        JTextField field = new JTextField("Hallo Welt");
        field.select(0, 5);
        TransferHandler fh = field.getTransferHandler();
        System.out.println(fh.getSourceActions(field) + " " + new JPasswordField("x").getTransferHandler().getSourceActions(new JPasswordField("x")) +
                           " " + fh.canImport(field, new DataFlavor[] { DataFlavor.stringFlavor }) + " " + fh.canImport(field, new DataFlavor[] { DataFlavor.imageFlavor }));
        fh.exportToClipboard(field, clip, TransferHandler.COPY);
        System.out.println(field.getText() + "|" + clip.getContents(null).getTransferData(DataFlavor.stringFlavor));
        fh.exportToClipboard(field, clip, TransferHandler.MOVE);
        System.out.println(field.getText() + "|" + clip.getContents(null).getTransferData(DataFlavor.stringFlavor));
        field.setCaretPosition(field.getText().length());
        System.out.println(fh.importData(field, clip.getContents(null)) + " " + field.getText());
        field.setEditable(false);
        System.out.println(fh.getSourceActions(field) + " " + fh.canImport(field, new DataFlavor[] { DataFlavor.stringFlavor }));
        // (a later selection in the middle of a longer text)
        JTextArea area = new JTextArea("eins\nzwei\ndrei");
        area.select(5, 9);
        area.getTransferHandler().exportToClipboard(area, clip, TransferHandler.MOVE);
        System.out.println(area.getText().replace('\n', '/') + "|" + clip.getContents(null).getTransferData(DataFlavor.stringFlavor));

        JList list = new JList(new Object[] { "eins", "zwei <2>", "drei" });
        list.setSelectedIndices(new int[] { 1, 2 });
        list.getTransferHandler().exportToClipboard(list, clip, TransferHandler.COPY);
        text(clip);
        JTable table = new JTable(new Object[][] { { "a", new Integer(1) }, { "b", null }, { "c", new Integer(3) } }, new Object[] { "x", "y" });
        System.out.println(table.getDragEnabled() + " " + list.getDragEnabled() + " " + new JTree().getDragEnabled() + " " + field.getDragEnabled());
        table.setRowSelectionInterval(1, 2);
        table.getTransferHandler().exportToClipboard(table, clip, TransferHandler.COPY);
        text(clip);
        JTree tree = new JTree(new Object[] { "eins", "zwei", "drei" });
        tree.setSelectionRows(new int[] { 2, 0 });
        tree.getTransferHandler().exportToClipboard(tree, clip, TransferHandler.COPY);
        text(clip);
        System.out.println(list.getTransferHandler().getSourceActions(list) + " " +
                           list.getTransferHandler().canImport(list, new DataFlavor[] { DataFlavor.stringFlavor }));
        System.out.println(new JLabel().getTransferHandler() + " " + new JPanel().getTransferHandler());

        // DropTarget and Component know each other
        if(GraphicsEnvironment.isHeadless()) return;
    }

    static void text(Clipboard clip) throws Exception {
        Transferable t = clip.getContents(null);
        System.out.println(((String)t.getTransferData(DataFlavor.stringFlavor)).replace('\n', '/').replace('\t', '|'));
        String s = (String)t.getTransferData(new DataFlavor("text/html;class=java.lang.String"));
        System.out.println(s.indexOf("<html>") >= 0);
        System.out.println(read((Reader)t.getTransferData(new DataFlavor("text/plain;class=java.io.Reader"))).length());
    }

    static class Handler extends TransferHandler {
        Handler(String property) { super(property); }
        Transferable create(JComponent c) { return createTransferable(c); }
        protected void exportDone(JComponent c, Transferable t, int action) {
            System.out.println("exportDone " + (t != null) + " " + act(action));
        }
    }

    /* ----- the mouse ----- */

    static String mouse;
    static Object robot;

    /** Commands of MouseRun: m x y, d, u, k code, K code, w ticks */
    static void run(String commands) throws Exception {
        if(mouse != null) {
            Process p = Runtime.getRuntime().exec(mouse + " " + commands);
            InputStream in = p.getInputStream();
            for(int c; (c = in.read()) >= 0; ) System.out.print((char)c);
            p.waitFor();
        }
        else robot(commands);
        Thread.sleep(mouse != null ? 1500 : 400);
        settle();
    }

    static void settle() throws Exception {
        for(int i = 0; i < 3; i++)
            EventQueue.invokeAndWait(new Runnable() { public void run() {} });
    }

    private static int rx, ry;

    static void robot(String commands) throws Exception {
        Class c = Class.forName("java.awt.Robot");
        if(robot == null) robot = c.newInstance();
        Class[] one = { Integer.TYPE }, two = { Integer.TYPE, Integer.TYPE };
        StringTokenizer t = new StringTokenizer(commands);
        while(t.hasMoreTokens()) {
            char k = t.nextToken().charAt(0);
            int a = "mkKw".indexOf(k) >= 0 ? Integer.parseInt(t.nextToken()) : 0;
            int b = k == 'm' ? Integer.parseInt(t.nextToken()) : 0;
            int key = a == 0x63 ? KeyEvent.VK_CONTROL : a == 0x60 ? KeyEvent.VK_SHIFT : KeyEvent.VK_ESCAPE;
            switch(k) {
                case 'm':
                    while(rx != a || ry != b) {
                        rx += Math.max(-12, Math.min(12, a - rx));
                        ry += Math.max(-12, Math.min(12, b - ry));
                        c.getMethod("mouseMove", two).invoke(robot, new Object[] { new Integer(rx), new Integer(ry) });
                        Thread.sleep(20);
                    }
                    break;
                case 'd': case 'u':
                    c.getMethod(k == 'd' ? "mousePress" : "mouseRelease", one).invoke(robot, new Object[] { new Integer(InputEvent.BUTTON1_MASK) });
                    break;
                case 'k': case 'K':
                    c.getMethod(k == 'k' ? "keyPress" : "keyRelease", one).invoke(robot, new Object[] { new Integer(key) });
                    break;
                case 'w': Thread.sleep(a * 20);
            }
            Thread.sleep(20);
        }
    }

    /** From a place in a component to one in another */
    static String way(Component from, int fx, int fy, Component to, int tx, int ty) {
        Point a = from.getLocationOnScreen(), b = to.getLocationOnScreen();
        return "m " + (a.x + fx) + " " + (a.y + fy) + " w 5 d w 25 m " + (b.x + tx) + " " + (b.y + ty) + " w 25 ";
    }

    static void title(String s) {
        System.out.println("----- " + s);
        last = "";
    }

    /** Something to drag from */
    static class Source extends Canvas implements DragGestureListener, DragSourceListener {
        int actions = DnDConstants.ACTION_COPY_OR_MOVE;
        DragGestureRecognizer r;

        Source() {
            r = DragSource.getDefaultDragSource().createDefaultDragGestureRecognizer(this, actions, this);
        }

        public void paint(Graphics g) {
            g.drawRect(0, 0, getWidth() - 1, getHeight() - 1);
            g.drawString("Quelle", 5, 15);
        }

        public void dragGestureRecognized(DragGestureEvent e) {
            log("gesture " + act(e.getDragAction()) + " " + (e.getTriggerEvent() instanceof MouseEvent) + " " + (e.getComponent() == this));
            e.startDrag(null, new StringSelection("Text"), this);
        }

        String s(DragSourceDragEvent e) {
            return " user " + act(e.getUserAction()) + " target " + act(e.getTargetActions()) + " drop " + act(e.getDropAction());
        }

        public void dragEnter(DragSourceDragEvent e) { log("  source enter" + s(e)); }
        public void dragOver(DragSourceDragEvent e) { }
        public void dropActionChanged(DragSourceDragEvent e) { log("  source changed" + s(e)); }
        public void dragExit(DragSourceEvent e) { log("  source exit"); }
        public void dragDropEnd(DragSourceDropEvent e) { log("  source end " + act(e.getDropAction()) + " " + e.getDropSuccess()); }
    }

    /** Something to drop on */
    static class Target extends Canvas implements DropTargetListener {
        final String name;
        boolean reject;
        int accept;

        Target(String name) {
            this.name = name;
            new DropTarget(this, this);
        }

        public void paint(Graphics g) {
            g.drawRect(0, 0, getWidth() - 1, getHeight() - 1);
            g.drawString(name, 5, 15);
        }

        void answer(DropTargetDragEvent e) {
            if(reject) e.rejectDrag();
            else if(accept != 0) e.acceptDrag(accept);
        }

        String s(DropTargetDragEvent e) {
            return " drop " + act(e.getDropAction()) + " source " + act(e.getSourceActions()) + " " + e.isDataFlavorSupported(DataFlavor.stringFlavor);
        }

        public void dragEnter(DropTargetDragEvent e) {
            log(name + " enter" + s(e));
            answer(e);
        }

        public void dragOver(DropTargetDragEvent e) {
            log(name + " over" + s(e));
            Point p = e.getLocation();
            if(!contains(p)) System.out.println("not in the component: " + p);
        }

        public void dropActionChanged(DropTargetDragEvent e) {
            log(name + " changed" + s(e));
            answer(e);
        }

        public void dragExit(DropTargetEvent e) { log(name + " exit"); }

        public void drop(DropTargetDropEvent e) {
            log(name + " drop " + act(e.getDropAction()) + " source " + act(e.getSourceActions()) + " local " + e.isLocalTransfer());
            e.acceptDrop(accept != 0 ? accept : e.getDropAction());
            try {
                log(name + " got " + e.getTransferable().getTransferData(DataFlavor.stringFlavor));
                e.dropComplete(true);
            }
            catch(Exception x) {
                log(x.toString());
                e.dropComplete(false);
            }
        }
    }

    static Frame frame(String title, int x, int y, int w, int h) {
        Frame f = new Frame(title);
        f.setLayout(null);
        f.setBounds(x, y, w, h);
        return f;
    }

    static void awt() throws Exception {
        Frame a = frame("A", 0, 20, 300, 130), b = frame("B", 320, 20, 200, 130);
        Source s = new Source();
        Target t = new Target("Links"), u = new Target("Rechts");
        s.setBounds(20, 30, 100, 60);
        t.setBounds(150, 30, 100, 60);
        u.setBounds(30, 30, 100, 60);
        a.add(s);
        a.add(t);
        b.add(u);
        b.show();
        a.show();
        Thread.sleep(1500);

        title("in one window");
        run(way(s, 50, 30, t, 50, 30) + "u");
        title("into another window, with control");
        run(way(s, 50, 30, u, 50, 30) + "k 99 w 10 u w 5 K 99");
        title("to nothing");
        run(way(s, 50, 30, t, 50, 90) + "u");
        title("escape");
        run(way(s, 50, 30, t, 50, 30) + "k 69 w 5 K 69 w 5 u");
        title("rejected");
        t.reject = true;
        run(way(s, 50, 30, t, 50, 30) + "u");
        t.reject = false;
        title("control pressed and released");
        run(way(s, 50, 30, t, 50, 30) + "k 99 w 15 K 99 w 15 u");
        title("shift from the start");
        run("k 96 " + way(s, 50, 30, t, 50, 30) + "u K 96");
        title("accepts another action");
        t.accept = DnDConstants.ACTION_COPY;
        run(way(s, 50, 30, t, 50, 30) + "u");
        t.accept = 0;
        title("only copy");
        s.r.setSourceActions(DnDConstants.ACTION_COPY);
        run(way(s, 50, 30, t, 50, 30) + "u");
        title("target only for move");
        t.getDropTarget().setDefaultActions(DnDConstants.ACTION_MOVE);
        run(way(s, 50, 30, t, 50, 30) + "u");
        title("not active");
        t.getDropTarget().setActive(false);
        run(way(s, 50, 30, t, 50, 30) + "u");
        title("another target");
        Target v = new Target("Neu");
        DropTarget d = v.getDropTarget();
        d.setComponent(t);
        System.out.println((t.getDropTarget() == d) + " " + (v.getDropTarget() == null) + " " + (d.getComponent() == t));
        run(way(s, 50, 30, t, 50, 30) + "u");
        a.dispose();
        b.dispose();
    }

    /** A list whose rows can be moved, as in the programs of that time */
    static class Rows extends TransferHandler {
        int[] from;
        int at, n;

        public int getSourceActions(JComponent c) { return COPY_OR_MOVE; }

        protected Transferable createTransferable(JComponent c) {
            from = ((JList)c).getSelectedIndices();
            StringBuffer b = new StringBuffer();
            for(int i = 0; i < from.length; i++) b.append(i > 0 ? "\n" : "").append(((JList)c).getModel().getElementAt(from[i]));
            return new StringSelection(b.toString());
        }

        public boolean canImport(JComponent c, DataFlavor[] f) {
            return Arrays.asList(f).contains(DataFlavor.stringFlavor);
        }

        public boolean importData(JComponent c, Transferable t) {
            try {
                DefaultListModel m = (DefaultListModel)((JList)c).getModel();
                at = ((JList)c).getSelectedIndex();
                StringTokenizer k = new StringTokenizer((String)t.getTransferData(DataFlavor.stringFlavor), "\n");
                n = k.countTokens();
                for(int i = at; k.hasMoreTokens(); ) m.add(i++, k.nextToken());
                return true;
            }
            catch(Exception e) {
                return false;
            }
        }

        protected void exportDone(JComponent c, Transferable t, int action) {
            log("list done " + act(action));
            if(action != MOVE) return;
            DefaultListModel m = (DefaultListModel)((JList)c).getModel();
            for(int i = from.length - 1; i >= 0; i--) m.remove(from[i] >= at ? from[i] + n : from[i]);
        }
    }

    static Component at(Container c, JComponent k, int x, int y, int w, int h) {
        k.setBounds(x, y, w, h);
        c.add(k);
        return k;
    }

    static void swing() throws Exception {
        final JFrame f = new JFrame("Swing");
        f.setBounds(0, 20, 600, 215);
        final Container c = f.getContentPane();
        c.setLayout(null);
        final JTextField one = new JTextField("Hallo Welt"), two = new JTextField("zwei");
        final DefaultListModel m = new DefaultListModel();
        for(int i = 0; i < 40; i++) m.addElement("Zeile " + i);
        final JList list = new JList(m);
        final JTable table = new JTable(new Object[][] { { "a", "1" }, { "b", "2" }, { "c", "3" } }, new Object[] { "x", "y" });
        final JTree tree = new JTree(new DefaultMutableTreeNode("Wurzel"));
        final JTextArea area = new JTextArea();
        final JLabel label = new JLabel("Farbe", JLabel.CENTER);
        final JColorChooser colours = new JColorChooser();
        final JScrollPane pane = new JScrollPane(list);
        EventQueue.invokeAndWait(new Runnable() {
            public void run() {
                one.setDragEnabled(true);
                list.setDragEnabled(true);
                table.setDragEnabled(true);
                tree.setDragEnabled(true);
                at(c, one, 10, 5, 180, 22);
                at(c, two, 200, 5, 180, 22);
                at(c, pane, 10, 35, 180, 110);
                at(c, table, 200, 35, 100, 60);
                at(c, tree, 200, 100, 100, 40);
                at(c, area, 310, 35, 200, 60);
                at(c, label, 310, 100, 200, 40);
                f.setVisible(true);
            }
        });
        Thread.sleep(2500);

        title("text moved");
        one.select(0, 5);
        Rectangle r = one.modelToView(2), z = two.modelToView(4);
        run(way(one, r.x, 11, two, z.x + 20, 11) + "u");
        System.out.println(one.getText() + "|" + two.getText());
        title("text copied");
        one.select(1, 5);
        r = one.modelToView(3);
        run(way(one, r.x, 11, two, 1, 11) + "k 99 w 10 u w 5 K 99");
        System.out.println(one.getText() + "|" + two.getText());
        title("in the same text");
        one.setText("eins zwei");
        one.select(0, 5);
        r = one.modelToView(2);
        run(way(one, r.x, 11, one, one.modelToView(9).x + 20, 11) + "u");
        System.out.println(one.getText());
        title("onto the selection itself");
        one.setText("eins zwei drei");
        one.select(0, 9);
        run(way(one, one.modelToView(1).x + 1, 11, one, one.modelToView(6).x + 1, 11) + "u");
        System.out.println(one.getText());
        title("a click on the selection");
        one.select(0, 9);
        Point p = one.getLocationOnScreen();
        run("m " + (p.x + one.modelToView(3).x + 1) + " " + (p.y + 11) + " w 5 d w 5 u");
        System.out.println(one.getSelectedText() + " " + one.getCaretPosition());
        title("selecting with the mouse");
        one.setCaretPosition(0);
        run(way(one, 3, 11, one, one.modelToView(4).x + 1, 11) + "u");
        System.out.println(one.getSelectedText());
        two.setText("zwei");
        two.setCaretPosition(4);
        run(way(two, 3, 11, two, two.modelToView(2).x + 1, 11) + "u");
        System.out.println(two.getSelectedText());
        title("escape gives the selection back");
        two.select(1, 3);
        one.select(0, 4);
        run(way(one, one.modelToView(2).x, 11, two, 5, 11) + "k 69 w 5 K 69 w 5 u");
        System.out.println(two.getSelectedText() + " " + one.getSelectedText() + " " + one.getText());

        title("listeners of the caret");
        final JTextArea k = new JTextArea("eins zwei drei");
        k.addCaretListener(new javax.swing.event.CaretListener() {
            public void caretUpdate(javax.swing.event.CaretEvent e) {
                System.out.println("caret " + e.getMark() + " " + e.getDot() + " " + (e.getSource() == k));
            }
        });
        EventQueue.invokeAndWait(new Runnable() {
            public void run() {
                k.select(5, 9);
                k.select(5, 9);
                k.insert("x", 14);
                k.insert("x", 0);
                k.replaceRange("", 1, 7);
                k.replaceSelection("neu");
                k.setCaretPosition(2);
                k.append("!");
            }
        });
        System.out.println(k.getText());

        title("list to text");
        list.setSelectedIndices(new int[] { 0, 1 });
        r = list.getCellBounds(1, 1);
        run(way(list, 10, r.y + r.height / 2, area, 20, 20) + "u");
        System.out.println(area.getText().replace('\n', '/') + " " + list.getSelectedIndices().length);
        title("another row of the list to text");
        area.setText("");
        r = list.getCellBounds(2, 2);
        run(way(list, 10, r.y + r.height / 2, area, 20, 20) + "u");
        System.out.println(area.getText().replace('\n', '/') + " " + list.getSelectedIndex());
        title("a click on one of the selected rows");
        list.setSelectedIndices(new int[] { 0, 1, 2 });
        p = list.getLocationOnScreen();
        r = list.getCellBounds(1, 1);
        run("m " + (p.x + 10) + " " + (p.y + r.y + r.height / 2) + " w 5 d w 5 u");
        System.out.println(list.getSelectedIndices().length + " " + list.getSelectedIndex());
        title("table to text");
        area.setText("");
        table.setRowSelectionInterval(0, 1);
        r = table.getCellRect(1, 0, true);
        run(way(table, r.x + 10, r.y + r.height / 2, area, 20, 20) + "u");
        System.out.println(area.getText().replace('\n', '/').replace('\t', '|') + " " + table.getSelectedRowCount());
        title("tree to text");
        area.setText("");
        tree.setSelectionRow(0);
        r = tree.getRowBounds(0);
        run(way(tree, r.x + r.width / 2, r.y + r.height / 2, area, 20, 20) + "u");
        System.out.println(area.getText());
        title("list to list: not possible, and to a field that cannot be edited");
        r = list.getCellBounds(1, 1);
        run(way(list, 10, r.y + r.height / 2, tree, 50, 10) + "u");
        two.setEditable(false);
        two.setText("fest");
        run(way(list, 10, r.y + r.height / 2, two, 50, 10) + "u");
        System.out.println(two.getText());

        title("rows of a list moved");
        list.setTransferHandler(new Rows());
        list.setSelectedIndex(0);
        r = list.getCellBounds(3, 3);
        run(way(list, 10, 5, list, 10, r.y + r.height / 2) + "u");
        for(int i = 0; i < 5; i++) System.out.print(m.get(i) + ",");
        System.out.println(m.size());
        title("the list scrolls");
        Rectangle seen = pane.getViewport().getViewRect();
        run(way(list, 10, 5, list, 10, seen.y + seen.height - 4) + "w 150 k 69 w 5 K 69 w 5 u");
        System.out.println((mouse == null || list.getFirstVisibleIndex() > 2) + " " + m.size());

        title("a property");
        label.setForeground(Color.red);
        area.setForeground(Color.blue);
        final TransferHandler colour = new TransferHandler("foreground") {
            protected void exportDone(JComponent k, Transferable t, int action) {
                log("property done " + act(action));
            }
        };
        label.setTransferHandler(colour);
        area.setTransferHandler(colour);
        label.addMouseMotionListener(new MouseMotionAdapter() {
            boolean once;
            public void mouseDragged(MouseEvent e) {
                log("dragged");
                if(!once) label.getTransferHandler().exportAsDrag(label, e, TransferHandler.COPY);
                once = true;
            }
        });
        label.addMouseListener(new MouseAdapter() {
            public void mouseReleased(MouseEvent e) { log("released"); }
        });
        run(way(label, 100, 20, area, 20, 20) + "u");
        System.out.println(area.getForeground());
        title("listeners of a program");
        area.getDropTarget().addDropTargetListener(new DropTargetAdapter() {
            public void dragEnter(DropTargetDragEvent e) { log("enter"); }
            public void drop(DropTargetDropEvent e) { log("drop"); }
        });
        r = list.getCellBounds(list.getFirstVisibleIndex() + 1, list.getFirstVisibleIndex() + 1);
        run(way(list, 10, r.y + r.height / 2, area, 20, 20) + "u");
        f.dispose();
    }

    public static void main(String[] args) throws Exception {
        System.setOut(new PrintStream(new FileOutputStream(FileDescriptor.out), true));
        if(args.length > 0 && args[0].equals("flavors")) flavors();
        else {
            if(args.length > 1 && !args[1].equals("-")) mouse = args[1];	// (-: java.awt.Robot)
            if(args.length < 3 || args[2].equals("awt")) awt();
            if(args.length < 3 || args[2].equals("swing")) swing();
            System.out.println("end");
            System.out.flush();
        }
        System.exit(0);
    }
}

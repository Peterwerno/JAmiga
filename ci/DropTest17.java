// Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.dnd.*;
import java.awt.event.InputEvent;
import java.io.File;
import java.util.List;

/**
 * What ci/DndTest.java leaves out: a window that closes while something is
 * dragged from it or to it ("close"), and icons of the Workbench ("icons",
 * which ci/os4run drops with the line "drop" in the file OS4RUN_INPUT). For
 * ci/java17-dnd-test.sh.
 */
public class DropTest17 {
    static final Object lock = new Object();
    static int seen;

    static synchronized void say(String s) { System.out.println(s); }

    static void count() { synchronized(lock) { seen++; lock.notifyAll(); } }

    static void await(int n) throws Exception {
        long end = System.currentTimeMillis() + 60000;
        synchronized(lock) {
            while(seen < n && System.currentTimeMillis() < end) lock.wait(1000);
            if(seen < n) say("waited in vain: " + seen + " of " + n);
        }
    }

    static class Target extends DropTargetAdapter {
        public void dragEnter(DropTargetDragEvent e) {
            say("enter, files: " + e.isDataFlavorSupported(DataFlavor.javaFileListFlavor) +
                ", text: " + e.isDataFlavorSupported(DataFlavor.stringFlavor));
        }
        public void dragExit(DropTargetEvent e) { say("exit"); }
        public void drop(DropTargetDropEvent e) {
            try {
                e.acceptDrop(DnDConstants.ACTION_COPY);
                if(e.isDataFlavorSupported(DataFlavor.javaFileListFlavor)) {
                    List<?> files = (List<?>)e.getTransferable().getTransferData(DataFlavor.javaFileListFlavor);
                    for(Object f : files) say("file " + ((File)f).getName() + ", there: " + ((File)f).exists() + ", drawer: " + ((File)f).isDirectory());
                } else say("text " + e.getTransferable().getTransferData(DataFlavor.stringFlavor));
                e.dropComplete(true);
            } catch(Exception x) { x.printStackTrace(System.out); e.dropComplete(false); }
            count();
        }
    }

    static Frame window(String title, int x, Component c) {
        Frame f = new Frame(title);
        c.setPreferredSize(new Dimension(150, 100));
        f.add(c);
        f.pack();
        f.setLocation(x, 60);
        f.setVisible(true);
        return f;
    }

    static Canvas source(String text) {
        Canvas c = new Canvas();
        DragSource s = DragSource.getDefaultDragSource();
        s.createDefaultDragGestureRecognizer(c, DnDConstants.ACTION_COPY, g ->
            s.startDrag(g, DragSource.DefaultCopyDrop, new StringSelection(text), new DragSourceAdapter() {
                public void dragDropEnd(DragSourceDropEvent e) {
                    say("end, success: " + e.getDropSuccess());
                    count();
                }
            }));
        return c;
    }

    static void move(Robot r, Point from, Point to) {
        for(int i = 0; i <= 20; i++) {
            r.mouseMove(from.x + (to.x - from.x) * i / 20, from.y + (to.y - from.y) * i / 20);
            r.delay(30);
        }
        r.delay(300);
    }

    static Point middle(Component c) {
        Point p = c.getLocationOnScreen();
        p.translate(c.getWidth() / 2, c.getHeight() / 2);
        return p;
    }

    static void close() throws Exception {
        Robot r = new Robot();
        for(int i = 0; i < 3; i++) {
            say("----- " + new String[] { "nothing closes", "the source closes", "the target closes" }[i]);
            Canvas from = source("dragged " + i), to = new Canvas();
            new DropTarget(to, new Target());
            Frame a = window("Source", 40, from), b = window("Target", 300, to);
            r.delay(1000);
            Point p = middle(from), q = middle(to);
            r.mouseMove(p.x, p.y);
            r.delay(200);
            r.mousePress(InputEvent.BUTTON1_DOWN_MASK);
            r.delay(200);
            move(r, p, q);
            if(i == 1) a.dispose();
            if(i == 2) b.dispose();
            r.delay(500);
            r.mouseRelease(InputEvent.BUTTON1_DOWN_MASK);
            int want = i == 0 ? 2 : 1;
            await(want);
            r.delay(300);
            a.dispose();
            b.dispose();
            seen = 0;
        }
    }

    public static void main(String[] args) throws Exception {
        if(args[0].equals("close")) close();
        else {
            Canvas c = new Canvas();
            new DropTarget(c, new Target());
            window("Icons", 40, c);
            await(Integer.parseInt(args[1]));
        }
        say("done");
        System.exit(0);
    }
}

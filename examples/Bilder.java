/*
 * Bilder.java - JAmiga example: images and the clipboard
 *
 * Shows the pictures of a drawer (GIF, PNG, JPEG and IFF ILBM) in the
 * colours of the Workbench screen, in several sizes. "Ball" lets a ball
 * with a transparent background bounce over the picture (drawn into an
 * image first, so that nothing flickers), and animated GIFs move. The text
 * field and the buttons next to it use the clipboard, which the Amiga's
 * other programs share.
 *
 * Usage: Bilder [drawer or picture]
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.event.*;
import java.awt.image.ImageObserver;
import java.io.File;

public class Bilder extends Frame implements ActionListener, ItemListener, ClipboardOwner {
    static final String[] SIZES = { "Original", "Halb", "Doppelt", "Fenster", "Gespiegelt" };
    static final int NORMAL = 0, HALF = 1, DOUBLE = 2, FIT = 3, MIRROR = 4;
    static final String[] ENDS = { ".gif", ".png", ".jpg", ".jpeg", ".iff", ".ilbm", ".lbm", ".pic" };

    final List names = new List(6);
    final Choice size = new Choice();
    final Checkbox ball = new Checkbox("Ball");
    final Label status = new Label("Bitte ein Bild w\u00e4hlen");
    final TextField text = new TextField("Gr\u00fc\u00dfe von JAmiga", 20);
    final View view = new View();
    File drawer;
    Image ballImage;

    /** The picture */
    class View extends Canvas implements Runnable {
        Image picture, half, buffer;
        long started;
        boolean known;
        /** An animated GIF, and where its frames are drawn first */
        boolean moving;
        Image frame;
        Thread thread;
        int x = 10, y = 10, dx = 5, dy = 3;

        public Dimension getPreferredSize() {
            return new Dimension(290, 170);
        }

        void show(Image i) {
            if (picture != null) picture.flush();
            if (half != null) half.flush();
            half = null;
            started = 0;
            known = moving = false;
            picture = i;
            repaint();
        }

        /** Called while the picture is being loaded */
        public boolean imageUpdate(Image i, int flags, int x, int y, int w, int h) {
            if (i == picture) {
                if ((flags & ImageObserver.ERROR) != 0) status.setText("Kein lesbares Bild");
                else if ((flags & (ImageObserver.ALLBITS | ImageObserver.FRAMEBITS)) != 0 && !known) {
                    known = true;
                    status.setText(i.getWidth(null) + " x " + i.getHeight(null) + ", " + (System.currentTimeMillis() - started) + " ms");
                }
            }
            if ((flags & ImageObserver.FRAMEBITS) != 0 && (i == picture || i == half)) moving = true;
            return super.imageUpdate(i, flags, x, y, w, h);
        }

        void draw(Graphics g) {
            if (picture == null) return;
            // Asking for the size starts loading
            if (started == 0) started = System.currentTimeMillis();
            int w = picture.getWidth(this), h = picture.getHeight(this);
            if (w < 0 || h < 0) return;     // imageUpdate() will come
            Dimension d = getSize();
            switch (size.getSelectedIndex()) {
                case NORMAL: g.drawImage(picture, 0, 0, this); break;
                case HALF:
                    // Loaded again with mean values: better than leaving out pixels
                    if (half == null) half = picture.getScaledInstance((w + 1) / 2, (h + 1) / 2, Image.SCALE_SMOOTH);
                    g.drawImage(half, 0, 0, this);
                    break;
                case DOUBLE: g.drawImage(picture, 0, 0, 2 * w, 2 * h, this); break;
                case MIRROR: g.drawImage(picture, w, 0, 0, h, 0, 0, w, h, this); break;
                case FIT:
                    if (w * d.height > h * d.width) g.drawImage(picture, 0, 0, d.width, -1, this);
                    else g.drawImage(picture, 0, 0, -1, d.height, this);
            }
        }

        public void paint(Graphics g) {
            if (thread == null) draw(g);
            else if (buffer != null) g.drawImage(buffer, 0, 0, null);
        }

        /**
         * With the ball the whole view is drawn anyway: do not clear it.
         * The frames of an animation would flicker if it was cleared.
         */
        public void update(Graphics g) {
            if (thread != null) paint(g);
            else if (!moving) super.update(g);
            else {
                Dimension d = getSize();
                if (frame == null || frame.getWidth(null) != d.width || frame.getHeight(null) != d.height) {
                    if (frame != null) frame.flush();
                    frame = createImage(d.width, d.height);
                }
                Graphics f = frame.getGraphics();
                f.clearRect(0, 0, d.width, d.height);
                draw(f);
                f.dispose();
                g.drawImage(frame, 0, 0, null);
            }
        }

        void setBall(boolean on) {
            thread = null;
            if (on) {
                thread = new Thread(this);
                thread.start();
            }
            else repaint();
        }

        public void run() {
            Image back = null;
            try {
                MediaTracker t = new MediaTracker(this);
                t.addImage(ballImage, 0);
                t.waitForAll();
                int bw = ballImage.getWidth(null), bh = ballImage.getHeight(null);
                if (t.isErrorAny()) {
                    status.setText("Ball.png fehlt");
                    return;
                }
                while (thread == Thread.currentThread()) {
                    Dimension d = getSize();
                    if (d.width < 1 || d.height < 1) return;
                    if (back == null || back.getWidth(null) != d.width || back.getHeight(null) != d.height) {
                        if (back != null) back.flush();
                        back = createImage(d.width, d.height);
                    }
                    x += dx;
                    y += dy;
                    if (x < 0 || x + bw > d.width) { dx = -dx; x = Math.max(0, Math.min(x, d.width - bw)); }
                    if (y < 0 || y + bh > d.height) { dy = -dy; y = Math.max(0, Math.min(y, d.height - bh)); }
                    Graphics g = back.getGraphics();
                    g.clearRect(0, 0, d.width, d.height);
                    draw(g);
                    g.drawImage(ballImage, x, y, null);
                    g.dispose();
                    buffer = back;
                    g = getGraphics();
                    if (g == null) return;
                    g.drawImage(back, 0, 0, null);
                    g.dispose();
                    Thread.sleep(20);
                }
            }
            catch (InterruptedException e) {}
        }
    }

    public Bilder(String start) {
        super("Bilder");
        for (int i = 0; i < SIZES.length; i++) size.add(SIZES[i]);

        Panel left = new Panel(new BorderLayout(2, 2));
        left.add(names, BorderLayout.CENTER);
        Panel p = new Panel(new GridLayout(0, 1));
        p.add(size);
        p.add(ball);
        p.add(button("\u00d6ffnen...", "open"));
        left.add(p, BorderLayout.SOUTH);
        add(left, BorderLayout.WEST);
        add(view, BorderLayout.CENTER);

        Panel below = new Panel(new BorderLayout());
        below.add(status, BorderLayout.NORTH);
        below.add(text, BorderLayout.CENTER);
        p = new Panel(new GridLayout(1, 0));
        p.add(button("Kopieren", "copy"));
        p.add(button("Einf\u00fcgen", "paste"));
        below.add(p, BorderLayout.EAST);
        add(below, BorderLayout.SOUTH);

        names.addItemListener(this);
        size.addItemListener(this);
        ball.addItemListener(this);
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });

        File f = new File(start);
        if (f.isDirectory()) list(f, null);
        else list(new File(f.getAbsolutePath()).getParentFile(), f.getName());
        ballImage = getToolkit().createImage(new File(drawer, "Ball.png").getPath());
    }

    private Button button(String label, String command) {
        Button b = new Button(label);
        b.setActionCommand(command);
        b.addActionListener(this);
        return b;
    }

    /** Lists the pictures of a drawer and shows one of them */
    void list(File dir, String name) {
        drawer = dir;
        names.removeAll();
        String[] all = dir.list();
        int selected = -1;
        if (all != null) {
            java.util.Arrays.sort(all, String.CASE_INSENSITIVE_ORDER);
            for (int i = 0; i < all.length; i++) {
                String s = all[i].toLowerCase();
                boolean picture = all[i].equalsIgnoreCase(name);
                for (int k = 0; k < ENDS.length; k++) if (s.endsWith(ENDS[k])) picture = true;
                if (!picture) continue;
                if (all[i].equalsIgnoreCase(name)) selected = names.getItemCount();
                names.add(all[i]);
            }
        }
        if (selected >= 0) {
            names.select(selected);
            show(name);
        }
    }

    void show(String name) {
        status.setText(name + " wird geladen ...");
        view.show(getToolkit().createImage(new File(drawer, name).getPath()));
    }

    public void itemStateChanged(ItemEvent e) {
        if (e.getSource() == names) {
            String s = names.getSelectedItem();
            if (s != null) show(s);
        }
        else if (e.getSource() == ball) view.setBall(ball.getState());
        else view.repaint();
    }

    public void actionPerformed(ActionEvent e) {
        String c = e.getActionCommand();
        Clipboard clipboard = getToolkit().getSystemClipboard();
        if (c.equals("copy")) {
            clipboard.setContents(new StringSelection(text.getText()), this);
            status.setText("In die Zwischenablage kopiert");
        }
        else if (c.equals("paste")) {
            Transferable t = clipboard.getContents(this);
            try {
                if (t == null) status.setText("In der Zwischenablage ist kein Text");
                else {
                    String s = (String) t.getTransferData(DataFlavor.stringFlavor);
                    text.setText(s);
                    status.setText(s.length() + " Zeichen eingef\u00fcgt");
                }
            }
            catch (Exception x) {
                status.setText("In der Zwischenablage ist kein Text");
            }
        }
        else if (c.equals("open")) {
            FileDialog d = new FileDialog(this, "Bild \u00f6ffnen");
            d.setDirectory(drawer.getPath());
            d.show();
            if (d.getFile() != null) list(new File(d.getDirectory()), d.getFile());
        }
    }

    /** Somebody else has put something into the clipboard */
    public void lostOwnership(Clipboard c, Transferable t) {
        status.setText("Neuer Text in der Zwischenablage");
    }

    public static void main(String[] args) {
        Bilder b = new Bilder(args.length > 0 ? args[0] : ".");
        b.pack();
        b.setLocation(20, 20);
        b.show();
    }
}

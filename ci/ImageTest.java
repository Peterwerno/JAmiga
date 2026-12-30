import java.awt.*;
import java.awt.datatransfer.*;
import java.awt.image.*;
import de.jamiga.intuition.BitMap;
import de.jamiga.intuition.Clip;

/**
 * Tests images and the clipboard on an (emulated) Amiga: draws into
 * offscreen images, reads the pixels again and compares them.
 *
 * Usage: java -cp test/ ImageTest [folder with the example pictures]
 */
public class ImageTest {
    static int errors;
    static Frame frame;

    static void check(String name, boolean ok) {
        System.out.println((ok ? "ok    " : "WRONG ") + name);
        if(!ok) errors++;
    }

    static int[] pixels(Image i) throws Exception {
        PixelGrabber g = new PixelGrabber(i, 0, 0, -1, -1, true);
        if(!g.grabPixels()) throw new Exception("grabPixels " + g.getStatus());
        return (int[])g.getPixels();
    }

    static boolean load(Image i) throws Exception {
        MediaTracker t = new MediaTracker(frame);
        t.addImage(i, 0);
        t.waitForAll();
        return !t.isErrorAny();
    }

    static int colour(int k) {
        return k == 0 ? 0xff000000 : k == 1 ? 0xffffffff : k == 2 ? 0xff0000ff : 0xffffff00;
    }

    /** What the screen makes of the four colours */
    static int[] pens = new int[4];

    /** 40 x 30 with a pattern that is different everywhere */
    static int pattern(int x, int y) {
        return (x * 7 + y * 3 + x * y / 5 + (x >> 3)) & 3;
    }

    static Image pattern() {
        Image i = frame.createImage(40, 30);
        Graphics g = i.getGraphics();
        for(int y = 0; y < 30; y++) for(int x = 0; x < 40; x++) {
            g.setColor(new Color(colour(pattern(x, y))));
            g.fillRect(x, y, 1, 1);
        }
        g.dispose();
        return i;
    }

    interface Want {
        /** 0..3: the pattern's colour, -1: the background */
        int at(int x, int y);
    }

    static Graphics graphics;
    static Image canvas;

    static Graphics begin() {
        canvas = frame.createImage(100, 80);
        return graphics = canvas.getGraphics();
    }

    static void compare(String name, Want w) throws Exception {
        graphics.dispose();
        int[] p = pixels(canvas);
        int wrong = 0;
        String first = "";
        for(int y = 0; y < 80; y++) for(int x = 0; x < 100; x++) {
            int k = w.at(x, y);
            int want = k < 0 ? background : pens[k];
            if(p[y * 100 + x] != want) {
                if(wrong++ == 0) first = " first at " + x + "," + y + " " + Integer.toHexString(p[y * 100 + x]) + " instead of " + Integer.toHexString(want);
            }
        }
        check(name + (wrong == 0 ? "" : ": " + wrong + " pixels" + first), wrong == 0);
    }

    static int background;

    static int in(int x, int y) {
        return x < 0 || y < 0 || x >= 40 || y >= 30 ? -1 : pattern(x, y);
    }

    public static void main(String[] args) throws Exception {
        try {
            test(args);
        }
        catch(Throwable t) {
            t.printStackTrace();
            errors++;
        }
        System.out.println(errors == 0 ? "ALL OK" : errors + " ERRORS");
        System.exit(0);
    }

    static long t0;

    static void time(String what) {
        long t = System.currentTimeMillis();
        System.out.println("time  " + what + ": " + (t - t0) + " ms");
        t0 = System.currentTimeMillis();
    }

    static void test(String[] args) throws Exception {
        frame = new Frame("ImageTest");
        frame.setSize(320, 200);
        frame.setVisible(true);

        Image p = frame.createImage(4, 1);
        background = pixels(p)[0];
        Graphics g = p.getGraphics();
        for(int i = 0; i < 4; i++) {
            g.setColor(new Color(colour(i)));
            g.fillRect(i, 0, 1, 1);
        }
        pens = pixels(p);
        System.out.println("colours: " + Integer.toHexString(pens[0]) + " " + Integer.toHexString(pens[1]) + " " + Integer.toHexString(pens[2])
            + " " + Integer.toHexString(pens[3]) + ", background " + Integer.toHexString(background) + ", " + frame.getColorModel().getPixelSize() + " planes");

        final Image pat = pattern();
        int[] q = pixels(pat);
        boolean ok = true;
        for(int i = 0; i < q.length; i++) ok &= q[i] == pens[pattern(i % 40, i / 40)];
        check("draw into an image", ok);

        begin().drawImage(pat, 13, 9, null);
        compare("drawImage", new Want() { public int at(int x, int y) { return in(x - 13, y - 9); } });
        g = begin();
        g.drawImage(pat, -5, -7, null);
        g.drawImage(pat, 81, 66, null);
        compare("drawImage over the edges", new Want() { public int at(int x, int y) {
            return x >= 81 && y >= 66 ? in(x - 81, y - 66) : in(x + 5, y + 7); } });
        g = begin();
        g.setClip(20, 15, 11, 9);
        g.translate(3, 2);
        g.drawImage(pat, 10, 7, null);
        compare("drawImage with clip and translate", new Want() { public int at(int x, int y) {
            return x >= 20 && x < 31 && y >= 15 && y < 24 ? in(x - 13, y - 9) : -1; } });
        begin().drawImage(pat, 10, 5, 80, 60, null);
        compare("twice the size", new Want() { public int at(int x, int y) { return x < 10 || y < 5 ? -1 : in((x - 10) / 2, (y - 5) / 2); } });
        begin().drawImage(pat, 10, 5, 20, 10, null);
        compare("smaller", new Want() { public int at(int x, int y) {
            return x < 10 || y < 5 || x >= 30 || y >= 15 ? -1 : in((2 * (x - 10) + 1) * 40 / 40, (2 * (y - 5) + 1) * 30 / 20); } });
        begin().drawImage(pat, 50, 5, 10, 35, 0, 0, 40, 30, null);
        compare("mirrored", new Want() { public int at(int x, int y) { return in(49 - x, y - 5); } });
        begin().drawImage(pat, 10, 5, 50, 35, 0, 30, 40, 0, null);
        compare("upside down", new Want() { public int at(int x, int y) { return in(x - 10, 34 - y); } });
        begin().drawImage(pat, 0, 0, 60, 60, 5, 6, 25, 26, null);
        compare("part, three times", new Want() { public int at(int x, int y) { return x < 60 && y < 60 ? in(5 + x / 3, 6 + y / 3) : -1; } });
        g = begin();
        g.setClip(7, 11, 40, 33);
        g.drawImage(pat, 0, 0, 60, 60, 5, 6, 25, 26, null);
        compare("part, three times, clip", new Want() { public int at(int x, int y) { return x >= 7 && y >= 11 && x < 47 && y < 44 ? in(5 + x / 3, 6 + y / 3) : -1; } });
        g = begin();
        g.drawImage(pat, 0, 0, null);
        g.copyArea(3, 4, 20, 15, 6, 5);
        compare("copyArea", new Want() { public int at(int x, int y) { return x >= 9 && x < 29 && y >= 9 && y < 24 ? in(x - 6, y - 5) : in(x, y); } });
        g = begin();
        g.drawImage(pat, 0, 0, null);
        g.copyArea(10, 10, 20, 15, -6, -5);
        compare("copyArea to the left", new Want() { public int at(int x, int y) { return x >= 4 && x < 24 && y >= 5 && y < 20 ? in(x + 6, y + 5) : in(x, y); } });

        // Pixels of a program: colours of the screen stay as they are
        final int[] rgb = new int[40 * 30];
        for(int i = 0; i < rgb.length; i++) rgb[i] = i % 40 >= 30 ? 0 : pens[pattern(i % 40, i / 40)];
        Image mem = frame.createImage(new MemoryImageSource(40, 30, rgb, 0, 40));
        check("load pixels", load(mem) && mem.getWidth(null) == 40);
        check("drawImage", begin().drawImage(mem, 11, 3, null));
        compare("transparent pixels", new Want() { public int at(int x, int y) { return x - 11 >= 30 ? -1 : in(x - 11, y - 3); } });
        begin().drawImage(mem, 11, 3, new Color(colour(1)), null);
        compare("transparent pixels, bgcolor", new Want() { public int at(int x, int y) { return x - 11 >= 30 && in(x - 11, y - 3) >= 0 ? 1 : in(x - 11, y - 3); } });
        begin().drawImage(mem, 10, 5, 80, 60, null);
        compare("transparent pixels, twice the size", new Want() { public int at(int x, int y) { return x < 10 || y < 5 || (x - 10) / 2 >= 30 ? -1 : in((x - 10) / 2, (y - 5) / 2); } });
        Image crop = frame.createImage(new FilteredImageSource(mem.getSource(), new CropImageFilter(4, 5, 20, 10)));
        load(crop);
        begin().drawImage(crop, 0, 0, null);
        compare("CropImageFilter", new Want() { public int at(int x, int y) { return x < 20 && y < 10 ? pattern(x + 4, y + 5) : -1; } });
        Image half = mem.getScaledInstance(80, -1, Image.SCALE_FAST);
        check("getScaledInstance", load(half) && half.getWidth(null) == 80 && half.getHeight(null) == 60);
        begin().drawImage(half, 10, 5, null);
        compare("scaled instance", new Want() { public int at(int x, int y) { return x < 10 || y < 5 || (x - 10) / 2 >= 30 ? -1 : in((x - 10) / 2, (y - 5) / 2); } });

        Image less = mem.getScaledInstance(20, 10, Image.SCALE_FAST);
        load(less);
        begin().drawImage(less, 10, 5, null);
        compare("smaller scaled instance", new Want() { public int at(int x, int y) {
            return x < 10 || y < 5 || x >= 25 || y >= 15 ? -1 : in(2 * (x - 10) + 1, (2 * (y - 5) + 1) * 30 / 20); } });

        // An animation
        MemoryImageSource source = new MemoryImageSource(40, 30, rgb, 0, 40);
        source.setAnimated(true);
        Image anim = frame.createImage(source);
        check("animation", load(anim));
        for(int i = 0; i < 40; i++) rgb[5 * 40 + i] = pens[1];
        source.newPixels(0, 5, 40, 1);
        begin().drawImage(anim, 0, 0, null);
        compare("next frame", new Want() { public int at(int x, int y) { return y == 5 && x < 40 ? 1 : x >= 30 ? -1 : in(x, y); } });

        // Mean brightness of a grey ramp
        int[] ramp = new int[256 * 32];
        for(int i = 0; i < ramp.length; i++) ramp[i] = 0xff000000 | (i & 255) * 0x10101;
        Image grey = frame.createImage(new MemoryImageSource(256, 32, ramp, 0, 256));
        load(grey);
        Image out = frame.createImage(256, 32);
        out.getGraphics().drawImage(grey, 0, 0, null);
        q = pixels(out);
        int most = 0;
        for(int b = 0; b < 8; b++) {
            int sum = 0;
            for(int y = 0; y < 32; y++) for(int x = 0; x < 32; x++) {
                int c = q[y * 256 + b * 32 + x];
                sum += (c >> 16 & 255) + (c >> 8 & 255) + (c & 255);
            }
            most = Math.max(most, Math.abs(sum / 3072 - (b * 32 + 16)));
        }
        check("grey ramp, largest difference " + most, most <= 12);

        Image missing = Toolkit.getDefaultToolkit().getImage("no-such-picture.gif");
        MediaTracker t = new MediaTracker(frame);
        t.addImage(missing, 1);
        check("missing file", !t.waitForID(1, 20000) && t.isErrorAny() && t.statusID(1, false) == MediaTracker.ERRORED && missing.getWidth(null) == -1);

        trueColours();
        clipboard();

        // Memory: 300 images of about 40 KB
        t0 = System.currentTimeMillis();
        for(int i = 0; i < 300; i++) {
            Image big = frame.createImage(400, 400);
            if(i % 100 == 99) time("100 images 400 x 400");
        }
        check("many images", true);

        if(args.length > 0) {
            String[] names = { "Haus.gif", "Ball.png", "Landschaft.jpg", "Plasma.iff" };
            Graphics f = frame.getGraphics();
            t0 = System.currentTimeMillis();
            Image[] all = new Image[names.length];
            for(int i = 0; i < names.length; i++) {
                all[i] = Toolkit.getDefaultToolkit().createImage(args[0] + names[i]);
                ok = load(all[i]);
                time("load " + names[i] + " " + all[i].getWidth(null) + " x " + all[i].getHeight(null));
                check(names[i], ok);
            }
            for(int k = 0; k < 2; k++) for(int i = 0; i < names.length; i++) {
                for(int n = 0; n < 10; n++) f.drawImage(all[i], 5 + 10 * i, 20 + 10 * i, frame);
                time("draw 10 x " + names[i]);
            }
            f.drawImage(all[2], 0, 0, 320, 200, frame);
            time("draw scaled 320 x 200");

            // A URL gives the ImageProducer of a picture, the type is in its name
            Object content = new java.io.File(args[0] + "Haus.gif").toURL().getContent();
            check("URL.getContent()", content instanceof java.awt.image.ImageProducer);
            Image fromUrl = Toolkit.getDefaultToolkit().createImage((java.awt.image.ImageProducer)content);
            check("picture of getContent()", load(fromUrl) && fromUrl.getWidth(null) > 0);
            Image small = all[2].getScaledInstance(120, 80, Image.SCALE_SMOOTH);
            load(small);
            time("load smooth 120 x 80");
            Image twin = frame.createImage(320, 200);
            Graphics tg = twin.getGraphics();
            t0 = System.currentTimeMillis();
            for(int n = 0; n < 10; n++) {
                tg.drawImage(all[2], 0, 0, null);
                tg.drawImage(all[1], 10 * n, 20, null);
                f.drawImage(twin, 0, 0, null);
            }
            time("10 frames 320 x 200 with double buffer");
        }
    }

    /** Screens with more than 256 colours: pictures keep theirs */
    static void trueColours() throws Exception {
        System.out.println("true colours: " + BitMap.isTrueColour());
        if(!BitMap.isTrueColour()) return;
        // A colour, and the largest difference that a screen with 16 bits makes
        int[] p = new int[256 * 64];
        for(int i = 0; i < p.length; i++) p[i] = 0xff000000 | (i & 255) << 16 | (i >> 8) * 4 << 8 | 255 - (i & 255);
        Image i = frame.createImage(new MemoryImageSource(256, 64, p, 0, 256));
        load(i);
        Image to = frame.createImage(256, 64);
        Graphics g = to.getGraphics();
        g.drawImage(i, 0, 0, null);
        check("all colours", close(p, pixels(to)));
        BufferedImage b = new BufferedImage(256, 64, BufferedImage.TYPE_INT_ARGB);
        Graphics bg = b.createGraphics();
        bg.drawImage(i, 0, 0, null);
        check("all colours in a BufferedImage", close(p, b.getRGB(0, 0, 256, 64, null, 0, 256)));
        bg.dispose();
        g.setColor(Color.white);
        g.fillRect(0, 0, 256, 64);
        g.drawImage(b, 0, 0, null);
        check("and back", close(p, pixels(to)));
        // Partly transparent: blue over white
        int[] a = new int[256 * 64], want = new int[a.length];
        for(int k = 0; k < a.length; k++) {
            a[k] = (k & 255) << 24 | 0xff;
            int v = 255 - (k & 255);
            want[k] = 0xff000000 | v << 16 | v << 8 | 0xff;
        }
        g.fillRect(0, 0, 256, 64);
        i = frame.createImage(new MemoryImageSource(256, 64, a, 0, 256));
        load(i);
        g.drawImage(i, 0, 0, null);
        check("partly transparent", close(want, pixels(to)));
        g.fillRect(0, 0, 256, 64);
        g.drawImage(i, -256, -64, 512, 128, null);
        int[] q = pixels(to), w = new int[a.length];
        for(int k = 0; k < a.length; k++) w[k] = want[(k >> 9) * 256 + (128 + (k & 255) / 2)];
        check("partly transparent, larger, over the edge", close(w, q));
        g.dispose();
    }

    static boolean close(int[] a, int[] b) {
        int worst = 0, at = 0;
        for(int i = 0; i < a.length; i++) for(int s = 0; s < 24; s += 8) {
            int d = Math.abs((a[i] >> s & 255) - (b[i] >> s & 255));
            if(d > worst) {
                worst = d;
                at = i;
            }
        }
        if(worst > 9) System.out.println("  " + Integer.toHexString(b[at]) + " instead of " + Integer.toHexString(a[at]) + " at " + at);
        return worst <= 9;
    }

    static class Owner implements ClipboardOwner {
        Transferable lost;
        public void lostOwnership(Clipboard c, Transferable t) { lost = t; }
    }

    static void clipboard() throws Exception {
        Clipboard c = Toolkit.getDefaultToolkit().getSystemClipboard();
        check("one system clipboard", c == Toolkit.getDefaultToolkit().getSystemClipboard());
        Owner owner = new Owner();
        String s = "Gr\u00fc\u00dfe, 1. Zeile\nZweite Zeile";
        StringSelection first = new StringSelection(s);
        t0 = System.currentTimeMillis();
        c.setContents(first, owner);
        time("setContents");
        check("clipboard.device", Clip.current() > 0);     // Clip works without it, too
        check("written to the device", s.equals(Clip.read()));
        check("own contents", c.getContents(null) == first && owner.lost == null);
        time("getContents");
        StringSelection second = new StringSelection("zwei");
        c.setContents(second, owner);
        check("same owner keeps it", owner.lost == null);
        // Another program writes
        Clip.write("von woanders");
        Transferable t = c.getContents(null);
        check("text of another program", "von woanders".equals(t.getTransferData(DataFlavor.stringFlavor)));
        check("lostOwnership", owner.lost == second);
        StringBuffer b = new StringBuffer();
        for(int i = 0; i < 1500; i++) b.append("Zeile ").append(i).append('\n');
        String longText = b.toString();
        Clip.write(longText);
        check("long text", longText.equals(Clip.read()));
        Clip.write("");
        check("empty text", "".equals(Clip.read()));
        Clip.write("ungerade!");
        check("odd length", "ungerade!".equals(Clip.read()));
    }
}

/*
 * IntuiImage.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.image.*;
import java.io.*;
import java.util.Hashtable;
import java.util.Vector;
import de.jamiga.intuition.BitMap;

/**
 * An image: from a file (GIF, PNG, JPEG, IFF ILBM), from an ImageProducer,
 * or one that a program draws into. As the AWT wants it, files are loaded
 * by a thread of their own when the image is first needed, and an
 * ImageObserver learns about it. An ImageProducer is asked for its pixels
 * by the thread that needs the image first.
 *
 * Only the bitplanes for the screen stay in memory, and for a while the
 * pixels of a file, if they take less than 1/8 of the free memory: programs that work with
 * pictures load them, then ask for the pixels (getSource()) and never draw
 * the image. After it was drawn, a file is read again for that.
 */
public class IntuiImage extends Image implements ImageConsumer {
    /** Where the image comes from: one of these, none when offscreen */
    private String file;
    private java.net.URL url;
    private byte[] data;
    private int dataOffset, dataLength;
    private ImageProducer producer;

    /** The size it is scaled to, 0: its own; -1: in proportion */
    private int wantWidth, wantHeight;
    private boolean smooth;

    /** The picture, null while there is none */
    private BitMap bitMap;

    /** Shows one frame after the other, null when there is only one */
    private Animation animation;

    /** The pixels of a file, until they were asked for or it was drawn */
    private int[] pixels;

    private int width = -1, height = -1;
    private Hashtable properties;

    /** What is known already (constants of ImageObserver) */
    private int state;
    private boolean loading;
    private final Vector observers = new Vector();

    private IntuiImage() {}

    /** An image to draw into */
    static IntuiImage offscreen(int width, int height, Color background) {
        if(width <= 0 || height <= 0) throw new IllegalArgumentException("Image " + width + " x " + height);
        IntuiImage i = new IntuiImage();
        i.bitMap = new BitMap(width, height, true);
        i.width = width;
        i.height = height;
        i.state = ImageObserver.WIDTH | ImageObserver.HEIGHT | ImageObserver.ALLBITS;
        i.offscreen = true;
        i.background = background;
        Graphics g = i.getGraphics();
        g.clearRect(0, 0, width, height);
        g.dispose();
        return i;
    }

    private boolean offscreen;
    private Color background;

    static IntuiImage fromFile(String name) {
        IntuiImage i = new IntuiImage();
        i.file = name;
        return i;
    }

    static IntuiImage fromURL(java.net.URL url) {
        IntuiImage i = new IntuiImage();
        i.url = url;
        return i;
    }

    static IntuiImage fromData(byte[] data, int offset, int length) {
        IntuiImage i = new IntuiImage();
        i.data = data;
        i.dataOffset = offset;
        i.dataLength = length;
        return i;
    }

    static IntuiImage fromProducer(ImageProducer producer) {
        // From the pixels of another picture that is still in its file: the
        // file itself, drawing that needs less time and memory
        if(producer instanceof Source && !((Source)producer).image().offscreen)
            return ((Source)producer).image().copy();
        IntuiImage i = new IntuiImage();
        i.producer = producer;
        return i;
    }

    /* ----- java.awt.Image ----- */

    public int getWidth(ImageObserver observer) {
        if((state & ImageObserver.WIDTH) == 0) prepare(observer);
        return width;
    }

    public int getHeight(ImageObserver observer) {
        if((state & ImageObserver.HEIGHT) == 0) prepare(observer);
        return height;
    }

    public Object getProperty(String name, ImageObserver observer) {
        if((state & (ImageObserver.ALLBITS | ImageObserver.FRAMEBITS | ImageObserver.ERROR)) == 0) {
            prepare(observer);
            return null;            // not known yet
        }
        Object value = properties == null ? null : properties.get(name);
        return value == null ? UndefinedProperty : value;
    }

    public Graphics getGraphics() {
        if(!offscreen) throw new UnsupportedOperationException("Only an image of createImage(width, height) can be drawn into");
        IntuiWindowGfx g = new IntuiWindowGfx(bitMap);
        // Nothing can be drawn outside
        g.setBackPen(background);
        return g;
    }

    public ImageProducer getSource() {
        if(wantWidth != 0) {
            IntuiImage full = copy();
            return new FilteredImageSource(full.getSource(), smooth ?
                new AreaAveragingScaleFilter(wantWidth, wantHeight) : new ReplicateScaleFilter(wantWidth, wantHeight));
        }
        return producer != null ? producer : new Source();
    }

    /** The same image, not loaded yet */
    private IntuiImage copy() {
        IntuiImage i = new IntuiImage();
        i.file = file;
        i.url = url;
        i.data = data;
        i.dataOffset = dataOffset;
        i.dataLength = dataLength;
        i.producer = offscreen ? getSource() : producer;
        return i;
    }

    public Image getScaledInstance(int width, int height, int hints) {
        if(width == 0 || height == 0) throw new IllegalArgumentException("Image " + width + " x " + height);
        // One that is scaled already: scale that one again
        IntuiImage i = wantWidth != 0 ? fromProducer(getSource()) : copy();
        if(width > 0 || height > 0) {
            i.wantWidth = width < 0 ? -1 : width;
            i.wantHeight = height < 0 ? -1 : height;
        }
        i.smooth = (hints & (SCALE_SMOOTH | SCALE_AREA_AVERAGING)) != 0;
        return i;
    }

    /** Frees the memory of an image to draw into, for good */
    void free() {
        bitMap.close();
    }

    /** Frees the memory; the image is loaded again when it is needed */
    public void flush() {
        BitMap old;
        Animation a;
        synchronized(this) {
            if(offscreen || loading) return;
            old = bitMap;
            bitMap = null;
            a = animation;
            animation = null;
            pixels = null;
            state = 0;
            width = height = -1;
        }
        if(a != null) a.close(null);
        if(old != null) old.close();
    }

    /* ----- loading ----- */

    /**
     * Starts loading if that is necessary
     *
     * @param observer (ImageObserver) learns about it, or null
     * @return true when the image is complete
     */
    boolean prepare(ImageObserver observer) {
        boolean failed = false;
        synchronized(this) {
            if((state & (ImageObserver.ALLBITS | ImageObserver.FRAMEBITS)) != 0) {
                // The frames of an animation go on
                if((state & ImageObserver.ALLBITS) == 0) observe(observer);
                return true;
            }
            if((state & ImageObserver.ERROR) != 0) failed = true;
            else {
                observe(observer);
                if(loading) return false;
                loading = true;
            }
        }
        if(failed) {
            if(observer != null) observer.imageUpdate(this, ImageObserver.ERROR | ImageObserver.ABORT, -1, -1, -1, -1);
            return false;
        }
        if(producer == null) {
            Loader.add(this);
            return false;
        }
        // Pixels that a program has made: here and now, as in the JDK.
        // Programs ask for the size at once, or draw without an observer.
        load();
        return (state & (ImageObserver.ALLBITS | ImageObserver.FRAMEBITS)) != 0;
    }

    private void observe(ImageObserver observer) {
        if(observer != null && !observers.contains(observer)) observers.addElement(observer);
    }

    /** What is known of the image, for checkImage() */
    int check() {
        return state;
    }

    /** The picture to draw, null when there is none yet */
    BitMap picture() {
        pixels = null;
        BitMap b = bitMap;
        Animation a = animation;
        if(a != null) a.drawn();
        return b;
    }

    /* ----- called by the animation ----- */

    boolean isObserved() {
        return !observers.isEmpty();
    }

    boolean isAnimatedBy(Animation a) {
        return animation == a;
    }

    /** The next frame */
    void show(Animation a, BitMap frame) {
        synchronized(this) {
            if(animation != a) return;
            bitMap = frame;
        }
        update(ImageObserver.FRAMEBITS);
    }

    /** That was the last one, it stays */
    void finished(Animation a) {
        synchronized(this) {
            if(animation != a) return;
            animation = null;
        }
        a.close(bitMap);
        update(ImageObserver.ALLBITS);
    }

    /** Loads the image now */
    void load() {
        try {
            if(producer != null) producer.startProduction(this);
            else decode();
        }
        catch(OutOfMemoryError e) {
            done(ImageObserver.ERROR | ImageObserver.ABORT);
        }
        catch(Exception e) {
            done(ImageObserver.ERROR | ImageObserver.ABORT);
        }
    }

    /** Loads images one after the other, and ends when there are no more */
    private static class Loader extends Thread {
        private static final Vector queue = new Vector();
        private static boolean running;

        private Loader() {
            super("Image loader");
            setDaemon(true);
        }

        static void add(IntuiImage i) {
            synchronized(queue) {
                queue.addElement(i);
                if(running) queue.notify();
                else {
                    running = true;
                    new Loader().start();
                }
            }
        }

        public void run() {
            while(true) {
                IntuiImage next;
                synchronized(queue) {
                    if(queue.isEmpty()) {
                        // Pictures often come one after the other
                        try {
                            queue.wait(3000);
                        }
                        catch(InterruptedException e) {}
                        if(queue.isEmpty()) {
                            running = false;
                            return;
                        }
                    }
                    next = (IntuiImage)queue.elementAt(0);
                    queue.removeElementAt(0);
                }
                next.load();
            }
        }
    }

    /** Reads the file; the bytes start at 0 */
    private byte[] read() throws IOException {
        if(data != null) {
            if(dataOffset == 0) return data;
            byte[] b = new byte[dataLength];
            System.arraycopy(data, dataOffset, b, 0, dataLength);
            return b;
        }
        InputStream in = file != null ? new FileInputStream(file) : url.openStream();
        try {
            byte[] b = new byte[Math.max(4096, in.available())];
            int n = 0;
            while(true) {
                if(n == b.length) {
                    // More to come?
                    int c = in.read();
                    if(c < 0) break;
                    byte[] longer = new byte[2 * n];
                    System.arraycopy(b, 0, longer, 0, n);
                    b = longer;
                    b[n++] = (byte)c;
                }
                int k = in.read(b, n, b.length - n);
                if(k < 0) break;
                n += k;
            }
            length = n;
            return b;
        }
        finally {
            in.close();
        }
    }

    /** The number of bytes that read() has found */
    private int length;

    private void decode() throws IOException {
        byte[] b = read();
        int n = data != null ? dataLength : length;
        int[] size = BitMap.size(b, n);
        if(size == null) {
            done(ImageObserver.ERROR | ImageObserver.ABORT);
            return;
        }
        setSize(size[0], size[1]);
        BitMap m = new BitMap(width, height, false);
        Animation a = Animation.of(this, b, n, size[0], size[1], smooth, m);
        if(a != null) {
            synchronized(this) {
                bitMap = m;
                animation = a;
            }
            done(ImageObserver.FRAMEBITS);
            return;
        }
        int[] p = null;
        if(wantWidth == 0 && (long)size[0] * size[1] * 4 <= BitMap.available() / 8) {
            try {
                p = new int[size[0] * size[1]];
            }
            catch(OutOfMemoryError e) {}
        }
        if(m.decode(b, n, smooth, p) != BitMap.OK) {
            m.close();
            done(ImageObserver.ERROR | ImageObserver.ABORT);
            return;
        }
        bitMap = m;
        pixels = p;
        done(ImageObserver.ALLBITS);
    }

    /** The pixels of the file if they are still there; only once */
    private int[] takePixels() {
        synchronized(this) {
            int[] p = pixels;
            pixels = null;
            return p;
        }
    }

    /** The size of the source is known */
    private void setSize(int w, int h) {
        int ww = wantWidth, wh = wantHeight;
        if(ww != 0) {
            // -1: in proportion
            if(ww < 0) ww = Math.max(1, (int)((long)w * wh / h));
            if(wh < 0) wh = Math.max(1, (int)((long)h * ww / w));
            w = ww;
            h = wh;
        }
        width = w;
        height = h;
        update(ImageObserver.WIDTH | ImageObserver.HEIGHT);
    }

    private void done(int flags) {
        synchronized(this) {
            loading = false;
        }
        update(flags);
    }

    /** Tells the observers */
    private void update(int flags) {
        Vector list;
        synchronized(this) {
            state |= flags;
            if(observers.isEmpty()) return;
            list = (Vector)observers.clone();
            if((flags & (ImageObserver.ALLBITS | ImageObserver.ERROR)) != 0) observers.removeAllElements();
        }
        for(int i = 0; i < list.size(); i++) {
            ImageObserver o = (ImageObserver)list.elementAt(i);
            if((flags & ImageObserver.FRAMEBITS) != 0 && animation != null && o instanceof Component)
                IntuiComponentPeer.showsAnimation((Component)o);
            boolean more;
            try {
                more = o.imageUpdate(this, flags, 0, 0, width, height);
            }
            catch(RuntimeException e) {
                e.printStackTrace();
                more = false;
            }
            if(!more) observers.removeElement(o);
        }
    }

    /* ----- ImageConsumer: the pixels of an ImageProducer ----- */

    private ColorModel paletteModel;
    private int[] palette;

    public void setDimensions(int w, int h) {
        if(bitMap != null && (state & ImageObserver.WIDTH) != 0) return;    // the next frame
        if(w <= 0 || h <= 0) {
            fail();
            return;
        }
        setSize(w, h);
        BitMap m = new BitMap(width, height, false);
        if(m.start(w, h, smooth)) bitMap = m;
        else {
            m.close();
            fail();
        }
    }

    private void fail() {
        producer.removeConsumer(this);
        done(ImageObserver.ERROR | ImageObserver.ABORT);
    }

    public void setProperties(Hashtable p) {
        properties = p;
    }

    public void setColorModel(ColorModel model) {}

    public void setHints(int hints) {}

    public void setPixels(int x, int y, int w, int h, ColorModel model, byte[] pixels, int offset, int scan) {
        BitMap m = bitMap;
        if(m == null) return;
        if(palette == null || model != paletteModel) {
            int[] p = new int[256];
            int n = model instanceof IndexColorModel ? ((IndexColorModel)model).getMapSize() : 1 << Math.min(8, model.getPixelSize());
            for(int i = 0; i < n && i < 256; i++) p[i] = model.getRGB(i);
            palette = p;
            paletteModel = model;
        }
        m.setPixels(x, y, w, h, pixels, palette, offset, scan);
    }

    public void setPixels(int x, int y, int w, int h, ColorModel model, int[] pixels, int offset, int scan) {
        BitMap m = bitMap;
        if(m == null) return;
        int alpha = 0;
        boolean direct = model == ColorModel.getRGBdefault();
        if(!direct && model instanceof DirectColorModel) {
            // The same without alpha: all pixels are visible
            DirectColorModel d = (DirectColorModel)model;
            if(d.getRedMask() == 0xFF0000 && d.getGreenMask() == 0xFF00 && d.getBlueMask() == 0xFF) {
                direct = d.getAlphaMask() == 0xFF000000;
                if(d.getAlphaMask() == 0) alpha = 0xFF000000;
            }
        }
        if(direct) {
            m.setPixels(x, y, w, h, pixels, offset, scan);
            return;
        }
        int[] row = new int[w];
        for(int i = 0; i < h; i++) {
            int s = offset + i * scan;
            if(alpha != 0) for(int k = 0; k < w; k++) row[k] = pixels[s + k] | alpha;
            else for(int k = 0; k < w; k++) row[k] = model.getRGB(pixels[s + k]);
            m.setPixels(x, y + i, w, 1, row, 0, w);
        }
    }

    public void imageComplete(int status) {
        if(status == SINGLEFRAMEDONE) {
            // More will follow, sometimes
            if(bitMap != null) done(ImageObserver.FRAMEBITS);
            return;
        }
        producer.removeConsumer(this);
        if(bitMap != null) bitMap.finish();
        if((state & (ImageObserver.ALLBITS | ImageObserver.ERROR)) != 0) return;
        done(status == STATICIMAGEDONE && bitMap != null ? ImageObserver.ALLBITS : ImageObserver.ERROR | ImageObserver.ABORT);
    }

    /* ----- ImageProducer: the pixels of this image ----- */

    /** Reads the file again, or an offscreen image as it is then */
    private class Source implements ImageProducer {
        private final Vector consumers = new Vector();

        IntuiImage image() {
            return IntuiImage.this;
        }

        public synchronized void addConsumer(ImageConsumer c) {
            if(c != null && !consumers.contains(c)) consumers.addElement(c);
        }

        public synchronized boolean isConsumer(ImageConsumer c) {
            return consumers.contains(c);
        }

        public synchronized void removeConsumer(ImageConsumer c) {
            consumers.removeElement(c);
        }

        public void requestTopDownLeftRightResend(ImageConsumer c) {
            startProduction(c);
        }

        public void startProduction(ImageConsumer c) {
            addConsumer(c);
            int w = 0, h = 0;
            int[] pixels = null;
            try {
                if(offscreen) {
                    w = width;
                    h = height;
                    pixels = bitMap.getPixels();
                }
                else if((pixels = takePixels()) != null) {
                    w = width;
                    h = height;
                }
                else {
                    byte[] b = read();
                    int n = data != null ? dataLength : length;
                    int[] size = BitMap.size(b, n);
                    if(size != null) pixels = BitMap.decodePixels(b, n, w = size[0], h = size[1]);
                }
            }
            catch(IOException e) {}
            catch(OutOfMemoryError e) {}
            Vector list = (Vector)consumers.clone();
            for(int i = 0; i < list.size(); i++) {
                ImageConsumer ic = (ImageConsumer)list.elementAt(i);
                if(pixels == null) ic.imageComplete(ImageConsumer.IMAGEERROR);
                else {
                    ColorModel rgb = ColorModel.getRGBdefault();
                    ic.setDimensions(w, h);
                    ic.setProperties(new Hashtable());
                    ic.setColorModel(rgb);
                    ic.setHints(ImageConsumer.TOPDOWNLEFTRIGHT | ImageConsumer.COMPLETESCANLINES |
                                ImageConsumer.SINGLEPASS | ImageConsumer.SINGLEFRAME);
                    ic.setPixels(0, 0, w, h, rgb, pixels, 0, w);
                    ic.imageComplete(ImageConsumer.STATICIMAGEDONE);
                }
                removeConsumer(ic);
            }
        }
    }

    /* ----- for the toolkit and the peers ----- */

    /** Any other kind of image (BufferedImage) as one that can be drawn */
    static IntuiImage of(Image image) {
        if(image instanceof IntuiImage) return (IntuiImage)image;
        if(image instanceof IntuiVolatileImage) return ((IntuiVolatileImage)image).image();
        // (IntuiWindowGfx draws a BufferedImage without this)
        IntuiImage i = fromProducer(image.getSource());
        i.loading = true;
        i.load();
        return i;
    }

    static boolean prepare(Image image, ImageObserver observer) {
        return !(image instanceof IntuiImage) || ((IntuiImage)image).prepare(observer);
    }

    static int check(Image image) {
        if(image instanceof IntuiImage) return ((IntuiImage)image).check();
        return ImageObserver.WIDTH | ImageObserver.HEIGHT | ImageObserver.ALLBITS;
    }

    /** The colours of the Workbench screen */
    static ColorModel screenColours() {
        if(BitMap.isTrueColour()) return new DirectColorModel(24, 0xFF0000, 0xFF00, 0xFF);
        int[] c = new int[256];
        int depth = Math.min(8, BitMap.getScreenColours(c)), n = 1 << depth;
        byte[] r = new byte[n], g = new byte[n], b = new byte[n];
        for(int i = 0; i < n; i++) {
            r[i] = (byte)(c[i] >> 16);
            g[i] = (byte)(c[i] >> 8);
            b[i] = (byte)c[i];
        }
        return new IndexColorModel(depth, n, r, g, b);
    }
}

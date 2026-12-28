/*
 * Animation.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.util.Vector;
import de.jamiga.intuition.BitMap;

/**
 * The frames of an animated GIF. One thread shows them for all images; it
 * ends when there is nothing to do.
 *
 * The next frame waits until somebody has drawn the one before. So an
 * image that is out of sight costs no time, and a slow Amiga shows all
 * frames, only slower, instead of being buried under calls of repaint().
 *
 * If there is memory for them, the bitplanes of all frames are kept: from
 * the second round on nothing has to be unpacked any more.
 */
class Animation {
    private final IntuiImage image;
    /** The file; null when all frames are kept */
    private byte[] data;
    private final int length;
    /** Of the file; the image may have another size */
    private final int width, height;
    private final boolean smooth;

    /** For BitMap.nextFrame() */
    private int[] state = new int[BitMap.STATE], canvas, saved;

    /** The frames, null when they are not kept */
    private BitMap[] frames;
    private int[] delays;
    /** How many there are; up to now, in the first round */
    private int count;
    private int index;
    /** How many rounds are left, 0: it never ends */
    private int rounds;

    /** What is on the screen, and since when */
    private BitMap current;
    private int delay;
    private long shown;
    /** Nobody has drawn it yet */
    private boolean waiting = true;

    /** The next frame, null when it is not unpacked yet */
    private BitMap next;
    private int nextDelay;
    /** The frame before, to be used again when they are not kept */
    private BitMap spare;
    private long due;

    private Animation(IntuiImage image, byte[] data, int length, int width, int height, boolean smooth) {
        this.image = image;
        this.data = data;
        this.length = length;
        this.width = width;
        this.height = height;
        this.smooth = smooth;
    }

    /**
     * Looks whether a file has several frames, and shows the first one
     *
     * @param width (int) the size of the picture in the file
     * @param height (int)
     * @param first (BitMap) for the first frame; the frames are scaled to
     *              its size
     * @return null when there is only one, or not enough memory for more
     */
    static Animation of(IntuiImage image, byte[] data, int length, int width, int height, boolean smooth, BitMap first) {
        int[] info = new int[2];
        int n = BitMap.frames(data, length, info);
        if(n < 2) return null;
        boolean restores = info[1] != 0;
        int free = BitMap.available();
        if((long)width * height * (restores ? 8 : 4) > free / 3) return null;
        Animation a = new Animation(image, data, length, width, height, smooth);
        try {
            a.canvas = new int[width * height];
            if(restores) a.saved = new int[width * height];
        }
        catch(OutOfMemoryError e) {
            return null;
        }
        a.rounds = info[0];
        if(a.unpack() != BitMap.OK || !a.draw(first, true)) return null;
        // With a mask
        long bytes = (long)(first.getWidth() + 15 >> 3) * first.getHeight() * (BitMap.depth() + 1);
        if(a.rounds != 1 && bytes * n <= free / 4) {
            a.frames = new BitMap[n];
            a.delays = new int[n];
        }
        a.add(first);
        a.current = first;
        a.delay = a.nextDelay;
        a.shown = System.currentTimeMillis();
        return a;
    }

    /* ----- the frames ----- */

    /** The next one of the file, into "canvas" */
    private int unpack() {
        int result = BitMap.nextFrame(data, length, state, canvas, saved, width, height);
        if(result == BitMap.OK) {
            // Without a sensible time: 10 per second, as in web browsers
            int d = state[BitMap.DELAY];
            nextDelay = d < 2 ? 100 : 10 * d;
        }
        return result;
    }

    /** Puts what has changed in "canvas" into a picture */
    private boolean draw(BitMap m, boolean all) {
        int x = 0, y = 0, w = width, h = height;
        if(!all) {
            x = state[BitMap.X1];
            y = state[BitMap.Y1];
            w = state[BitMap.X2] - x;
            h = state[BitMap.Y2] - y;
        }
        if(!m.start(width, height, smooth)) {
            m.finish();
            return false;
        }
        m.setPixels(x, y, w, h, canvas, y * width + x, width);
        m.finish();
        return true;
    }

    private void add(BitMap m) {
        if(frames != null) {
            if(count == frames.length) return;
            frames[count] = m;
            delays[count] = nextDelay;
        }
        count++;
    }

    /** Is there another round? */
    private boolean again() {
        if(rounds == 1 || count < 2) return false;
        if(rounds > 0) rounds--;
        return true;
    }

    /**
     * Prepares the next frame
     *
     * @return false when that was the last one, or it does not work
     */
    private boolean prepare() {
        if(data == null) {
            // All are there
            if(index + 1 == count) {
                if(!again()) return false;
                index = 0;
            }
            else index++;
            next = frames[index];
            nextDelay = delays[index];
            return true;
        }
        int result = unpack();
        if(result == BitMap.ERROR) {
            // The end, or the rest is damaged
            if(!again()) return false;
            if(frames != null) {
                data = null;
                canvas = saved = state = null;
                index = 0;
                next = frames[0];
                nextDelay = delays[0];
                return true;
            }
            count = 0;
            state = new int[BitMap.STATE];
            result = unpack();
        }
        if(result != BitMap.OK) return false;
        if(state[BitMap.X1] == state[BitMap.X2]) next = current;    // looks the same
        else {
            BitMap m = spare;
            spare = null;
            if(m == null) m = new BitMap(current.getWidth(), current.getHeight(), false);
            // Mean values need all rows
            boolean all = smooth && (m.getWidth() != width || m.getHeight() != height) ||
                          state[BitMap.X2] - state[BitMap.X1] == width && state[BitMap.Y2] - state[BitMap.Y1] == height;
            if(!all && !m.copy(current) || !draw(m, all)) {
                m.close();
                return false;
            }
            next = m;
        }
        add(next);
        return true;
    }

    /** Frees the frames, except one */
    synchronized void close(BitMap keep) {
        if(frames != null) for(int i = 0; i < frames.length; i++) if(frames[i] != null && frames[i] != keep) frames[i].close();
        if(next != null && next != keep) next.close();
        if(spare != null && spare != keep) spare.close();
    }

    /* ----- when they are shown ----- */

    /** The image is being drawn: the next frame may come */
    void drawn() {
        if(!waiting || !image.isObserved()) return;
        synchronized(queue) {
            if(!waiting) return;
            waiting = false;
            // If drawing takes long, half of the time is left for the rest
            // of the program
            long now = System.currentTimeMillis(), took = now - shown;
            due = Math.max(shown + delay, now + Math.max(0, Math.min(took, 1000)));
            queue.addElement(this);
            if(running) queue.notify();
            else {
                running = true;
                new Player().start();
            }
        }
    }

    /** Prepares the next frame or shows it; called by the thread */
    private void step() {
        if(!image.isAnimatedBy(this)) return;       // flush()
        if(next == null) {
            boolean ok = false;
            try {
                synchronized(this) {
                    ok = prepare();
                }
            }
            catch(OutOfMemoryError e) {}
            if(!ok) {
                // It stays as it is
                image.finished(this);
                return;
            }
            synchronized(queue) {
                queue.addElement(this);
            }
            return;
        }
        BitMap before = current;
        long now = System.currentTimeMillis();
        shown = now - due < 50 ? due : now;
        delay = nextDelay;
        current = next;
        next = null;
        if(frames == null && before != current) spare = before;
        waiting = true;
        image.show(this, current);
    }

    /** Those whose next frame is to be prepared or shown */
    private static final Vector queue = new Vector();
    private static boolean running;

    private static class Player extends Thread {
        Player() {
            super("Image animator");
            setDaemon(true);
        }

        public void run() {
            while(true) {
                Animation a = null;
                synchronized(queue) {
                    if(queue.isEmpty()) {
                        try {
                            queue.wait(3000);
                        }
                        catch(InterruptedException e) {}
                        if(queue.isEmpty()) {
                            running = false;
                            return;
                        }
                    }
                    // Those that are due go first, then there is time to unpack
                    long now = System.currentTimeMillis(), wait = Long.MAX_VALUE;
                    Animation unpack = null;
                    for(int i = 0; i < queue.size() && a == null; i++) {
                        Animation b = (Animation)queue.elementAt(i);
                        if(b.next == null) {
                            if(unpack == null) unpack = b;
                        }
                        else if(b.due <= now) a = b;
                        else wait = Math.min(wait, b.due - now);
                    }
                    if(a == null) a = unpack;
                    if(a == null) {
                        try {
                            // (another clock setting must not stop it for long)
                            queue.wait(Math.min(wait, 60000));
                        }
                        catch(InterruptedException e) {}
                        continue;
                    }
                    queue.removeElement(a);
                }
                a.step();
            }
        }
    }
}

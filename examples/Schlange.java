/*
 * Schlange.java - JAmiga example: keys, a game thread, repaint()
 *
 * Steer with the cursor keys (or W A S D), eat the dots.
 * Space starts a new game.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.util.Random;

public class Schlange extends Frame implements Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("Schlange");
    static final int COLS = 24, ROWS = 16, SIZE = 10;
    int[] xs = new int[COLS * ROWS], ys = new int[COLS * ROWS];
    int length, dx, dy, foodX, foodY, score;
    boolean dead, redrawAll = true;
    int[] clearX = new int[64], clearY = new int[64];   // cells to clear on the next paint
    int clears;
    final Random random = new Random();

    public Schlange() {
        super(T.get("title"));
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) {
                int k = e.getKeyCode();
                synchronized (Schlange.this) {
                    if ((k == KeyEvent.VK_UP || k == KeyEvent.VK_W) && dy == 0) { dx = 0; dy = -1; }
                    else if ((k == KeyEvent.VK_DOWN || k == KeyEvent.VK_S) && dy == 0) { dx = 0; dy = 1; }
                    else if ((k == KeyEvent.VK_LEFT || k == KeyEvent.VK_A) && dx == 0) { dx = -1; dy = 0; }
                    else if ((k == KeyEvent.VK_RIGHT || k == KeyEvent.VK_D) && dx == 0) { dx = 1; dy = 0; }
                    else if (k == KeyEvent.VK_SPACE && dead) start();
                }
            }
        });
        start();
    }

    synchronized void start() {
        length = 3;
        for (int i = 0; i < length; i++) { xs[i] = 5 - i; ys[i] = ROWS / 2; }
        dx = 1; dy = 0; score = 0; dead = false; redrawAll = true; clears = 0;
        placeFood();
    }

    void placeFood() {
        for (;;) {
            foodX = random.nextInt(COLS);
            foodY = random.nextInt(ROWS);
            boolean onSnake = false;
            for (int i = 0; i < length; i++) if (xs[i] == foodX && ys[i] == foodY) onSnake = true;
            if (!onSnake) return;
        }
    }

    synchronized void step() {
        if (dead) return;
        int nx = xs[0] + dx, ny = ys[0] + dy;
        if (nx < 0 || ny < 0 || nx >= COLS || ny >= ROWS) { dead = true; return; }
        for (int i = 0; i < length - 1; i++) if (xs[i] == nx && ys[i] == ny) { dead = true; return; }
        boolean eat = (nx == foodX && ny == foodY);
        if (!eat && clears < clearX.length) { clearX[clears] = xs[length - 1]; clearY[clears++] = ys[length - 1]; }
        else { length++; score++; }
        for (int i = length - 1; i > 0; i--) { xs[i] = xs[i - 1]; ys[i] = ys[i - 1]; }
        xs[0] = nx; ys[0] = ny;
        if (eat) placeFood();
    }

    public void run() {
        for (;;) {
            try { Thread.sleep(250); } catch (InterruptedException e) { return; }
            step();
            repaint();
        }
    }

    // repaint() ends here: only what changed is drawn
    public void update(Graphics g) { draw(g); }

    // The window is new or was cleared (size changed): draw everything
    public synchronized void paint(Graphics g) {
        redrawAll = true;
        draw(g);
    }

    synchronized void draw(Graphics g) {
        Insets in = getInsets();
        int l = in.left, t = in.top;
        if (redrawAll) {
            g.setColor(Color.black);
            g.fillRect(l, t, COLS * SIZE, ROWS * SIZE + 14);
            redrawAll = false;
        }
        g.setColor(Color.black);
        for (int i = 0; i < clears; i++)
            g.fillRect(l + clearX[i] * SIZE, t + clearY[i] * SIZE, SIZE, SIZE);
        clears = 0;
        g.setColor(Color.red);
        g.fillRect(l + foodX * SIZE + 2, t + foodY * SIZE + 2, SIZE - 4, SIZE - 4);
        g.setColor(Color.green);
        for (int i = 0; i < length; i++)
            g.fillRect(l + xs[i] * SIZE + 1, t + ys[i] * SIZE + 1, SIZE - 2, SIZE - 2);
        g.setColor(Color.black);
        g.fillRect(l, t + ROWS * SIZE, COLS * SIZE, 14);
        g.setColor(Color.white);
        g.drawString(T.get(dead ? "end" : "score", "" + score),
                     l + 4, t + ROWS * SIZE + 11);
    }

    public static void main(String[] args) {
        Schlange f = new Schlange();
        f.addNotify();      // creates the peer: now getInsets() knows the borders
        Insets in = f.getInsets();
        f.setBounds(50, 30, COLS * SIZE + in.left + in.right, ROWS * SIZE + 14 + in.top + in.bottom);
        f.show();
        new Thread(f).start();
    }
}

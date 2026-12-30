/*
 * MineSweeper.java - JAmiga example: mouse buttons, keys, a clock thread
 *
 * Left button opens a field, right button (or Shift + left) sets a flag.
 * A click on an open number opens the fields around it once its flags are
 * set. Keys: 1, 2, 3 = level, N or space = new game. The board follows
 * the size of the window.
 *
 * Only the fields that changed are drawn, and all of one colour together:
 * that keeps the game quick on a 68020. The colours are chosen for the
 * four pens of a standard Workbench.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;
import java.util.Random;

public class MineSweeper extends Frame implements Runnable {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("MineSweeper");
    // Columns, rows, mines, field width and height (hires pixels are
    // twice as high as wide; level 3 fits a 640 x 256 Workbench)
    static final int[][] LEVELS = { {9, 9, 10, 28, 15}, {16, 16, 40, 22, 12}, {30, 16, 99, 20, 12} };
    static final int STATUS = 24;       // two lines of text below the board
    static final Color GREY = new Color(170, 170, 170);

    final Object lock = new Object();   // game and drawing: event and clock thread
    final Random random = new Random();
    int level;
    Minenfeld field;
    long started;
    int seconds;

    public MineSweeper(int level) {
        super("MineSweeper");
        this.level = level;
        newField();
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        addMouseListener(new MouseAdapter() {
            public void mousePressed(MouseEvent e) {
                int m = e.getModifiers();
                boolean right = (m & (InputEvent.BUTTON3_MASK | InputEvent.SHIFT_MASK)) != 0;
                click(e.getX(), e.getY(), right);
            }
        });
        addKeyListener(new KeyAdapter() {
            public void keyPressed(KeyEvent e) {
                char c = e.getKeyChar();
                if (c >= '1' && c <= '3') setLevel(c - '1');
                else if (c == 'n' || c == 'N' || c == ' ') newGame();
            }
        });
    }

    void newField() {
        int[] l = LEVELS[level];
        field = new Minenfeld(l[0], l[1], l[2]);
        seconds = 0;
    }

    void newGame() {
        synchronized (lock) {
            newField();
            paintNow();
        }
    }

    void setLevel(int newLevel) {
        synchronized (lock) {
            level = newLevel;
            newField();
            int w = getWidth(), h = getHeight();
            place(getX(), getY());
            // A new size makes the window draw everything anyway
            if (getWidth() == w && getHeight() == h) paintNow();
        }
    }

    // Window size for the level, moved so that it fits the screen
    void place(int x, int y) {
        int[] l = LEVELS[level];
        Insets in = getInsets();
        Dimension screen = getToolkit().getScreenSize();
        int w = Math.min(screen.width, l[0] * l[3] + 1 + in.left + in.right);
        int h = Math.min(screen.height, l[1] * l[4] + 1 + STATUS + in.top + in.bottom);
        setBounds(Math.max(0, Math.min(x, screen.width - w)),
                  Math.max(0, Math.min(y, screen.height - h)), w, h);
    }

    // Field size from the inner size of the window
    int cellW() {
        Insets in = getInsets();
        return Math.max(10, (getWidth() - in.left - in.right - 1) / field.cols);
    }
    int cellH() {
        Insets in = getInsets();
        return Math.max(9, (getHeight() - in.top - in.bottom - STATUS - 1) / field.rows);
    }

    void click(int x, int y, boolean right) {
        synchronized (lock) {
            if (field.state != Minenfeld.LAEUFT) { newGame(); return; }
            Insets in = getInsets();
            x -= in.left;
            y -= in.top;
            if (x < 0 || y < 0) return;
            int col = x / cellW(), row = y / cellH();
            if (col >= field.cols || row >= field.rows) return;
            int i = row * field.cols + col;
            if (right) field.toggleFlag(i);
            else if (field.open[i]) field.openAround(i);
            else {
                if (!field.laid && !field.flag[i]) {
                    field.lay(i, random);
                    started = System.currentTimeMillis();
                }
                field.openCell(i);
            }
            if (field.changes == 0) return;
            Graphics g = getGraphics();
            if (g == null) return;
            drawStatus(g);
            drawCells(g, field.changed, field.changes);
            g.dispose();
        }
    }

    /** The clock: draws the status line once a second while a game runs */
    public void run() {
        for (;;) {
            try { Thread.sleep(1000); } catch (InterruptedException e) { return; }
            synchronized (lock) {
                if (!field.laid || field.state != Minenfeld.LAEUFT) continue;
                seconds = (int) Math.min(999, (System.currentTimeMillis() - started) / 1000);
                Graphics g = getGraphics();
                if (g == null) continue;
                drawStatus(g);
                g.dispose();
            }
        }
    }

    void paintNow() {
        Graphics g = getGraphics();
        if (g != null) { paint(g); g.dispose(); }
    }

    public void update(Graphics g) { paint(g); }

    public void paint(Graphics g) {
        synchronized (lock) {
            Insets in = getInsets();
            int l = in.left, t = in.top, cw = cellW(), ch = cellH();
            int w = field.cols * cw, h = field.rows * ch;
            g.setColor(GREY);
            g.fillRect(l, t, getWidth() - in.left - in.right, getHeight() - in.top - in.bottom);
            // All fields closed: their edges are long lines over the board
            g.setColor(Color.white);
            for (int c = 0; c < field.cols; c++) g.drawLine(l + c * cw + 1, t, l + c * cw + 1, t + h - 1);
            for (int r = 0; r < field.rows; r++) g.drawLine(l, t + r * ch + 1, l + w - 1, t + r * ch + 1);
            g.setColor(Color.black);
            for (int c = 0; c <= field.cols; c++) g.drawLine(l + c * cw, t, l + c * cw, t + h);
            for (int r = 0; r <= field.rows; r++) g.drawLine(l, t + r * ch, l + w, t + r * ch);
            // Then the others
            int n = field.cols * field.rows, k = 0;
            int[] cells = new int[n];
            for (int i = 0; i < n; i++)
                if (field.open[i] || field.flag[i] || (field.state == Minenfeld.VERLOREN && field.mine[i])) cells[k++] = i;
            drawCells(g, cells, k);
            drawStatus(g);
        }
    }

    // What a field shows
    static final int CLOSED = -1, FLAG = -2, MINE = -3, EXPLODED = -4, WRONG = -5;

    int look(int i) {
        if (field.open[i]) return field.count[i];
        if (i == field.exploded) return EXPLODED;
        if (field.state == Minenfeld.VERLOREN && field.flag[i] && !field.mine[i]) return WRONG;
        if (field.flag[i]) return FLAG;
        if (field.state == Minenfeld.VERLOREN && field.mine[i]) return MINE;
        return CLOSED;
    }

    void drawCells(Graphics g, int[] cells, int n) {
        Insets in = getInsets();
        int cw = cellW(), ch = cellH(), cols = field.cols;
        int[] x = new int[n], y = new int[n], look = new int[n];
        boolean grey = false;
        for (int k = 0; k < n; k++) {
            x[k] = in.left + (cells[k] % cols) * cw;
            y[k] = in.top + (cells[k] / cols) * ch;
            look[k] = look(cells[k]);
            if (look[k] == CLOSED || look[k] == FLAG) grey = true;
        }
        // Text position (8 x 8 font) and the size of the symbols
        int tx = (cw - 7) / 2 + 1, ty = (ch - 7) / 2 + 7;
        int mw = cw / 2, mh = ch - 6, mx = (cw - mw) / 2 + 1;

        if (grey) {     // flag set or taken away: the inside of a closed field
            g.setColor(GREY);
            for (int k = 0; k < n; k++)
                if (look[k] == CLOSED || look[k] == FLAG) g.fillRect(x[k] + 2, y[k] + 2, cw - 2, ch - 2);
        }
        g.setColor(Color.white);
        for (int k = 0; k < n; k++)
            if (look[k] >= 0 || look[k] == MINE || look[k] == WRONG) g.fillRect(x[k] + 1, y[k] + 1, cw - 1, ch - 1);
        g.setColor(Color.blue);
        for (int k = 0; k < n; k++) {
            int v = look[k];
            if (v == EXPLODED) g.fillRect(x[k] + 1, y[k] + 1, cw - 1, ch - 1);
            else if (v == FLAG || v == WRONG) g.fillRect(x[k] + cw / 2 - 7, y[k] + 3, 8, (ch - 3) / 2);
            else if (v > 0 && (v & 1) == 1) g.drawString(String.valueOf(v), x[k] + tx, y[k] + ty);
        }
        g.setColor(Color.black);
        for (int k = 0; k < n; k++) {
            int v = look[k];
            if (v == FLAG || v == WRONG) {
                int px = x[k] + cw / 2 + 1;
                g.fillRect(px, y[k] + 3, 2, ch - 5);
                g.drawLine(px - 4, y[k] + ch - 2, px + 5, y[k] + ch - 2);
                if (v == WRONG) {
                    g.drawLine(x[k] + 1, y[k] + 1, x[k] + cw - 1, y[k] + ch - 1);
                    g.drawLine(x[k] + cw - 1, y[k] + 1, x[k] + 1, y[k] + ch - 1);
                }
            }
            else if (v == MINE || v == EXPLODED) {
                // a round mine from two boxes (fillOval is far slower)
                g.fillRect(x[k] + mx + 2, y[k] + 3, mw - 4, mh);
                g.fillRect(x[k] + mx, y[k] + 4, mw, mh - 2);
            }
            else if (v > 0 && (v & 1) == 0) g.drawString(String.valueOf(v), x[k] + tx, y[k] + ty);
        }
    }

    void drawStatus(Graphics g) {
        Insets in = getInsets();
        int t = in.top + field.rows * cellH() + 2;
        g.setColor(GREY);
        g.fillRect(in.left, t, getWidth() - in.left - in.right, STATUS - 2);
        g.setColor(Color.black);
        g.drawString(T.get("state", "" + (field.mines - field.flags), "" + seconds), in.left + 4, t + 9);
        String s = T.get("hint");
        if (field.state == Minenfeld.GEWONNEN) s = T.get("won");
        else if (field.state == Minenfeld.VERLOREN) s = T.get("lost");
        g.drawString(s, in.left + 4, t + 19);
    }

    public static void main(String[] args) {
        int level = 0;
        if (args.length > 0 && args[0].length() == 1 && args[0].charAt(0) >= '1' && args[0].charAt(0) <= '3')
            level = args[0].charAt(0) - '1';
        MineSweeper f = new MineSweeper(level);
        f.addNotify();      // creates the peer: now getInsets() knows the borders
        f.place(40, 10);    // high enough for level 3 on 256 lines
        f.show();
        new Thread(f).start();
    }
}

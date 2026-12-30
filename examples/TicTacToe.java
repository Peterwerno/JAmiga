/*
 * TicTacToe.java - JAmiga example: AWT window, mouse clicks, paint()
 *
 * Click a field to set your X; the Amiga answers with O (minimax, it
 * never loses). A click after the end starts a new game. The board
 * follows the size of the window.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;

public class TicTacToe extends Frame {
    /** The texts in the language of the user, examples/texte */
    static final Texte T = new Texte("TicTacToe");
    static final int CELL = 56;     // field size at the start
    final char[] board = new char[9];
    String status = T.get("start");
    boolean over;

    public TicTacToe() {
        super("TicTacToe");
        setBackground(Color.white);
        clear();
        addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) { System.exit(0); }
        });
        addMouseListener(new MouseAdapter() {
            public void mouseClicked(MouseEvent e) { click(e.getX(), e.getY()); }
        });
    }

    void clear() {
        for (int i = 0; i < 9; i++) board[i] = ' ';
        over = false;
        status = T.get("start");
    }

    // Board size from the inner window size: room for the status line below
    int cell() {
        Insets in = getInsets();
        int w = (getWidth() - in.left - in.right - 20) / 3;
        int h = (getHeight() - in.top - in.bottom - 40) / 3;
        return Math.max(12, Math.min(w, h));
    }
    int left() { return getInsets().left + (getWidth() - getInsets().left - getInsets().right - 3 * cell()) / 2; }
    int top() { return getInsets().top + 10; }

    void click(int x, int y) {
        if (over) { clear(); repaint(); return; }
        int cell = cell();
        int col = (x - left()) / cell, row = (y - top()) / cell;
        if (x < left() || y < top() || col > 2 || row > 2) return;
        int i = row * 3 + col;
        if (board[i] != ' ') return;
        board[i] = 'X';
        if (!finished()) {
            status = T.get("thinking");
            paintNow();
            board[bestMove()] = 'O';
            if (!finished()) status = T.get("yourTurn");
        }
        repaint();
    }

    void paintNow() {
        Graphics g = getGraphics();
        if (g != null) { paint(g); g.dispose(); }
    }

    boolean finished() {
        char w = winner();
        if (w == 'X') status = T.get("won");
        else if (w == 'O') status = T.get("lost");
        else if (full()) status = T.get("draw");
        else return false;
        over = true;
        return true;
    }

    static final int[][] LINES = {
        {0,1,2}, {3,4,5}, {6,7,8}, {0,3,6}, {1,4,7}, {2,5,8}, {0,4,8}, {2,4,6} };

    char winner() {
        for (int i = 0; i < LINES.length; i++) {
            char c = board[LINES[i][0]];
            if (c != ' ' && c == board[LINES[i][1]] && c == board[LINES[i][2]]) return c;
        }
        return ' ';
    }

    boolean full() {
        for (int i = 0; i < 9; i++) if (board[i] == ' ') return false;
        return true;
    }

    /**
     * Minimax with alpha-beta pruning: +10 Amiga wins, -10 player wins,
     * sooner is better. (Without pruning the reply to a first move into
     * the centre took minutes on a 14 MHz 68020.)
     */
    int score(boolean amiga, int depth, int alpha, int beta) {
        char w = winner();
        if (w == 'O') return 10 - depth;
        if (w == 'X') return depth - 10;
        if (full()) return 0;
        int best = amiga ? -100 : 100;
        for (int i = 0; i < 9 && alpha < beta; i++) {
            if (board[i] != ' ') continue;
            board[i] = amiga ? 'O' : 'X';
            int s = score(!amiga, depth + 1, alpha, beta);
            board[i] = ' ';
            if (amiga) { if (s > best) best = s; if (best > alpha) alpha = best; }
            else { if (s < best) best = s; if (best < beta) beta = best; }
        }
        return best;
    }

    int bestMove() {
        if (board[4] == ' ') return 4;   // the centre is always good (and saves time)
        int free = 0;
        for (int i = 0; i < 9; i++) if (board[i] == ' ') free++;
        if (free == 8) return 0;         // player took the centre: a corner
        int best = -1, bestScore = -100;
        for (int i = 0; i < 9; i++) {
            if (board[i] != ' ') continue;
            board[i] = 'O';
            int s = score(false, 1, -100, 100);
            board[i] = ' ';
            if (s > bestScore) { bestScore = s; best = i; }
        }
        return best;
    }

    public void update(Graphics g) { paint(g); }

    public void paint(Graphics g) {
        int l = left(), t = top(), c = cell(), m = c / 5;
        g.setColor(Color.white);
        java.awt.Insets in = getInsets();
        g.fillRect(in.left, in.top, getWidth() - in.left - in.right, getHeight() - in.top - in.bottom);
        g.setColor(Color.black);
        for (int i = 1; i < 3; i++) {
            g.drawLine(l + i * c, t, l + i * c, t + 3 * c);
            g.drawLine(l, t + i * c, l + 3 * c, t + i * c);
        }
        for (int i = 0; i < 9; i++) {
            int x = l + (i % 3) * c, y = t + (i / 3) * c;
            if (board[i] == 'X') {
                g.setColor(Color.blue);
                g.drawLine(x + m, y + m, x + c - m, y + c - m);
                g.drawLine(x + c - m, y + m, x + m, y + c - m);
            }
            else if (board[i] == 'O') {
                g.setColor(Color.red);
                g.drawOval(x + m, y + m, c - 2 * m, c - 2 * m);
            }
        }
        g.setColor(Color.black);
        g.drawString(status, in.left + 6, t + 3 * c + 16);
    }

    public static void main(String[] args) {
        TicTacToe f = new TicTacToe();
        // the inner size; the borders come on top
        f.addNotify();      // creates the peer: now getInsets() knows the borders
        Insets in = f.getInsets();
        // (fits a 256 line PAL Workbench)
        f.setBounds(40, 16, 3 * CELL + 120 + in.left + in.right, 3 * CELL + 40 + in.top + in.bottom);
        f.show();
    }
}

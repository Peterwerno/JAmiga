/*
 * TicTacToe.java - JAmiga example: AWT window, mouse clicks, paint()
 *
 * Click a field to set your X; the Amiga answers with O (minimax, it
 * never loses). A click after the end starts a new game.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.awt.*;
import java.awt.event.*;

public class TicTacToe extends Frame {
    static final int CELL = 60;
    final char[] board = new char[9];
    String status = "Du bist X - klick ein Feld";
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
        status = "Du bist X - klick ein Feld";
    }

    int left() { return getInsets().left + (getWidth() - getInsets().left - getInsets().right - 3 * CELL) / 2; }
    int top() { return getInsets().top + 10; }

    void click(int x, int y) {
        if (over) { clear(); repaint(); return; }
        int col = (x - left()) / CELL, row = (y - top()) / CELL;
        if (x < left() || y < top() || col > 2 || row > 2) return;
        int i = row * 3 + col;
        if (board[i] != ' ') return;
        board[i] = 'X';
        if (!finished()) {
            status = "Amiga denkt ...";
            paintNow();
            board[bestMove()] = 'O';
            if (!finished()) status = "Du bist dran";
        }
        repaint();
    }

    void paintNow() {
        Graphics g = getGraphics();
        if (g != null) { paint(g); g.dispose(); }
    }

    boolean finished() {
        char w = winner();
        if (w == 'X') status = "Du hast gewonnen! (Klick: neues Spiel)";
        else if (w == 'O') status = "Amiga gewinnt! (Klick: neues Spiel)";
        else if (full()) status = "Unentschieden (Klick: neues Spiel)";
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
        int l = left(), t = top();
        g.setColor(Color.white);
        java.awt.Insets in = getInsets();
        g.fillRect(in.left, in.top, getWidth() - in.left - in.right, getHeight() - in.top - in.bottom);
        g.setColor(Color.black);
        for (int i = 1; i < 3; i++) {
            g.drawLine(l + i * CELL, t, l + i * CELL, t + 3 * CELL);
            g.drawLine(l, t + i * CELL, l + 3 * CELL, t + i * CELL);
        }
        for (int i = 0; i < 9; i++) {
            int x = l + (i % 3) * CELL, y = t + (i / 3) * CELL;
            if (board[i] == 'X') {
                g.setColor(Color.blue);
                g.drawLine(x + 12, y + 12, x + CELL - 12, y + CELL - 12);
                g.drawLine(x + CELL - 12, y + 12, x + 12, y + CELL - 12);
            }
            else if (board[i] == 'O') {
                g.setColor(Color.red);
                g.drawOval(x + 10, y + 10, CELL - 20, CELL - 20);
            }
        }
        g.setColor(Color.black);
        g.drawString(status, getInsets().left + 6, t + 3 * CELL + 16);
    }

    public static void main(String[] args) {
        TicTacToe f = new TicTacToe();
        f.setBounds(40, 30, 3 * CELL + 120, 3 * CELL + 60);
        f.show();
    }
}

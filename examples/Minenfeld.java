/*
 * Minenfeld.java - JAmiga example: the rules of MineSweeper, without a window
 * (MineSweeper.java draws it, MinenfeldTest.java tests it)
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.util.Random;

public class Minenfeld {
    static final int LAEUFT = 0, GEWONNEN = 1, VERLOREN = 2;

    final int cols, rows, mines;
    final boolean[] mine, open, flag;
    final byte[] count;             // mines around each cell
    int state = LAEUFT, flags, exploded = -1;
    boolean laid;                   // the mines are laid on the first click
    private int closed;             // cells not open yet

    // Cells the last action changed, for the window to draw
    final int[] changed;
    int changes;

    public Minenfeld(int cols, int rows, int mines) {
        this.cols = cols;
        this.rows = rows;
        this.mines = mines;
        int n = cols * rows;
        mine = new boolean[n];
        open = new boolean[n];
        flag = new boolean[n];
        count = new byte[n];
        changed = new int[n];
        closed = n;
    }

    /**
     * Lays the mines at random, but not on or next to the given cell:
     * the first click always opens an area.
     */
    void lay(int first, Random random) {
        int fc = first % cols, fr = first / cols;
        int[] free = new int[cols * rows];
        int n = 0;
        for (int r = 0, i = 0; r < rows; r++)
            for (int c = 0; c < cols; c++, i++)
                if (c < fc - 1 || c > fc + 1 || r < fr - 1 || r > fr + 1) free[n++] = i;
        for (int m = 0; m < mines; m++) {
            int k = random.nextInt(n);
            layMine(free[k]);
            free[k] = free[--n];
        }
        laid = true;
    }

    void layMine(int i) {
        mine[i] = true;
        int c = i % cols, r = i / cols;
        for (int y = Math.max(0, r - 1); y <= r + 1 && y < rows; y++)
            for (int x = Math.max(0, c - 1); x <= c + 1 && x < cols; x++)
                count[y * cols + x]++;
    }

    /** Opens a cell, and the area around it if no mine is near */
    void openCell(int i) {
        changes = 0;
        if (state != LAEUFT || open[i] || flag[i]) return;
        reveal(i);
        finish();
    }

    /**
     * Click on an open number: opens its other neighbours when as many
     * flags as the number says are set around it.
     */
    void openAround(int i) {
        changes = 0;
        if (state != LAEUFT || !open[i] || count[i] == 0) return;
        int c = i % cols, r = i / cols, f = 0;
        for (int y = Math.max(0, r - 1); y <= r + 1 && y < rows; y++)
            for (int x = Math.max(0, c - 1); x <= c + 1 && x < cols; x++)
                if (flag[y * cols + x]) f++;
        if (f != count[i]) return;
        for (int y = Math.max(0, r - 1); y <= r + 1 && y < rows; y++)
            for (int x = Math.max(0, c - 1); x <= c + 1 && x < cols; x++) {
                int k = y * cols + x;
                if (!open[k] && !flag[k]) reveal(k);
            }
        finish();
    }

    void toggleFlag(int i) {
        changes = 0;
        if (state != LAEUFT || open[i]) return;
        flag[i] = !flag[i];
        flags += flag[i] ? 1 : -1;
        changed[changes++] = i;
    }

    // Flood fill without recursion: "changed" is also the list of work
    private void reveal(int i) {
        if (mine[i]) {
            if (exploded < 0) exploded = i;
            return;
        }
        int next = changes;
        show(i);
        while (next < changes) {
            int k = changed[next++];
            if (count[k] != 0) continue;
            int c = k % cols, r = k / cols;
            for (int y = Math.max(0, r - 1); y <= r + 1 && y < rows; y++)
                for (int x = Math.max(0, c - 1); x <= c + 1 && x < cols; x++) {
                    int j = y * cols + x;
                    if (!open[j] && !flag[j]) show(j);
                }
        }
    }

    private void show(int i) {
        open[i] = true;
        closed--;
        changed[changes++] = i;
    }

    // Lost: show all mines and wrong flags. Won: flag the remaining mines.
    private void finish() {
        if (exploded >= 0) {
            state = VERLOREN;
            for (int i = 0; i < mine.length; i++)
                if (mine[i] != flag[i]) changed[changes++] = i;
        }
        else if (closed == mines) {
            state = GEWONNEN;
            for (int i = 0; i < mine.length; i++)
                if (mine[i] && !flag[i]) {
                    flag[i] = true;
                    changed[changes++] = i;
                }
            flags = mines;
        }
    }
}

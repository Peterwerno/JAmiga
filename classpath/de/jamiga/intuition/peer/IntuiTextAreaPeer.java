/*
 * IntuiTextAreaPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/**
 * Draws a java.awt.TextArea. As in other AWTs, long lines are wrapped when
 * the area has no horizontal scroll bar.
 */
public class IntuiTextAreaPeer extends IntuiTextPeer implements TextAreaPeer {
    private static final int LEFT = 6, TOP = 3;
    /** Where each line on the screen starts in the text */
    private int[] starts = new int[16];
    private int lines;
    /** The width the lines were wrapped for, -1: not laid out yet */
    private int laidOut = -1;
    /** First line shown, first pixel shown */
    private int top, left;
    /** The widest line, for the horizontal scroll bar */
    private int widest;
    private final IntuiScroller vbar, hbar;

    public IntuiTextAreaPeer(TextArea target) {
        super(target);
        int v = target.getScrollbarVisibility();
        vbar = v == TextArea.SCROLLBARS_BOTH || v == TextArea.SCROLLBARS_VERTICAL_ONLY ? new IntuiScroller(true) : null;
        hbar = v == TextArea.SCROLLBARS_BOTH || v == TextArea.SCROLLBARS_HORIZONTAL_ONLY ? new IntuiScroller(false) : null;
    }

    /* ----- size ----- */

    /** A TextArea without rows or columns (0) gets the size it has in the JDK */
    public Dimension getPreferredSize(int rows, int cols) {
        if(rows <= 0) rows = 10;
        if(cols <= 0) cols = 60;
        return new Dimension(cols * fm.width('n') + 2 * LEFT + (vbar == null ? 0 : IntuiScroller.THICK_V),
                             rows * fm.height() + 2 * TOP + (hbar == null ? 0 : IntuiScroller.THICK_H));
    }

    public Dimension getMinimumSize(int rows, int cols) {
        return getPreferredSize(rows, cols);
    }

    public Dimension preferredSize(int rows, int cols) {
        return getPreferredSize(rows, cols);
    }

    public Dimension minimumSize(int rows, int cols) {
        return getPreferredSize(rows, cols);
    }

    public Dimension getPreferredSize() {
        TextArea t = (TextArea)component;
        return getPreferredSize(t.getRows(), t.getColumns());
    }

    /** Size of the frame around the text */
    private int frameWidth() {
        return getWidth() - (vbar == null ? 0 : IntuiScroller.THICK_V);
    }

    private int frameHeight() {
        return getHeight() - (hbar == null ? 0 : IntuiScroller.THICK_H);
    }

    private int rows() {
        return Math.max(1, (frameHeight() - 2 * TOP) / fm.height());
    }

    /* ----- lines ----- */

    /** Finds the line starts again, beginning with the line of a position */
    private void layout(int from) {
        int w = frameWidth() - 2 * LEFT, n = text.length();
        int line = 0;
        if(laidOut == w && lines > 0) {
            line = lineOf(Math.min(from, starts[lines - 1]));
            // a word can move back up to the line before when wrapping
            if(line > 0 && hbar == null) line--;
        }
        else widest = 0;
        laidOut = w;
        int pos = line == 0 ? 0 : starts[line];
        lines = line;
        // The characters from there on: charAt() of a StringBuffer is slow
        int off = pos;
        char[] chars = new char[n - off];
        text.getChars(off, n, chars, 0);
        int[] metrics = de.jamiga.intuition.Font.getDefaultMetrics();
        while(true) {
            if(lines == starts.length) {
                int[] s = new int[2 * lines];
                System.arraycopy(starts, 0, s, 0, lines);
                starts = s;
            }
            starts[lines++] = pos;
            int x = 0, space = -1, i = pos;
            boolean wrapped = false;
            for(; i < n; i++) {
                char c = chars[i - off];
                if(c == '\n') break;
                x += metrics[2 + (c < 256 ? c : de.jamiga.io.Latin.map(c))];
                if(hbar == null && x > w && i > pos) {
                    wrapped = true;
                    break;
                }
                if(c == ' ') space = i;
            }
            if(x > widest) widest = x;
            if(wrapped) pos = space >= pos ? space + 1 : i;
            else if(i < n) pos = i + 1;
            else break;
        }
    }

    /** The line a position is in */
    private int lineOf(int pos) {
        int a = 0, b = lines - 1;
        while(a < b) {
            int m = (a + b + 1) >> 1;
            if(starts[m] <= pos) a = m;
            else b = m - 1;
        }
        return a;
    }

    /** The end of a line, without its newline */
    private int endOf(int line) {
        if(line >= lines - 1) return text.length();
        int e = starts[line + 1];
        return e > starts[line] && text.charAt(e - 1) == '\n' ? e - 1 : e;
    }

    private String line(int line) {
        return text.substring(starts[line], endOf(line));
    }

    protected int lineStart(int pos) {
        return starts[lineOf(pos)];
    }

    protected int lineEnd(int pos) {
        return endOf(lineOf(pos));
    }

    protected int vertical(int pos, int d) {
        int l = lineOf(pos), t = l + d;
        if(t < 0 || t >= lines) return pos;
        int x = fm.width(text.substring(starts[l], pos));
        return indexIn(t, x);
    }

    /** The character of a line at a distance from its start */
    private int indexIn(int line, int x) {
        int i = starts[line], e = endOf(line);
        while(i < e) {
            int cw = fm.width(text.charAt(i));
            if(x < cw) break;
            x -= cw;
            i++;
        }
        // The end of a wrapped line is the start of the next one
        if(i == e && line < lines - 1 && e == starts[line + 1] && i > starts[line]) i--;
        return i;
    }

    protected void textChanged(int from) {
        // What is on the screen before this position stays
        for(int i = shownEnd.length; --i >= 0; ) if(shownEnd[i] >= from) shownEnd[i] = -2;
        if(getWidth() > 0) layout(from);
        else laidOut = -1;
    }

    /** Makes sure that the lines fit the size of the control */
    private void checkLayout() {
        if(laidOut != frameWidth() - 2 * LEFT) layout(0);
    }

    protected void enter(KeyEvent e) {
        e.consume();
        if(editable) replace("\n", getSelectionStart(), getSelectionEnd(), true);
    }

    /* ----- changes by the program ----- */

    public void insert(String s, int pos) {
        // The area scrolls along with text appended at the end
        replace(s, pos, pos, pos >= text.length());
    }

    public void insertText(String s, int pos) {
        insert(s, pos);
    }

    public void replaceRange(String s, int start, int end) {
        replace(s, start, end, false);
    }

    public void replaceText(String s, int start, int end) {
        replaceRange(s, start, end);
    }

    /* ----- drawing ----- */

    protected synchronized void showCaret() {
        if(getWidth() <= 0) return;
        checkLayout();
        int l = lineOf(caret), n = rows();
        if(l < top) top = l;
        else if(l >= top + n) top = l - n + 1;
        if(hbar != null) {
            int x = fm.width(text.substring(starts[l], caret)), w = laidOut;
            if(x < left) left = Math.max(0, x - w / 4);
            else if(x + fm.width('n') > left + w) left = x + fm.width('n') - w + w / 4;
        }
        if(!EventQueue.isDispatchThread()) {
            repaintAll();
            return;
        }
        redraw();
    }

    /**
     * What each row in sight shows: the text from shownStart to shownEnd
     * (-1: nothing, -2: not known) and the marks, from shownMark to
     * shownMarkEnd (the same: the cursor, -1: none)
     */
    private int[] shownStart = new int[0], shownEnd = shownStart, shownMark = shownStart, shownMarkEnd = shownStart;
    private int shownTop, shownLeft;

    /**
     * Notes what a row has to show
     *
     * @param row (int) the row on the screen
     * @param from (int) the start of the selection
     * @param to (int) its end
     * @param caretLine (int) the line with the cursor, -1 when not shown
     * @return false when it is on the screen already
     */
    private boolean look(int row, int from, int to, int caretLine) {
        int l = top + row, s = -1, e = -1, m = -1, me = -1;
        if(l < lines) {
            s = starts[l];
            e = endOf(l);
            if(l == caretLine) m = me = caret;
            else if(from < e && to > s) {
                m = from > s ? from : s;
                me = to < e ? to : e;
            }
        }
        if(shownStart[row] == s && shownEnd[row] == e && shownMark[row] == m && shownMarkEnd[row] == me) return false;
        shownStart[row] = s;
        shownEnd[row] = e;
        shownMark[row] = m;
        shownMarkEnd[row] = me;
        return true;
    }

    private int caretLine() {
        return focused && caret == anchor ? lineOf(caret) : -1;
    }

    private void limitTop() {
        if(top > lines - rows()) top = Math.max(0, lines - rows());
    }

    protected synchronized void drawPeer(IntuiWindowGfx g) {
        int n = rows(), w = frameWidth(), h = frameHeight();
        checkLayout();
        limitTop();
        ridge(g, 0, 0, w, h);
        setBars();
        if(vbar != null) vbar.draw(g);
        if(hbar != null) hbar.draw(g);
        if(shownStart.length != n) {
            shownStart = new int[n];
            shownEnd = new int[n];
            shownMark = new int[n];
            shownMarkEnd = new int[n];
        }
        shownTop = top;
        shownLeft = left;
        g.limit(4, 2, w - 8, h - 4);
        int from = getSelectionStart(), to = getSelectionEnd(), cl = caretLine();
        if(from == to) from = to = -1;
        for(int i = 0; i < n; i++) {
            look(i, from, to, cl);
            drawRow(g, i);
        }
        g.limit(0, 0, getWidth(), getHeight());
    }

    public void print(java.awt.Graphics graphics) {
        super.print(graphics);
        // This was not the window
        synchronized(this) {
            for(int i = 0; i < shownEnd.length; i++) shownEnd[i] = -2;
        }
    }

    /** Draws only the rows that have changed */
    protected synchronized void redraw() {
        int n = rows(), th = fm.height();
        checkLayout();
        if(shownStart.length != n || !component.isEnabled() || !EventQueue.isDispatchThread()) {
            super.redraw();
            return;
        }
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g == null) return;
        int w = frameWidth();
        limitTop();
        int d = top - shownTop, m = d < 0 ? n + d : n - d;
        boolean all = left != shownLeft;
        if(d != 0) {
            if(!all && m > 0 && g.scroll(d * th, 4, TOP, w - 8, n * th)) {
                moved(shownStart, d, m);
                moved(shownEnd, d, m);
                moved(shownMark, d, m);
                moved(shownMarkEnd, d, m);
                for(int i = d > 0 ? m : 0, e = d > 0 ? n : -d; i < e; i++) shownEnd[i] = -2;
            }
        }
        shownTop = top;
        shownLeft = left;
        int from = getSelectionStart(), to = getSelectionEnd(), cl = caretLine();
        if(from == to) from = to = -1;
        for(int i = 0; i < n; i++) {
            if(!look(i, from, to, cl) && !all) continue;
            g.begin(4, TOP + i * th, w - 8, th);
            drawRow(g, i);
            g.end();
        }
        setBars();
        if(vbar != null) vbar.redraw(g);
        if(hbar != null) hbar.redraw(g);
    }

    private static void moved(int[] a, int d, int m) {
        System.arraycopy(a, d > 0 ? d : 0, a, d > 0 ? 0 : -d, m);
    }

    private void drawRow(IntuiWindowGfx g, int row) {
        int a = shownStart[row], e = shownEnd[row], x = 0;
        if(a < 0) return;
        String s = text.substring(a, e);
        if(hbar != null) {
            // Only the characters in sight
            int[] cw = fm.widths(s);
            int i = 0, w = frameWidth() - 2 * LEFT;
            x = -left;
            while(i < cw.length && x + cw[i] <= 0) x += cw[i++];
            int k = i, xk = x;
            while(k < cw.length && xk < w) xk += cw[k++];
            s = s.substring(i, k);
            a += i;
        }
        drawPiece(g, s, a, LEFT + x, TOP + row * fm.height(), shownMark[row] >= 0);
    }

    private void setBars() {
        int w = frameWidth(), h = frameHeight();
        if(vbar != null) {
            vbar.setBounds(w, 0, IntuiScroller.THICK_V, h);
            vbar.block = Math.max(1, rows() - 1);
            vbar.setValues(top, rows(), 0, lines);
        }
        if(hbar != null) {
            hbar.setBounds(0, h, w, IntuiScroller.THICK_H);
            hbar.unit = fm.width('n');
            hbar.block = Math.max(1, laidOut / 2);
            hbar.setValues(left, laidOut, 0, Math.max(widest + fm.width('n'), left + laidOut));
        }
    }

    public synchronized int getIndexAtPoint(int x, int y) {
        checkLayout();
        // Above or below: the line outside, so that marking scrolls
        int l = top + (y < TOP ? -1 : (y - TOP) / fm.height());
        if(l > top + rows()) l = top + rows();
        if(l < 0) return 0;
        if(l >= lines) return text.length();
        return indexIn(l, x - LEFT + left);
    }

    public synchronized Rectangle getCharacterBounds(int pos) {
        if(pos < 0 || pos >= text.length()) return null;
        checkLayout();
        int l = lineOf(pos);
        return new Rectangle(LEFT - left + fm.width(text.substring(starts[l], pos)),
                             TOP + (l - top) * fm.height(),
                             fm.width(text.charAt(pos)), fm.height());
    }

    /* ----- scroll bars ----- */

    /** The scroll bar the mouse button went down on */
    private IntuiScroller active;

    private void scroll(int v) {
        if(active == vbar) top = v;
        else left = v;
        redraw();
    }

    protected synchronized boolean wheel(int rows) {
        if(vbar == null || active != null) return false;
        int v = vbar.limit(top + rows);
        if(v != top) {
            top = v;
            redraw();
        }
        return true;
    }

    protected synchronized void mousePressed(MouseEvent e) {
        int x = e.getX(), y = e.getY();
        active = vbar != null && vbar.contains(x, y) ? vbar : hbar != null && hbar.contains(x, y) ? hbar : null;
        if(active == null) super.mousePressed(e);
        else if((e.getModifiers() & InputEvent.BUTTON1_MASK) != 0) scroll(active.press(x, y));
    }

    protected synchronized void mouseDragged(MouseEvent e) {
        if(active == null) super.mouseDragged(e);
        else {
            int v = active.drag(e.getX(), e.getY());
            if(v != active.value) scroll(v);
        }
    }

    protected synchronized void mouseReleased(MouseEvent e) {
        if(active == null) super.mouseReleased(e);
        else {
            active.part = IntuiScroller.NONE;
            active = null;
            redraw();
        }
    }
}

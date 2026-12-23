/*
 * IntuiTextAreaPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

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

    public Dimension getPreferredSize(int rows, int cols) {
        return new Dimension(cols * IntuiFontMetrics.width('n') + 2 * LEFT + (vbar == null ? 0 : IntuiScroller.THICK_V),
                             rows * IntuiFontMetrics.height() + 2 * TOP + (hbar == null ? 0 : IntuiScroller.THICK_H));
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
        return getPreferredSize(t.getRows() > 0 ? t.getRows() : 8, t.getColumns() > 0 ? t.getColumns() : 40);
    }

    /** Size of the frame around the text */
    private int frameWidth() {
        return getWidth() - (vbar == null ? 0 : IntuiScroller.THICK_V);
    }

    private int frameHeight() {
        return getHeight() - (hbar == null ? 0 : IntuiScroller.THICK_H);
    }

    private int rows() {
        return Math.max(1, (frameHeight() - 2 * TOP) / IntuiFontMetrics.height());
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
                char c = text.charAt(i);
                if(c == '\n') break;
                x += IntuiFontMetrics.width(c);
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
        int x = IntuiFontMetrics.width(text.substring(starts[l], pos));
        return indexIn(t, x);
    }

    /** The character of a line at a distance from its start */
    private int indexIn(int line, int x) {
        int i = starts[line], e = endOf(line);
        while(i < e) {
            int cw = IntuiFontMetrics.width(text.charAt(i));
            if(x < cw) break;
            x -= cw;
            i++;
        }
        // The end of a wrapped line is the start of the next one
        if(i == e && line < lines - 1 && e == starts[line + 1] && i > starts[line]) i--;
        return i;
    }

    protected void textChanged(int from) {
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
            int x = IntuiFontMetrics.width(text.substring(starts[l], caret)), w = laidOut;
            if(x < left) left = Math.max(0, x - w / 4);
            else if(x + IntuiFontMetrics.width('n') > left + w) left = x + IntuiFontMetrics.width('n') - w + w / 4;
        }
        if(!EventQueue.isDispatchThread()) {
            repaintAll();
            return;
        }
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g != null) {
            drawText(g);
            drawBars(g);
        }
    }

    protected synchronized void drawPeer(IntuiWindowGfx g) {
        checkLayout();
        ridge(g, 0, 0, frameWidth(), frameHeight());
        drawText(g);
        drawBars(g);
        if(vbar != null && hbar != null)
            g.clearRect(frameWidth(), frameHeight(), IntuiScroller.THICK_V, IntuiScroller.THICK_H);
        ghostIfDisabled(g);
    }

    private void drawText(IntuiWindowGfx g) {
        int n = rows(), th = IntuiFontMetrics.height(), w = frameWidth(), h = frameHeight();
        if(top > lines - n) top = Math.max(0, lines - n);
        IntuiWindowGfx c = (IntuiWindowGfx)g.create();
        c.clipRect(4, 2, w - 8, h - 4);
        int cl = lineOf(caret);
        g.clearRect(4, 2, w - 8, TOP - 2);
        for(int i = 0; i < n; i++) {
            int l = top + i, y = TOP + i * th;
            g.clearRect(4, y, w - 8, th);
            if(l < lines) {
                // Only the characters in sight: a long line would need the
                // clip region for every call
                int a = starts[l], e = endOf(l), x = -left;
                while(a < e && x + IntuiFontMetrics.width(text.charAt(a)) <= 0) x += IntuiFontMetrics.width(text.charAt(a++));
                int b = a, xb = x;
                while(b < e && xb < w - 2 * LEFT) xb += IntuiFontMetrics.width(text.charAt(b++));
                drawPiece(c, text.substring(a, b), a, LEFT + x, y, l == cl);
            }
        }
        int y = TOP + n * th;
        if(y < h - 2) g.clearRect(4, y, w - 8, h - 2 - y);
    }

    private void drawBars(IntuiWindowGfx g) {
        int w = frameWidth(), h = frameHeight();
        if(vbar != null) {
            vbar.setBounds(w, 0, IntuiScroller.THICK_V, h);
            vbar.block = Math.max(1, rows() - 1);
            vbar.setValues(top, rows(), 0, lines);
            vbar.draw(g);
        }
        if(hbar != null) {
            hbar.setBounds(0, h, w, IntuiScroller.THICK_H);
            hbar.unit = IntuiFontMetrics.width('n');
            hbar.block = Math.max(1, laidOut / 2);
            hbar.setValues(left, laidOut, 0, Math.max(widest + IntuiFontMetrics.width('n'), left + laidOut));
            hbar.draw(g);
        }
    }

    public synchronized int getIndexAtPoint(int x, int y) {
        checkLayout();
        // Above or below: the line outside, so that marking scrolls
        int l = top + (y < TOP ? -1 : (y - TOP) / IntuiFontMetrics.height());
        if(l > top + rows()) l = top + rows();
        if(l < 0) return 0;
        if(l >= lines) return text.length();
        return indexIn(l, x - LEFT + left);
    }

    public synchronized Rectangle getCharacterBounds(int pos) {
        if(pos < 0 || pos >= text.length()) return null;
        checkLayout();
        int l = lineOf(pos);
        return new Rectangle(LEFT - left + IntuiFontMetrics.width(text.substring(starts[l], pos)),
                             TOP + (l - top) * IntuiFontMetrics.height(),
                             IntuiFontMetrics.width(text.charAt(pos)), IntuiFontMetrics.height());
    }

    /* ----- scroll bars ----- */

    /** The scroll bar the mouse button went down on */
    private IntuiScroller active;

    private void scroll(int v) {
        if(active == vbar) top = v;
        else left = v;
        redraw();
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

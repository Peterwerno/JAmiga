/*
 * IntuiTextPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;
import org.jamiga.intuition.Clip;

/**
 * Common part of TextField and TextArea: the text, the cursor, the marked
 * part and the keys. The subclasses draw the text and find the character
 * under the mouse pointer.
 */
public abstract class IntuiTextPeer extends IntuiControlPeer implements TextComponentPeer {
    protected final StringBuffer text = new StringBuffer();
    protected boolean editable;
    /** The cursor, and the other end of the marked part (the same if none) */
    protected int caret, anchor;
    private boolean marking;

    IntuiTextPeer(TextComponent target) {
        super(target);
        editable = target.isEditable();
        String s = target.getText();        // no peer yet: its own text
        if(s != null) text.append(s);
    }

    /** The text changed from this position on, and inserted characters follow */
    protected abstract void textChanged(int from);

    /** Scrolls to the cursor and draws the text */
    protected abstract void showCaret();

    /** Moves the cursor up or down */
    protected int vertical(int pos, int lines) {
        return pos;
    }

    /** The first and the last position of a line */
    protected int lineStart(int pos) {
        return 0;
    }

    protected int lineEnd(int pos) {
        return text.length();
    }

    /** Return was pressed */
    protected abstract void enter(KeyEvent e);

    public synchronized String getText() {
        return text.toString();
    }

    public synchronized void setText(String s) {
        if(s == null) s = "";
        if(s.equals(text.toString())) return;
        text.setLength(0);
        text.append(s);
        caret = anchor = 0;
        textChanged(0);
        showCaret();
        changed();
    }

    private void changed() {
        post(new TextEvent(component, TextEvent.TEXT_VALUE_CHANGED));
    }

    private int limit(int pos) {
        return pos < 0 ? 0 : Math.min(pos, text.length());
    }

    /** Puts a text in the place of another (insert, delete, replace) */
    protected synchronized void replace(String s, int start, int end, boolean moveCaret) {
        start = limit(start);
        end = Math.max(start, limit(end));
        int d = s.length() - (end - start);
        if(end > start) text.delete(start, end);
        text.insert(start, s);
        if(moveCaret) caret = start + s.length();
        else if(caret >= end) caret += d;
        else if(caret > start) caret = start;
        anchor = caret;
        textChanged(start);
        showCaret();
        changed();
    }

    public int getSelectionStart() {
        return Math.min(caret, anchor);
    }

    public int getSelectionEnd() {
        return Math.max(caret, anchor);
    }

    public synchronized void select(int start, int end) {
        anchor = limit(start);
        caret = Math.max(anchor, limit(end));
        showCaret();
    }

    public void setEditable(boolean editable) {
        this.editable = editable;
        redraw();
    }

    public int getCaretPosition() {
        return caret;
    }

    public synchronized void setCaretPosition(int pos) {
        caret = anchor = limit(pos);
        showCaret();
    }

    public long filterEvents(long filter) {
        return filter;
    }

    /* ----- input ----- */

    protected synchronized void mousePressed(MouseEvent e) {
        if((e.getModifiers() & InputEvent.BUTTON1_MASK) == 0) return;
        component.requestFocus();
        int i = getIndexAtPoint(e.getX(), e.getY());
        if(e.getClickCount() == 2) {
            // a double click marks the word
            int a = i, b = i;
            while(a > 0 && Character.isLetterOrDigit(text.charAt(a - 1))) a--;
            while(b < text.length() && Character.isLetterOrDigit(text.charAt(b))) b++;
            anchor = a;
            caret = b;
        }
        else {
            caret = i;
            if(!e.isShiftDown()) anchor = i;
            marking = true;
        }
        showCaret();
    }

    protected synchronized void mouseDragged(MouseEvent e) {
        if(!marking) return;
        int i = getIndexAtPoint(e.getX(), e.getY());
        if(i != caret) {
            caret = i;
            showCaret();
        }
    }

    protected void mouseReleased(MouseEvent e) {
        marking = false;
    }

    /** False for a password, which must not get into the clipboard */
    protected boolean canCopy() {
        return true;
    }

    /**
     * The keys for the clipboard: right Amiga (as on the Amiga) or control
     * with X, C, V, and A to mark everything
     */
    private boolean clipboardKey(int k) {
        boolean marked = caret != anchor;
        switch(k) {
            case KeyEvent.VK_C:
            case KeyEvent.VK_X:
                if(marked && canCopy()) {
                    int a = getSelectionStart(), b = getSelectionEnd();
                    Clip.write(text.substring(a, b));
                    if(k == KeyEvent.VK_X && editable) replace("", a, b, true);
                }
                return true;
            case KeyEvent.VK_V:
                String s = editable ? Clip.read() : null;
                if(s != null) replace(pasted(s), getSelectionStart(), getSelectionEnd(), true);
                return true;
            case KeyEvent.VK_A:
                select(0, text.length());
                return true;
        }
        return false;
    }

    /** What to insert when a text comes from the clipboard */
    protected String pasted(String s) {
        return s;
    }

    protected synchronized void keyPressed(KeyEvent e) {
        int k = e.getKeyCode(), pos = caret;
        if((e.isControlDown() || e.isMetaDown()) && !e.isAltDown() && clipboardKey(k)) {
            e.consume();
            return;
        }
        boolean shift = e.isShiftDown();
        switch(k) {
            case KeyEvent.VK_LEFT:
                pos = e.isControlDown() || e.isAltDown() ? lineStart(pos) : pos - 1;
                break;
            case KeyEvent.VK_RIGHT:
                pos = e.isControlDown() || e.isAltDown() ? lineEnd(pos) : pos + 1;
                break;
            case KeyEvent.VK_UP: pos = vertical(pos, -1); break;
            case KeyEvent.VK_DOWN: pos = vertical(pos, 1); break;
            case KeyEvent.VK_ENTER:
                enter(e);
                return;
            case KeyEvent.VK_BACK_SPACE:
            case KeyEvent.VK_DELETE:
                e.consume();
                if(!editable) return;
                if(caret != anchor) replace("", getSelectionStart(), getSelectionEnd(), true);
                else if(k == KeyEvent.VK_BACK_SPACE) {
                    if(caret > 0) replace("", caret - 1, caret, true);
                }
                else if(caret < text.length()) replace("", caret, caret + 1, true);
                return;
            default:
                return;
        }
        e.consume();
        pos = limit(pos);
        if(pos == caret && (shift || anchor == caret)) return;
        caret = pos;
        if(!shift) anchor = pos;
        showCaret();
    }

    protected void keyTyped(KeyEvent e) {
        char c = e.getKeyChar();
        if(c < 32 || (c >= 127 && c < 160) || c == KeyEvent.CHAR_UNDEFINED) return;
        if((e.getModifiers() & (InputEvent.CTRL_MASK | InputEvent.META_MASK)) != 0) return;
        if(!editable) return;
        replace(String.valueOf(c), getSelectionStart(), getSelectionEnd(), true);
        e.consume();
    }

    /**
     * Draws a piece of one line: the part before the marked text, the
     * marked text in the fill pen, and the rest; then the cursor
     *
     * @param s (String) the characters to show
     * @param from (int) the position of its first one in the text
     * @param x (int) where it starts
     * @param y (int) the top of the letters
     * @param caretHere (boolean) the cursor may be in (or after) this piece
     */
    protected void drawPiece(IntuiWindowGfx g, String s, int from, int x, int y, boolean caretHere) {
        int n = s.length(), th = IntuiFontMetrics.height(), pen = textPen(g);
        int a = Math.max(0, Math.min(n, getSelectionStart() - from));
        int b = Math.max(0, Math.min(n, getSelectionEnd() - from));
        if(a >= b) {
            if(n > 0) text(g, pen, s, x, y);
        }
        else {
            String m = s.substring(a, b);
            int xa = x + IntuiFontMetrics.width(s.substring(0, a)), xb = xa + IntuiFontMetrics.width(m);
            if(a > 0) text(g, pen, s.substring(0, a), x, y);
            fill(g, FILL, xa, y, xb - xa, th);
            text(g, FILLTEXT, m, xa, y);
            if(b < n) text(g, pen, s.substring(b), xb, y);
        }
        int c = caret - from;
        if(focused && caretHere && caret == anchor && c >= 0 && c <= n) {
            // The block cursor of the Amiga
            String under = c < n ? s.substring(c, c + 1) : " ";
            int xc = x + IntuiFontMetrics.width(s.substring(0, c));
            fill(g, FILL, xc, y, IntuiFontMetrics.width(under), th);
            text(g, FILLTEXT, under, xc, y);
        }
    }
}

/*
 * IntuiTextFieldPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/** Draws a java.awt.TextField, a string gadget of one line */
public class IntuiTextFieldPeer extends IntuiTextPeer implements TextFieldPeer {
    /** Frame and space beside and above the text */
    private static final int LEFT = 6, TOP = 3;
    /** The first character shown */
    private int first;
    private char echo;

    public IntuiTextFieldPeer(TextField target) {
        super(target);
        echo = target.getEchoChar();
    }

    public Dimension getPreferredSize(int columns) {
        return new Dimension(columns * IntuiFontMetrics.width('n') + 2 * LEFT, IntuiFontMetrics.height() + 2 * TOP);
    }

    public Dimension getMinimumSize(int columns) {
        return getPreferredSize(columns);
    }

    public Dimension preferredSize(int columns) {
        return getPreferredSize(columns);
    }

    public Dimension minimumSize(int columns) {
        return getPreferredSize(columns);
    }

    public Dimension getPreferredSize() {
        int c = ((TextField)component).getColumns();
        return getPreferredSize(c > 0 ? c : Math.max(8, text.length() + 1));
    }

    public void setEchoChar(char c) {
        echo = c;
        redraw();
    }

    public void setEchoCharacter(char c) {
        setEchoChar(c);
    }

    /** What the user sees: the text or the echo characters */
    private String shown() {
        if(echo == 0) return text.toString();
        char[] c = new char[text.length()];
        for(int i = 0; i < c.length; i++) c[i] = echo;
        return new String(c);
    }

    protected void textChanged(int from) {
    }

    protected boolean canCopy() {
        return echo == 0;
    }

    /** Only one line */
    protected String pasted(String s) {
        int i = s.indexOf('\n');
        return i < 0 ? s : s.substring(0, i);
    }

    protected void enter(KeyEvent e) {
        postAction(text.toString(), e.getModifiers());
        e.consume();
    }

    protected synchronized void showCaret() {
        redrawText();
    }

    private void redrawText() {
        if(!EventQueue.isDispatchThread()) {
            repaintAll();
            return;
        }
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g == null) return;
        if(!component.isEnabled()) {
            draw(g);
            return;
        }
        // only the inside of the frame
        g.begin(4, 2, getWidth() - 8, getHeight() - 4);
        drawText(g);
        g.end();
    }

    protected synchronized void drawPeer(IntuiWindowGfx g) {
        ridge(g, 0, 0, getWidth(), getHeight());
        drawText(g);
    }

    private void drawText(IntuiWindowGfx g) {
        String s = shown();
        int w = getWidth() - 2 * LEFT, h = getHeight(), n = s.length();
        int[] cw = IntuiFontMetrics.widths(s);
        // The cursor (and the space after the last character) stays visible
        if(first > n) first = n;
        if(caret < first) first = caret;
        int right = caret < n ? cw[caret] : IntuiFontMetrics.width(' ');
        for(int i = first; i < caret; i++) right += cw[i];
        while(first < caret && right > w) right -= cw[first++];
        int end = first, tw = 0;
        while(end < n) {
            tw += cw[end];
            if(tw > w) break;
            end++;
        }
        drawPiece(g, s.substring(first, end), first, LEFT, (h - IntuiFontMetrics.height()) / 2, true);
    }

    public synchronized int getIndexAtPoint(int x, int y) {
        String s = shown();
        int i = Math.min(first, s.length());
        x -= LEFT;
        if(x < 0) return Math.max(0, i - 1);        // scrolls while marking
        while(i < s.length()) {
            int cw = IntuiFontMetrics.width(s.charAt(i));
            if(x < cw) break;
            x -= cw;
            i++;
        }
        return i;
    }

    public synchronized Rectangle getCharacterBounds(int pos) {
        String s = shown();
        if(pos < first || pos >= s.length()) return null;
        return new Rectangle(LEFT + IntuiFontMetrics.width(s.substring(first, pos)),
                             (getHeight() - IntuiFontMetrics.height()) / 2,
                             IntuiFontMetrics.width(s.charAt(pos)), IntuiFontMetrics.height());
    }
}

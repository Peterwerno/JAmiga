/*
 * IntuiListPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.*;
import java.awt.event.*;
import java.awt.peer.*;

/** Draws a java.awt.List: rows of text with a scroll bar */
public class IntuiListPeer extends IntuiControlPeer implements ListPeer {
    /** Which rows are chosen, as long as the list or longer */
    private boolean[] chosen;
    private int count;
    private boolean multiple;
    /** The first row shown, and the row for the cursor keys */
    private int top, cursor;
    private final IntuiScroller bar = new IntuiScroller(true);

    public IntuiListPeer(List target) {
        super(target);
        count = target.getItemCount();
        chosen = new boolean[count + 8];
        multiple = target.isMultipleMode();
    }

    /* ----- rows ----- */

    private static int rowHeight() {
        return IntuiFontMetrics.height() + 1;
    }

    private int rows() {
        return Math.max(1, (getHeight() - 4) / rowHeight());
    }

    private void limitTop() {
        if(top > count - rows()) top = count - rows();
        if(top < 0) top = 0;
    }

    public synchronized void add(String item, int index) {
        if(index < 0 || index > count) index = count;
        if(count == chosen.length) {
            boolean[] c = new boolean[2 * count];
            System.arraycopy(chosen, 0, c, 0, count);
            chosen = c;
        }
        System.arraycopy(chosen, index, chosen, index + 1, count - index);
        chosen[index] = false;
        count++;
        repaintAll();
    }

    public void addItem(String item, int index) {
        add(item, index);
    }

    public synchronized void delItems(int start, int end) {
        if(end >= count) end = count - 1;
        if(start < 0 || start > end) return;
        System.arraycopy(chosen, end + 1, chosen, start, count - end - 1);
        count -= end - start + 1;
        for(int i = count; i < chosen.length; i++) chosen[i] = false;
        if(cursor >= count) cursor = Math.max(0, count - 1);
        repaintAll();
    }

    public void clear() {
        removeAll();
    }

    public synchronized void removeAll() {
        count = top = cursor = 0;
        chosen = new boolean[8];
        repaintAll();
    }

    public synchronized int[] getSelectedIndexes() {
        int n = 0;
        for(int i = 0; i < count; i++) if(chosen[i]) n++;
        int[] r = new int[n];
        for(int i = count; --i >= 0; ) if(chosen[i]) r[--n] = i;
        return r;
    }

    public synchronized void select(int index) {
        if(index < 0 || index >= count) return;
        if(!multiple) for(int i = 0; i < count; i++) chosen[i] = false;
        chosen[index] = true;
        cursor = index;
        show(index);
        redraw();
    }

    public synchronized void deselect(int index) {
        if(index < 0 || index >= count) return;
        chosen[index] = false;
        redraw();
    }

    /** Scrolls so that a row can be seen */
    private void show(int index) {
        if(index < top) top = index;
        else if(index >= top + rows()) top = index - rows() + 1;
    }

    public synchronized void makeVisible(int index) {
        show(index);
        redraw();
    }

    public synchronized void setMultipleMode(boolean multi) {
        multiple = multi;
        if(!multi) {
            // only one can stay chosen
            boolean found = false;
            for(int i = 0; i < count; i++) {
                if(found) chosen[i] = false;
                else found = chosen[i];
            }
        }
        redraw();
    }

    public void setMultipleSelections(boolean multi) {
        setMultipleMode(multi);
    }

    /* ----- size and drawing ----- */

    public Dimension getPreferredSize(int rows) {
        List l = (List)component;
        int w = 80;
        for(int i = l.getItemCount(); --i >= 0; ) w = Math.max(w, IntuiFontMetrics.width(l.getItem(i)));
        return new Dimension(w + 12 + IntuiScroller.THICK_V, rows * rowHeight() + 4);
    }

    public Dimension getMinimumSize(int rows) {
        return getPreferredSize(rows);
    }

    public Dimension preferredSize(int rows) {
        return getPreferredSize(rows);
    }

    public Dimension minimumSize(int rows) {
        return getPreferredSize(rows);
    }

    public Dimension getPreferredSize() {
        return getPreferredSize(((List)component).getRows());
    }

    protected synchronized void drawPeer(IntuiWindowGfx g) {
        int w = getWidth() - IntuiScroller.THICK_V, h = getHeight(), n = rows();
        limitTop();
        bevel(g, 0, 0, w, h, true);
        for(int i = 0; i < n; i++) drawRow(g, top + i, w);
        // the rest below the last row
        int y = 2 + n * rowHeight();
        if(y < h - 1) g.clearRect(2, y, w - 4, h - 1 - y);
        g.clearRect(2, 1, w - 4, 1);
        bar.setBounds(w, 0, IntuiScroller.THICK_V, h);
        bar.block = Math.max(1, n - 1);
        bar.setValues(top, n, 0, count);
        bar.draw(g);
        ghostIfDisabled(g);
    }

    private void drawRow(IntuiWindowGfx g, int i, int w) {
        int y = 2 + (i - top) * rowHeight(), h = rowHeight();
        if(y + h > getHeight() - 1) h = getHeight() - 1 - y;
        boolean on = i < count && chosen[i];
        if(on) fill(g, FILL, 2, y, w - 4, h);
        else g.clearRect(2, y, w - 4, h);
        if(i >= count || i >= ((List)component).getItemCount()) return;
        // Only as much text as fits
        String s = ((List)component).getItem(i);
        int len = s.length();
        while(len > 0 && IntuiFontMetrics.width(s) > w - 12) s = s.substring(0, --len);
        text(g, on ? FILLTEXT : textPen(g), s, 6, y);
        if(focused && i == cursor) {
            g.setPen(on ? FILLTEXT : textPen(g));
            g.fillRect(6, y + rowHeight() - 1, Math.max(8, IntuiFontMetrics.width(s)), 1);
        }
    }

    /* ----- input ----- */

    protected synchronized void mousePressed(MouseEvent e) {
        if((e.getModifiers() & InputEvent.BUTTON1_MASK) == 0) return;
        component.requestFocus();
        if(bar.contains(e.getX(), e.getY())) {
            scroll(bar.press(e.getX(), e.getY()));
            return;
        }
        int i = top + (e.getY() - 2) / rowHeight();
        if(i >= count || i >= top + rows()) return;
        if(e.getClickCount() == 2 && chosen[i]) open(e.getModifiers());
        else if(e.getClickCount() == 2 && multiple) {
            // the first click took the choice away: choose it again
            choose(i, true);
            open(e.getModifiers());
        }
        else choose(i, !multiple || !chosen[i]);
    }

    protected synchronized void mouseDragged(MouseEvent e) {
        if(bar.part == IntuiScroller.KNOB) {
            int v = bar.drag(e.getX(), e.getY());
            if(v != top) scroll(v);
        }
    }

    protected synchronized void mouseReleased(MouseEvent e) {
        if(bar.part == IntuiScroller.NONE) return;
        bar.part = IntuiScroller.NONE;
        redraw();
    }

    protected synchronized void keyPressed(KeyEvent e) {
        int k = e.getKeyCode(), i = cursor;
        if(count == 0) return;
        if(k == KeyEvent.VK_UP) i = e.isShiftDown() ? i - rows() + 1 : i - 1;
        else if(k == KeyEvent.VK_DOWN) i = e.isShiftDown() ? i + rows() - 1 : i + 1;
        else if(k == KeyEvent.VK_SPACE && multiple) {
            choose(i, !chosen[i]);
            e.consume();
            return;
        }
        else if(k == KeyEvent.VK_ENTER) {
            open(e.getModifiers());
            e.consume();
            return;
        }
        else return;
        e.consume();
        if(i < 0) i = 0;
        if(i >= count) i = count - 1;
        if(i == cursor && (multiple || chosen[i])) return;
        cursor = i;
        show(i);
        if(multiple) redraw();
        else choose(i, true);
    }

    private void scroll(int v) {
        top = v;
        redraw();
    }

    /** The user chose a row (or took the choice back) */
    private void choose(int i, boolean on) {
        cursor = i;
        if(!on) chosen[i] = false;
        else {
            if(chosen[i]) {
                redraw();
                return;
            }
            if(!multiple) for(int k = 0; k < count; k++) chosen[k] = false;
            chosen[i] = true;
        }
        redraw();
        post(new ItemEvent((List)component, ItemEvent.ITEM_STATE_CHANGED, new Integer(i),
                           on ? ItemEvent.SELECTED : ItemEvent.DESELECTED));
    }

    /** Double click or Return */
    private void open(int modifiers) {
        if(cursor < count && cursor < ((List)component).getItemCount())
            postAction(((List)component).getItem(cursor), modifiers & 0x0F);
    }
}

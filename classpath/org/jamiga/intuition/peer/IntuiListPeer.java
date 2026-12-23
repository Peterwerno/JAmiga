/*
 * IntuiListPeer.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import org.jamiga.intuition.DrawList;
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
        int[] s = target.getSelectedIndexes();
        for(int i = 0; i < s.length; i++) if(s[i] < count) chosen[cursor = s[i]] = true;
    }

    /* ----- rows ----- */

    private int rowHeight() {
        return fm.height() + 1;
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
        changed();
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
        changed();
    }

    public void clear() {
        removeAll();
    }

    public synchronized void removeAll() {
        count = top = cursor = 0;
        chosen = new boolean[8];
        changed();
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
        for(int i = l.getItemCount(); --i >= 0; ) w = Math.max(w, fm.width(l.getItem(i)));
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

    /** What each row in sight shows (see look()), and the first of them */
    private int[] shown = new int[0];     // -1: nothing, -2: not known
    private int shownTop;

    /** What a row has to show: its item, and how it is marked */
    private int look(int i) {
        if(i >= count || i >= ((List)component).getItemCount()) return -1;
        return i << 2 | (chosen[i] ? 1 : 0) | (focused && i == cursor ? 2 : 0);
    }

    protected synchronized void drawPeer(IntuiWindowGfx g) {
        int w = getWidth() - IntuiScroller.THICK_V, h = getHeight(), n = rows();
        limitTop();
        bevel(g, 0, 0, w, h, true);
        if(shown.length != n) shown = new int[n];
        shownTop = top;
        for(int i = 0; i < n; i++) drawRow(g, i, shown[i] = look(top + i), w);
        bar.setBounds(w, 0, IntuiScroller.THICK_V, h);
        bar.block = Math.max(1, n - 1);
        bar.setValues(top, n, 0, count);
        bar.draw(g);
    }

    /** Draws only the rows that have changed */
    protected synchronized void redraw() {
        int n = rows(), rh = rowHeight();
        if(shown.length != n || !component.isEnabled() || !EventQueue.isDispatchThread()) {
            super.redraw();
            return;
        }
        IntuiWindowGfx g = (IntuiWindowGfx)getGraphics();
        if(g == null) return;
        int w = getWidth() - IntuiScroller.THICK_V;
        limitTop();
        int d = top - shownTop, m = d < 0 ? n + d : n - d;
        if(d != 0 && m > 0 && g.scroll(d * rh, 2, 2, w - 4, n * rh)) {
            System.arraycopy(shown, d > 0 ? d : 0, shown, d > 0 ? 0 : -d, m);
            for(int i = d > 0 ? m : 0, e = d > 0 ? n : -d; i < e; i++) shown[i] = -2;
        }
        shownTop = top;
        for(int i = 0; i < n; i++) {
            int l = look(top + i);
            if(l == shown[i]) continue;
            shown[i] = l;
            g.begin(2, 2 + i * rh, w - 4, rh);
            drawRow(g, i, l, w);
            g.end();
        }
        bar.setValues(top, n, 0, count);
        bar.redraw(g);
    }

    /** The items have changed: nothing on the screen can stay */
    private void changed() {
        shown = new int[0];
        repaintAll();
    }

    private void drawRow(IntuiWindowGfx g, int row, int look, int w) {
        if(look < 0) return;
        int y = 2 + row * rowHeight(), h = rowHeight();
        boolean on = (look & 1) != 0;
        int pen = on ? FILLTEXT : textPen(g);
        String s = ((List)component).getItem(look >> 2);
        if(on) fill(g, FILL, 2, y, w - 4, Math.min(h, getHeight() - 1 - y));
        // Only as much text as fits
        g.label(pen, s, DrawList.FIT | ((look & 2) != 0 ? DrawList.UNDERLINE : 0), 1, 6, y, w - 12, h);
        if((look & 2) != 0 && s.length() == 0) fill(g, pen, 6, y + h - 1, 8, 1);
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

    protected synchronized boolean wheel(int rows) {
        if(count <= rows()) return false;
        int v = bar.limit(top + rows);
        if(v != top) scroll(v);
        return true;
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

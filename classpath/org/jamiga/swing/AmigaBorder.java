/*
 * AmigaBorder.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.swing;

import java.awt.*;
import javax.swing.*;
import javax.swing.border.*;
import javax.swing.plaf.*;
import javax.swing.text.JTextComponent;

/**
 * The bevels that gadgets have on the Workbench
 */
public class AmigaBorder extends AbstractBorder implements UIResource {
    /** Stands out / lies deeper / follows the button / a groove (string gadget) */
    static final int RAISED = 0, LOWERED = 1, BUTTON = 2, FIELD = 3;

    private final int type;
    private final int horizontal, vertical;

    /**
     * @param type (int) one of the constants
     * @param horizontal (int) space left and right, with the bevel
     * @param vertical (int) space above and below, with the bevel
     */
    AmigaBorder(int type, int horizontal, int vertical) {
        this.type = type;
        this.horizontal = horizontal;
        this.vertical = vertical;
    }

    public void paintBorder(Component c, Graphics g, int x, int y, int w, int h) {
        boolean raised = type != LOWERED;
        if(type == BUTTON && c instanceof AbstractButton) {
            ButtonModel m = ((AbstractButton)c).getModel();
            raised = !(m.isPressed() && m.isArmed()) && !m.isSelected();
        }
        bevel(g, x, y, w, h, raised);
        if(type == FIELD) bevel(g, x + 2, y + 1, w - 4, h - 2, false);
        else if(type == BUTTON && c instanceof JButton && c.isFocusOwner() && ((JButton)c).isFocusPainted()) {
            g.setColor(AmigaLookAndFeel.shadow);
            g.drawRect(x + 3, y + 2, w - 7, h - 5);
        }
    }

    static void bevel(Graphics g, int x, int y, int w, int h, boolean raised) {
        g.setColor(raised ? AmigaLookAndFeel.shine : AmigaLookAndFeel.shadow);
        g.fillRect(x, y, w - 1, 1);
        g.fillRect(x, y + 1, 1, h - 1);
        g.setColor(raised ? AmigaLookAndFeel.shadow : AmigaLookAndFeel.shine);
        g.fillRect(x + 1, y + h - 1, w - 1, 1);
        g.fillRect(x + w - 1, y, 1, h - 1);
    }

    public Insets getBorderInsets(Component c) {
        return getBorderInsets(c, new Insets(0, 0, 0, 0));
    }

    public Insets getBorderInsets(Component c, Insets i) {
        i.left = i.right = horizontal;
        i.top = i.bottom = vertical;
        Insets m = null;
        if(c instanceof AbstractButton) m = ((AbstractButton)c).getMargin();
        else if(c instanceof JTextComponent) m = ((JTextComponent)c).getMargin();
        if(m != null) {
            i.left += m.left;
            i.right += m.right;
            i.top += m.top;
            i.bottom += m.bottom;
        }
        return i;
    }

    public boolean isBorderOpaque() {
        return false;
    }
}

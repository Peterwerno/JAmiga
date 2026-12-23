/*
 * AmigaIcon.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.swing;

import java.awt.*;
import javax.swing.*;
import javax.swing.plaf.UIResource;

/**
 * The small pictures in check boxes, radio buttons and menus
 */
public class AmigaIcon implements Icon, UIResource {
    static final int CHECK = 0, RADIO = 1, MENU_CHECK = 2, MENU_RADIO = 3, ARROW = 4, NONE = 5, CLOSE = 6, FRAME = 7,
        ICONIFY = 8, MAXIMIZE = 9;

    private final int type;

    AmigaIcon(int type) {
        this.type = type;
    }

    private static final int[] WIDTH = { 17, 15, 9, 9, 6, 0, 10, 10, 10, 10 };
    private static final int[] HEIGHT = { 11, 9, 7, 7, 7, 0, 8, 8, 8, 8 };

    public int getIconWidth() {
        return WIDTH[type];
    }

    public int getIconHeight() {
        return HEIGHT[type];
    }

    public void paintIcon(Component c, Graphics g, int x, int y) {
        ButtonModel m = c instanceof AbstractButton ? ((AbstractButton)c).getModel() : null;
        boolean on = m != null && m.isSelected();
        boolean down = m != null && m.isPressed() && m.isArmed();
        Color ink = c.isEnabled() ? c.getForeground() : AmigaLookAndFeel.shadow;
        if(m != null && down && type >= MENU_CHECK) ink = AmigaLookAndFeel.fillText;
        switch(type) {
            case CHECK:
                AmigaBorder.bevel(g, x, y, 17, 11, !down);
                g.setColor(ink);
                if(on) tick(g, x + 4, y + 2);
                break;
            case RADIO:
                boolean raised = !down && !on;
                g.setColor(raised ? AmigaLookAndFeel.shine : AmigaLookAndFeel.shadow);
                g.fillRect(x + 3, y, 9, 1);
                g.fillRect(x + 1, y + 1, 2, 1);
                g.fillRect(x, y + 2, 1, 5);
                g.fillRect(x + 1, y + 7, 2, 1);
                g.setColor(raised ? AmigaLookAndFeel.shadow : AmigaLookAndFeel.shine);
                g.fillRect(x + 3, y + 8, 9, 1);
                g.fillRect(x + 12, y + 1, 2, 1);
                g.fillRect(x + 14, y + 2, 1, 5);
                g.fillRect(x + 12, y + 7, 2, 1);
                if(on) {
                    g.setColor(c.isEnabled() ? AmigaLookAndFeel.fill : AmigaLookAndFeel.shadow);
                    g.fillRect(x + 4, y + 2, 7, 5);
                    g.fillRect(x + 3, y + 3, 9, 3);
                }
                break;
            case MENU_CHECK:
                g.setColor(ink);
                if(on) tick(g, x, y);
                break;
            case MENU_RADIO:
                g.setColor(ink);
                if(on) {
                    g.fillRect(x + 2, y + 1, 5, 5);
                    g.fillRect(x + 1, y + 2, 7, 3);
                }
                break;
            case ARROW:
                g.setColor(ink);
                for(int i = 0; i < 3; i++) g.fillRect(x + i * 2, y + i, 2, 7 - 2 * i);
                break;
            case CLOSE:
                g.setColor(AmigaLookAndFeel.shadow);
                g.drawRect(x + 3, y + 1, 3, 5);
                break;
            case FRAME:
                AmigaBorder.bevel(g, x, y, 10, 8, true);
                break;
            case ICONIFY:
                g.setColor(AmigaLookAndFeel.shadow);
                g.drawRect(x, y, 9, 7);
                g.fillRect(x + 2, y + 4, 3, 2);
                break;
            case MAXIMIZE:
                g.setColor(AmigaLookAndFeel.shadow);
                g.drawRect(x, y, 9, 7);
                g.setColor(AmigaLookAndFeel.shine);
                g.fillRect(x + 1, y + 1, 5, 3);
                break;
        }
    }

    private static void tick(Graphics g, int x, int y) {
        for(int i = 0; i < 4; i++) g.fillRect(x + 7 - i, y + i, 2, 1);
        g.fillRect(x, y + 3, 2, 1);
        g.fillRect(x + 1, y + 4, 5, 1);
        g.fillRect(x + 2, y + 5, 3, 1);
        g.fillRect(x + 3, y + 6, 1, 1);
    }
}

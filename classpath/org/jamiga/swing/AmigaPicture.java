/*
 * AmigaPicture.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.swing;

import java.awt.*;
import javax.swing.*;
import javax.swing.plaf.UIResource;

/**
 * Pictures for trees, file choosers and message boxes. They are drawn for
 * pixels that are twice as high as wide, in the colours of the screen:
 * '#' dark, 'o' light, '*' the colour of selected things, '-' the text on it.
 */
class AmigaPicture implements Icon, UIResource {
    private static final String[] OPEN = {
        "#########",
        "#ooooooo#",
        "#o#####o#",
        "#ooooooo#",
        "#########"
    };
    private static final String[] CLOSED = {
        "#########",
        "#ooo#ooo#",
        "#o#####o#",
        "#ooo#ooo#",
        "#########"
    };
    private static final String[] DRAWER = {
        "..############..",
        ".#oooooooooooo#.",
        ".##############.",
        ".#************#.",
        ".#***oooooo***#.",
        ".#************#.",
        ".##############."
    };
    private static final String[] OPEN_DRAWER = {
        "..############..",
        ".#oooooooooooo#.",
        ".#oooooooooooo#.",
        "################",
        "#******oo******#",
        "#**************#",
        "################"
    };
    private static final String[] SHEET = {
        "...########.....",
        "...#oooooo##....",
        "...#o####ooo#...",
        "...#oooooooo#...",
        "...#o######o#...",
        "...#oooooooo#...",
        "...##########..."
    };
    private static final String[] DISK = {
        ".##############.",
        ".#**#oooooo#**#.",
        ".#**#oooooo#**#.",
        ".#************#.",
        ".#**########**#.",
        ".#**#oo#####**#.",
        ".##############."
    };
    private static final String[] COMPUTER = {
        "..############..",
        "..#**********#..",
        "..#**********#..",
        "..############..",
        "################",
        "#oooooooo##oo##.",
        "################"
    };
    private static final String[] UP = {
        ".......##.......",
        ".....######.....",
        "...##########...",
        "......####......",
        "......####......",
        "......#########.",
        "......#########."
    };
    private static final String[] NEW_DRAWER = {
        "..########..##..",
        ".#oooooooo######",
        ".#########..##..",
        ".#************#.",
        ".#***oooooo***#.",
        ".#************#.",
        ".##############."
    };
    private static final String[] HOME = {
        ".......##.......",
        "....###oo###....",
        ".###oooooooo###.",
        "..#oooooooooo#..",
        "..#ooo####ooo#..",
        "..#ooo####ooo#..",
        "..############.."
    };
    private static final String[] LIST = {
        "################",
        "#oooooooooooooo#",
        "#o###oooo####oo#",
        "#oooooooooooooo#",
        "#o#####oo###ooo#",
        "#oooooooooooooo#",
        "################"
    };
    private static final String[] INFORMATION = {
        "##############################",
        "#****************************#",
        "#************----************#",
        "#************----************#",
        "#****************************#",
        "#**********------************#",
        "#************----************#",
        "#************----************#",
        "#************----************#",
        "#************----************#",
        "#**********--------**********#",
        "#****************************#",
        "##############################"
    };
    private static final String[] QUESTION = {
        "##############################",
        "#****************************#",
        "#*********----------*********#",
        "#*******----******----*******#",
        "#*****************----*******#",
        "#***************----*********#",
        "#*************----***********#",
        "#************----************#",
        "#************----************#",
        "#****************************#",
        "#************----************#",
        "#****************************#",
        "##############################"
    };
    private static final String[] WARNING = {
        "##############################",
        "#****************************#",
        "#************----************#",
        "#************----************#",
        "#************----************#",
        "#************----************#",
        "#************----************#",
        "#************----************#",
        "#****************************#",
        "#************----************#",
        "#************----************#",
        "#****************************#",
        "##############################"
    };
    private static final String[] ERROR = {
        "##############################",
        "#****************************#",
        "#******----********----******#",
        "#********----****----********#",
        "#**********--------**********#",
        "#************----************#",
        "#**********--------**********#",
        "#********----****----********#",
        "#******----********----******#",
        "#****************************#",
        "##############################"
    };

    private final String[] rows;

    private AmigaPicture(String[] rows) {
        this.rows = rows;
    }

    /**
     * Returns the picture for an entry of the look and feel
     *
     * @param key (String) the name of the entry
     * @return the picture or null
     */
    static AmigaPicture find(String key) {
        String name = key.substring(key.indexOf('.') + 1);
        String[] r = null;
        if(name.equals("expandedIcon")) r = OPEN;
        else if(name.equals("collapsedIcon")) r = CLOSED;
        else if(name.equals("closedIcon") || name.equals("directoryIcon")) r = DRAWER;
        else if(name.equals("openIcon")) r = OPEN_DRAWER;
        else if(name.equals("leafIcon") || name.equals("fileIcon")) r = SHEET;
        else if(name.equals("hardDriveIcon") || name.equals("floppyDriveIcon")) r = DISK;
        else if(name.equals("computerIcon")) r = COMPUTER;
        else if(name.equals("upFolderIcon")) r = UP;
        else if(name.equals("newFolderIcon")) r = NEW_DRAWER;
        else if(name.equals("homeFolderIcon")) r = HOME;
        else if(name.equals("listViewIcon") || name.equals("detailsViewIcon")) r = LIST;
        else if(name.equals("informationIcon")) r = INFORMATION;
        else if(name.equals("questionIcon")) r = QUESTION;
        else if(name.equals("warningIcon")) r = WARNING;
        else if(name.equals("errorIcon")) r = ERROR;
        return r == null ? null : new AmigaPicture(r);
    }

    public int getIconWidth() {
        return rows[0].length();
    }

    public int getIconHeight() {
        return rows.length;
    }

    public void paintIcon(Component c, Graphics g, int x, int y) {
        int w = getIconWidth();
        // One colour after the other, so that the pen changes only a few times
        for(int k = 0; k < 4; k++) {
            char mark = "#o*-".charAt(k);
            g.setColor(k == 0 ? AmigaLookAndFeel.shadow : k == 1 ? AmigaLookAndFeel.shine : k == 2 ? AmigaLookAndFeel.fill : AmigaLookAndFeel.fillText);
            for(int i = 0; i < rows.length; i++) {
                String s = rows[i];
                for(int a = s.indexOf(mark); a >= 0; a = s.indexOf(mark, a)) {
                    int b = a + 1;
                    while(b < w && s.charAt(b) == mark) b++;
                    g.fillRect(x + a, y + i, b - a, 1);
                    a = b;
                }
            }
        }
    }
}

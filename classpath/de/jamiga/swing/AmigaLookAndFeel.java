/*
 * AmigaLookAndFeel.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import java.util.HashMap;
import javax.swing.*;
import javax.swing.border.*;
import javax.swing.plaf.*;
import javax.swing.plaf.basic.*;
import de.jamiga.intuition.BitMap;
import de.jamiga.intuition.Screen;

/**
 * Swing components that look like the gadgets of the Workbench. All colours
 * are the ones that the screen uses for its own gadgets, so four colours are
 * enough.
 */
public class AmigaLookAndFeel extends BasicLookAndFeel {
    /** The colours of the screen */
    static ColorUIResource text, shine, shadow, fill, fillText, background, disabled;

    private static final HashMap colours = new HashMap();
    private static final FontUIResource font = new FontUIResource("Dialog", Font.PLAIN, 12);

    public AmigaLookAndFeel() {
        if(text == null) init();
    }

    private static synchronized void init() {
        int[] pens = Screen.workbenchScreen.getDrawPens();
        int[] rgb = new int[256];
        BitMap.getScreenColours(rgb);
        shine = colour(rgb, pens[Screen.PEN_SHINE]);
        shadow = colour(rgb, pens[Screen.PEN_SHADOW]);
        fill = colour(rgb, pens[Screen.PEN_FILL]);
        fillText = colour(rgb, pens[Screen.PEN_FILLTEXT]);
        background = colour(rgb, pens[Screen.PEN_BACKGROUND]);
        text = colour(rgb, pens[Screen.PEN_TEXT]);
        disabled = disabledColour();
        put("background light track thumb buttonBackground borderLight inactiveBackground disabledBackground " +
            "floatingBackground dockingBackground swatchesDefaultRecentColor nonSelectionBackground " +
            "textBackground borderColor focusCellBackground inactiveTitleBackground", background);
        put("foreground caretForeground acceleratorForeground titleColor messageForeground textForeground " +
            "focusCellForeground inactiveTitleForeground floatingForeground dockingForeground", text);
        // (white and not black, to tell it from the rest with four colours)
        put("inactiveForeground disabledForeground disabledText disabledShadow", disabled);
        put("highlight buttonHighlight thumbHighlight borderHighlight trackHighlight", shine);
        put("shadow darkShadow buttonShadow buttonDarkShadow thumbShadow thumbDarkShadow borderShadow " +
            "borderDarkShadow focus gridColor hash draggingColor", shadow);
        put("selectionBackground activeTitleBackground selectionBorderColor selectBackground", fill);
        put("selectionForeground acceleratorSelectionForeground activeTitleForeground selectForeground", fillText);
    }

    /** White, or between text and background where white cannot be read (MorphOS: light grey windows) */
    private static ColorUIResource disabledColour() {
        if(brightness(shine) - brightness(background) >= 48) return shine;
        return new ColorUIResource((text.getRed() + background.getRed()) / 2,
                                   (text.getGreen() + background.getGreen()) / 2,
                                   (text.getBlue() + background.getBlue()) / 2);
    }

    private static int brightness(ColorUIResource c) {
        return (c.getRed() * 3 + c.getGreen() * 6 + c.getBlue()) / 10;
    }

    private static ColorUIResource colour(int[] rgb, int pen) {
        return new ColorUIResource(rgb[pen & 255] & 0xffffff);
    }

    private static void put(String names, Object value) {
        for(int end, i = 0; i < names.length(); i = end + 1) {
            end = names.indexOf(' ', i);
            if(end < 0) end = names.length();
            colours.put(names.substring(i, end), value);
        }
    }

    public String getName() {
        return "Amiga";
    }

    public String getID() {
        return "Amiga";
    }

    public String getDescription() {
        return "The look of the Workbench";
    }

    public boolean isNativeLookAndFeel() {
        return true;
    }

    public boolean isSupportedLookAndFeel() {
        return true;
    }

    public UIDefaults getDefaults() {
        UIDefaults d = new Table();
        initClassDefaults(d);
        initSystemColorDefaults(d);
        initComponentDefaults(d);
        return d;
    }

    protected void initClassDefaults(UIDefaults d) {
        super.initClassDefaults(d);
        // The basic one has no components at all
        d.put("FileChooserUI", "javax.swing.plaf.metal.MetalFileChooserUI");
        d.put("ColorChooserUI", "de.jamiga.swing.AmigaColorChooserUI");
    }

    protected void initSystemColorDefaults(UIDefaults d) {
        d.putDefaults(new Object[] {
            "activeCaption", fill, "activeCaptionBorder", background, "activeCaptionText", fillText,
            "control", background, "controlDkShadow", shadow, "controlHighlight", background,
            "controlLtHighlight", shine, "controlShadow", shadow, "controlText", text,
            "desktop", background, "inactiveCaption", background, "inactiveCaptionBorder", background,
            "inactiveCaptionText", text, "info", background, "infoText", text,
            "menu", background, "menuText", text, "scrollbar", background,
            "text", background, "textHighlight", fill, "textHighlightText", fillText,
            "textInactiveText", shadow, "textText", text,
            "window", background, "windowBorder", shadow, "windowText", text
        });
    }

    /** The table of the basic look and feel with other colours, borders and icons */
    private static class Table extends BasicDefaults {
        protected void addSection(String name, Object[] values) {
            for(int i = 0; i < values.length; i += 2) {
                Object v = values[i + 1];
                String key = ((String)values[i]);
                String suffix = key.substring(key.indexOf('.') + 1);
                if(v instanceof ColorUIResource) {
                    Object c = colours.get(suffix);
                    if(c != null) values[i + 1] = c;
                }
                else if(v instanceof FontUIResource) values[i + 1] = font;
            }
            Object[] more = more(name);
            if(more != null) putDefaults(more);
            // Those have none in the basic look and feel
            if(name.equals("Label") || name.endsWith("MenuItem") || name.equals("Menu")) put(name + ".disabledForeground", disabled);
            else if(name.endsWith("Button") || name.equals("CheckBox")) put(name + ".disabledText", disabled);
            super.addSection(name, values);
        }

        private static Object[] more(String name) {
            if(name.equals("Button")) return new Object[] { "Button.margin", new InsetsUIResource(1, 6, 1, 6), "Button.shadow", background };
            if(name.equals("ToggleButton")) return new Object[] {
                "ToggleButton.margin", new InsetsUIResource(1, 6, 1, 6), "ToggleButton.shadow", background };
            if(name.equals("Tree")) return pictures(new Object[] { "Tree.editorBorder", new AmigaBorder(AmigaBorder.LOWERED, 1, 1),
                "Tree.textBackground", background, "Tree.textForeground", text },
                "Tree.expandedIcon Tree.collapsedIcon Tree.openIcon Tree.closedIcon Tree.leafIcon");
            if(name.equals("FileChooser")) return pictures(new Object[0], "FileChooser.upFolderIcon FileChooser.newFolderIcon " +
                "FileChooser.homeFolderIcon FileChooser.listViewIcon FileChooser.detailsViewIcon");
            if(name.equals("FileView")) return pictures(new Object[0], "FileView.directoryIcon FileView.fileIcon FileView.computerIcon FileView.hardDriveIcon FileView.floppyDriveIcon");
            if(name.equals("OptionPane")) return pictures(new Object[0], "OptionPane.informationIcon OptionPane.questionIcon " +
                "OptionPane.warningIcon OptionPane.errorIcon");
            if(name.equals("ComboBox")) return new Object[] { "ComboBox.border", new AmigaBorder(AmigaBorder.RAISED, 2, 1) };
            if(name.equals("Spinner")) return new Object[] { "Spinner.border", new AmigaBorder(AmigaBorder.LOWERED, 2, 1) };
            if(name.equals("TableHeader")) return new Object[] { "TableHeader.cellBorder", new AmigaBorder(AmigaBorder.RAISED, 3, 1) };
            if(name.equals("TabbedPane")) return new Object[] { "TabbedPane.tabInsets", new InsetsUIResource(1, 4, 1, 4),
                "TabbedPane.selectedTabPadInsets", new InsetsUIResource(1, 2, 0, 1) };
            if(name.equals("ProgressBar")) return new Object[] { "ProgressBar.foreground", fill, "ProgressBar.background", background,
                "ProgressBar.selectionForeground", fillText, "ProgressBar.selectionBackground", text };
            if(name.equals("ScrollBar")) return new Object[] { "ScrollBar.width", new Integer(16) };
            return null;
        }

        /** Adds the pictures with these names to a list of names and values */
        private static Object[] pictures(Object[] list, String names) {
            java.util.StringTokenizer t = new java.util.StringTokenizer(names);
            Object[] all = new Object[list.length + 2 * t.countTokens()];
            System.arraycopy(list, 0, all, 0, list.length);
            for(int i = list.length; i < all.length; i += 2) {
                all[i] = t.nextToken();
                all[i + 1] = AmigaPicture.find((String)all[i]);
            }
            return all;
        }

        /** Our own border or icon, null: take the one of the table */
        protected Object own(String key) {
            if(key.equals("Button.border") || key.equals("ToggleButton.border")) return new AmigaBorder(AmigaBorder.BUTTON, 4, 2);
            if(key.endsWith("TextField.border") || key.equals("PasswordField.border"))
                return new AmigaBorder(AmigaBorder.FIELD, 5, 3);
            if(key.equals("ScrollPane.border") || key.equals("Table.scrollPaneBorder")) return new AmigaBorder(AmigaBorder.LOWERED, 1, 1);
            if(key.equals("PopupMenu.border") || key.equals("ToolTip.border") || key.equals("InternalFrame.border"))
                return new AmigaBorder(AmigaBorder.RAISED, 2, 2);
            if(key.equals("ProgressBar.border")) return new AmigaBorder(AmigaBorder.LOWERED, 1, 1);
            if(key.equals("CheckBox.icon")) return new AmigaIcon(AmigaIcon.CHECK);
            if(key.equals("RadioButton.icon")) return new AmigaIcon(AmigaIcon.RADIO);
            if(key.equals("CheckBoxMenuItem.checkIcon")) return new AmigaIcon(AmigaIcon.MENU_CHECK);
            if(key.equals("RadioButtonMenuItem.checkIcon")) return new AmigaIcon(AmigaIcon.MENU_RADIO);
            if(key.equals("Menu.arrowIcon")) return new AmigaIcon(AmigaIcon.ARROW);
            if(key.endsWith(".arrowIcon") || key.endsWith(".checkIcon")) return new AmigaIcon(AmigaIcon.NONE);
            if(key.equals("InternalFrame.closeIcon")) return new AmigaIcon(AmigaIcon.CLOSE);
            if(key.equals("InternalFrame.iconifyIcon")) return new AmigaIcon(AmigaIcon.ICONIFY);
            if(key.equals("InternalFrame.maximizeIcon")) return new AmigaIcon(AmigaIcon.MAXIMIZE);
            if(key.startsWith("InternalFrame.")) return new AmigaIcon(AmigaIcon.FRAME);
            return null;
        }
    }
}

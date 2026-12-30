/*
 * AmigaColorChooserUI.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.*;
import javax.swing.*;
import javax.swing.colorchooser.AbstractColorChooserPanel;
import javax.swing.colorchooser.ColorSelectionModel;
import javax.swing.event.ChangeEvent;
import javax.swing.event.ChangeListener;
import javax.swing.plaf.ComponentUI;
import javax.swing.plaf.basic.BasicColorChooserUI;

/**
 * A colour chooser that fits on a screen with 200 lines: a slider for each of
 * red, green and blue. The basic one is higher than any screen of the Amiga
 * chips and has a few hundred squares in colours that such a screen does not
 * have.
 */
public class AmigaColorChooserUI extends BasicColorChooserUI {
    public static ComponentUI createUI(JComponent c) {
        return new AmigaColorChooserUI();
    }

    protected AbstractColorChooserPanel[] createDefaultChoosers() {
        return new AbstractColorChooserPanel[] { new Sliders() };
    }

    protected void installPreviewPanel() {
        final JColorChooser c = chooser;
        JPanel p = new JPanel() {
            public void paintComponent(Graphics g) {
                int w = getWidth(), h = getHeight();
                AmigaBorder.bevel(g, 4, 2, w - 8, h - 4, false);
                g.setColor(c.getColor());
                g.fillRect(5, 3, w - 10, h - 6);
            }
        };
        p.setPreferredSize(new Dimension(200, 20));
        // (after setDragEnabled(true))
        p.addMouseListener(new java.awt.event.MouseAdapter() {
            public void mousePressed(java.awt.event.MouseEvent e) {
                if(c.getDragEnabled() && c.getTransferHandler() != null)
                    c.getTransferHandler().exportAsDrag(c, e, TransferHandler.COPY);
            }
        });
        c.setPreviewPanel(p);
        c.add(p, BorderLayout.CENTER);
    }

    private static class Sliders extends AbstractColorChooserPanel implements ChangeListener {
        private final JSlider[] slider = new JSlider[3];
        private final JLabel[] value = new JLabel[3];
        private boolean updating;

        public String getDisplayName() {
            return "RGB";
        }

        public Icon getSmallDisplayIcon() {
            return null;
        }

        public Icon getLargeDisplayIcon() {
            return null;
        }

        protected void buildChooser() {
            setLayout(new BorderLayout(4, 0));
            JPanel names = new JPanel(new GridLayout(3, 1)), sliders = new JPanel(new GridLayout(3, 1)), values = new JPanel(new GridLayout(3, 1));
            String[] keys = { "Red", "Green", "Blue" };
            for(int i = 0; i < 3; i++) {
                String s = UIManager.getString("ColorChooser.rgb" + keys[i] + "Text");
                names.add(new JLabel(s == null ? de.jamiga.io.Words.get(keys[i]) : s));
                sliders.add(slider[i] = new JSlider(0, 255));
                slider[i].addChangeListener(this);
                values.add(value[i] = new JLabel("000"));
            }
            add(names, BorderLayout.WEST);
            add(sliders, BorderLayout.CENTER);
            add(values, BorderLayout.EAST);
            updateChooser();
        }

        public void updateChooser() {
            Color c = getColorFromModel();
            int[] rgb = { c.getRed(), c.getGreen(), c.getBlue() };
            updating = true;
            for(int i = 0; i < 3; i++) {
                slider[i].setValue(rgb[i]);
                value[i].setText(String.valueOf(rgb[i]));
            }
            updating = false;
        }

        public void stateChanged(ChangeEvent e) {
            if(updating) return;
            ColorSelectionModel m = getColorSelectionModel();
            m.setSelectedColor(new Color(slider[0].getValue(), slider[1].getValue(), slider[2].getValue()));
        }
    }
}

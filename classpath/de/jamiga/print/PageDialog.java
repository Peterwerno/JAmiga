/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package de.jamiga.print;

import java.awt.Checkbox;
import java.awt.CheckboxGroup;
import java.awt.Choice;
import java.awt.Component;
import java.awt.Label;
import java.awt.TextField;
import java.awt.print.PageFormat;
import java.awt.print.Paper;
import javax.print.attribute.standard.MediaSizeName;

/** In which the user chooses the paper, how the page lies on it, and the margins */
final class PageDialog extends Form {
    private static final MediaSizeName[] PAPER = {
        MediaSizeName.ISO_A3, MediaSizeName.ISO_A4, MediaSizeName.ISO_A5, MediaSizeName.ISO_A6, MediaSizeName.ISO_B5,
        MediaSizeName.NA_LETTER, MediaSizeName.NA_LEGAL
    };
    private static final String[] NAMES = { "A3", "A4", "A5", "A6", "B5", "US Letter", "US Legal" };
    private static final double MM = 72 / 25.4;

    private final PageFormat page;
    private final Choice paper = new Choice();
    private final Checkbox[] way = new Checkbox[3];
    /** Left, right, top, bottom, of the page as it is read */
    private final TextField[] margins = new TextField[4];
    private final int[] old = new int[4];
    private PageFormat result;

    PageDialog(PageFormat p) {
        super(text("Page setup", "Seite einrichten"), text("OK", "OK"));
        page = (PageFormat)p.clone();
        double w = page.getPaper().getWidth(), h = page.getPaper().getHeight();
        int now = -1;
        for(int i = 0; i < PAPER.length; i++) {
            float[] s = Settings.points(PAPER[i]);
            if(Math.abs(s[0] - w) < 3 && Math.abs(s[1] - h) < 3) now = i;
            paper.add(NAMES[i]);
        }
        if(now < 0) {
            paper.add(Math.round(w / MM) + " x " + Math.round(h / MM) + " mm");
            now = PAPER.length;
        }
        paper.select(now);
        line(text("Paper:", "Papier:"), paper);
        CheckboxGroup g = new CheckboxGroup();
        String[] ways = { text("Landscape", "Quer"), text("Portrait", "Hoch"), text("Landscape, turned", "Quer, gedreht") };
        for(int i = 0; i < 3; i++) way[i] = new Checkbox(ways[i], g, i == page.getOrientation());
        line(text("Page:", "Seite:"), group(new Component[] { way[1], way[0], way[2] }));
        double[] m = { page.getImageableX(), page.getWidth() - page.getImageableX() - page.getImageableWidth(),
            page.getImageableY(), page.getHeight() - page.getImageableY() - page.getImageableHeight() };
        for(int i = 0; i < 4; i++) margins[i] = field("" + (old[i] = (int)Math.round(m[i] / MM)), 4);
        line(text("Margins (mm):", "R\u00E4nder (mm):"), group(new Component[] { new Label(text("Left", "Links")), margins[0], new Label(text("Right", "Rechts")), margins[1] }));
        line("", group(new Component[] { new Label(text("Top", "Oben")), margins[2], new Label(text("Bottom", "Unten")), margins[3] }));
    }

    boolean accept() {
        PageFormat f = (PageFormat)page.clone();
        int orientation = way[0].getState() ? 0 : way[1].getState() ? 1 : 2, k = paper.getSelectedIndex();
        boolean same = orientation == page.getOrientation();
        Paper p = f.getPaper();
        if(k < PAPER.length) {
            float[] s = Settings.points(PAPER[k]);
            if(Math.abs(p.getWidth() - s[0]) >= 3 || Math.abs(p.getHeight() - s[1]) >= 3) {
                p.setSize(s[0], s[1]);
                same = false;
            }
        }
        double[] m = new double[4];
        for(int i = 0; i < 4; i++) {
            int n = number(margins[i], -1);
            if(n < 0) {
                margins[i].setText("" + old[i]);
                margins[i].requestFocus();
                return false;
            }
            m[i] = n * MM;
            if(n != old[i]) same = false;
        }
        // (no rounding when nothing was changed)
        if(!same) {
            // From the page as it is read to the paper
            double[] b = orientation == 1 ? m : orientation == 0 ? new double[] { m[2], m[3], m[1], m[0] } : new double[] { m[3], m[2], m[0], m[1] };
            double w = p.getWidth() - b[0] - b[1], h = p.getHeight() - b[2] - b[3];
            if(w < 36 || h < 36) {
                for(int i = 0; i < 4; i++) margins[i].setText("" + old[i]);
                margins[0].requestFocus();
                return false;
            }
            p.setImageableArea(b[0], b[2], w, h);
            f.setPaper(p);
            f.setOrientation(orientation);
        }
        result = f;
        return true;
    }

    /** @return null: cancelled */
    PageFormat ask() {
        return show(-1, -1) ? result : null;
    }
}

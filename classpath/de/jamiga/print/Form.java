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

import java.awt.Button;
import java.awt.Component;
import java.awt.Container;
import java.awt.Dialog;
import java.awt.FlowLayout;
import java.awt.Frame;
import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Insets;
import java.awt.Label;
import java.awt.Panel;
import java.awt.TextField;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;
import java.util.Locale;

/** A dialog with lines of settings, and two buttons */
abstract class Form implements ActionListener {
    private static final boolean GERMAN = Locale.getDefault().getLanguage().equals("de");

    final Dialog dialog;
    private final Panel lines = new Panel(new GridBagLayout());
    private final Button yes, no;
    private int row;
    private boolean accepted;

    static String text(String english, String german) {
        return GERMAN ? german : english;
    }

    /** The window of the program that is in use */
    private static Frame owner() {
        Frame[] f = Frame.getFrames();
        Frame found = null;
        for(int i = 0; i < f.length; i++) if(f[i].isVisible()) {
            if(f[i].getFocusOwner() != null) return f[i];
            found = f[i];
        }
        return found == null ? new Frame() : found;
    }

    Form(String title, String button) {
        dialog = new Dialog(owner(), title, true);
        dialog.add(lines, "Center");
        Panel p = new Panel(new FlowLayout(FlowLayout.RIGHT));
        p.add(yes = new Button(button));
        p.add(no = new Button(text("Cancel", "Abbrechen")));
        dialog.add(p, "South");
        yes.addActionListener(this);
        no.addActionListener(this);
        dialog.addWindowListener(new WindowAdapter() {
            public void windowClosing(WindowEvent e) {
                dialog.setVisible(false);
            }
        });
    }

    void line(String label, Component what) {
        GridBagConstraints c = new GridBagConstraints();
        c.gridy = row++;
        c.insets = new Insets(3, 6, 3, 6);
        c.anchor = GridBagConstraints.WEST;
        c.gridx = 0;
        lines.add(new Label(label), c);
        c.gridx = 1;
        c.weightx = 1;
        c.fill = GridBagConstraints.HORIZONTAL;
        lines.add(what, c);
    }

    /** Side by side */
    static Container group(Component[] c) {
        Panel p = new Panel(new FlowLayout(FlowLayout.LEFT, 4, 0));
        for(int i = 0; i < c.length; i++) p.add(c[i]);
        return p;
    }

    TextField field(String s, int columns) {
        TextField t = new TextField(s, columns);
        t.addActionListener(this);
        return t;
    }

    static int number(TextField f, int otherwise) {
        try {
            return Integer.parseInt(f.getText().trim());
        }
        catch(NumberFormatException e) {
            return otherwise;
        }
    }

    /** Takes over what was entered. @return false: something is wrong, the dialog stays */
    abstract boolean accept();

    public void actionPerformed(ActionEvent e) {
        if(e.getSource() != no) {
            if(!accept()) return;
            accepted = true;
        }
        dialog.setVisible(false);
    }

    /** @param x where on the screen; less than 0: over the window of the program */
    boolean show(int x, int y) {
        dialog.pack();
        if(x >= 0 && y >= 0) dialog.setLocation(x, y);
        dialog.setVisible(true);
        dialog.dispose();
        return accepted;
    }

    final boolean isAccepted() {
        return accepted;
    }
}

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

import de.jamiga.io.Words;
import java.awt.Checkbox;
import java.awt.CheckboxGroup;
import java.awt.Choice;
import java.awt.Component;
import java.awt.FileDialog;
import java.awt.Frame;
import java.awt.Label;
import java.awt.TextField;
import java.io.File;
import javax.print.PrintService;
import javax.print.attribute.PrintRequestAttributeSet;
import javax.print.attribute.standard.Copies;
import javax.print.attribute.standard.Destination;
import javax.print.attribute.standard.PageRanges;
import javax.print.attribute.standard.SheetCollate;

/** In which the user chooses the printer (or a file), the pages and copies. Public for javax.print only. */
public final class PrintDialog extends Form {
    private final PrintService[] services;
    private final PrintRequestAttributeSet attributes;
    private final Choice where = new Choice();
    private final Checkbox all, some, collate;
    private final TextField from, to, copies;
    private int chosen;

    /** @param attributes what is chosen first, and in the end */
    public PrintDialog(PrintService[] services, int first, PrintRequestAttributeSet attributes) {
        super(Words.get("Print"), Words.get("Print"));
        this.services = services;
        this.attributes = attributes;
        for(int i = 0; i < services.length; i++) where.add(services[i].getName());
        where.add(Words.get("PDF file"));
        where.add(Words.get("PostScript file"));
        Destination d = (Destination)attributes.get(Destination.class);
        where.select(d == null ? first : services.length + (d.getURI().getPath().toLowerCase(java.util.Locale.ENGLISH).endsWith(".pdf") ? 0 : 1));
        line(Words.get("Printer:"), where);

        PageRanges r = (PageRanges)attributes.get(PageRanges.class);
        int[][] m = r == null ? null : r.getMembers();
        boolean known = m != null && m.length > 0 && m[m.length - 1][1] != Integer.MAX_VALUE;
        CheckboxGroup g = new CheckboxGroup();
        all = new Checkbox(Words.get("All"), g, !known || m[0][0] == 1);
        some = new Checkbox(Words.get("From"), g, !all.getState());
        from = field(known ? "" + m[0][0] : "1", 4);
        to = field(known ? "" + m[m.length - 1][1] : "", 4);
        line(Words.get("Pages:"), group(new Component[] { all, some, from, new Label(Words.get("to")), to }));

        Copies c = (Copies)attributes.get(Copies.class);
        copies = field(c == null ? "1" : "" + c.getValue(), 4);
        collate = new Checkbox(Words.get("Collate"), !SheetCollate.UNCOLLATED.equals(attributes.get(SheetCollate.class)));
        line(Words.get("Copies:"), group(new Component[] { copies, collate }));
    }

    boolean accept() {
        chosen = where.getSelectedIndex();
        int n = number(copies, 0), a = number(from, 1), b = number(to, Integer.MAX_VALUE);
        if(n < 1 || n > 999) {
            copies.setText("1");
            copies.requestFocus();
            return false;
        }
        if(some.getState() && (a < 1 || b < a)) {
            from.setText("1");
            from.requestFocus();
            return false;
        }
        if(chosen >= services.length) {
            String end = chosen == services.length ? ".pdf" : ".ps";
            FileDialog f = new FileDialog((Frame)dialog.getOwner(), Words.get("Print to file"), FileDialog.SAVE);
            Destination d = (Destination)attributes.get(Destination.class);
            File old = d != null && "file".equals(d.getURI().getScheme()) ? new File(d.getURI()) : null;
            if(old != null && old.getParent() != null) f.setDirectory(old.getParent());
            f.setFile(old != null && old.getName().toLowerCase(java.util.Locale.ENGLISH).endsWith(end) ? old.getName() : Words.get("Printout") + end);
            f.setVisible(true);
            String name = f.getFile(), directory = f.getDirectory();
            f.dispose();
            if(name == null) return false;
            // The end of the name decides what is written
            if(chosen == services.length ? !name.toLowerCase(java.util.Locale.ENGLISH).endsWith(end) : name.toLowerCase(java.util.Locale.ENGLISH).endsWith(".pdf")) name += end;
            attributes.add(new Destination(new File(directory, name).toURI()));
        }
        else attributes.remove(Destination.class);
        attributes.add(new Copies(n));
        attributes.add(collate.getState() ? SheetCollate.COLLATED : SheetCollate.UNCOLLATED);
        if(some.getState()) attributes.add(new PageRanges(a, b));
        else attributes.remove(PageRanges.class);
        return true;
    }

    /** @return the printer, or null: cancelled, or a file without a printer */
    public PrintService ask(int x, int y) {
        if(!show(x, y) || services.length == 0) return null;
        return services[chosen < services.length ? chosen : 0];
    }
}

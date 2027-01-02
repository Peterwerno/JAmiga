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

import javax.print.DocFlavor;
import javax.print.MultiDocPrintService;
import javax.print.PrintService;
import javax.print.PrintServiceLookup;
import javax.print.attribute.Attribute;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.PrintServiceAttribute;

/** Finds the printers of the Amiga. Public for javax.print only. */
public final class SystemPrinters extends PrintServiceLookup {
    /** null: does not matter */
    public static boolean fits(PrintService s, DocFlavor flavor, AttributeSet attributes) {
        if(flavor != null && !s.isDocFlavorSupported(flavor)) return false;
        if(attributes == null) return true;
        Attribute[] a = attributes.toArray();
        for(int i = 0; i < a.length; i++) {
            if(a[i] instanceof PrintServiceAttribute) {
                if(!a[i].equals(s.getAttribute((Class)a[i].getCategory()))) return false;
            }
            else if(!s.isAttributeCategorySupported(a[i].getCategory()) || !s.isAttributeValueSupported(a[i], flavor, attributes)) return false;
        }
        return true;
    }

    public PrintService[] getPrintServices() {
        Printers[] p = Printers.list();
        PrintService[] s = new PrintService[p.length];
        for(int i = 0; i < s.length; i++) s[i] = new AmigaPrinter(p[i]);
        return s;
    }

    public PrintService[] getPrintServices(DocFlavor flavor, AttributeSet attributes) {
        PrintService[] all = getPrintServices();
        int n = 0;
        for(int i = 0; i < all.length; i++) if(fits(all[i], flavor, attributes)) all[n++] = all[i];
        PrintService[] s = new PrintService[n];
        System.arraycopy(all, 0, s, 0, n);
        return s;
    }

    public MultiDocPrintService[] getMultiDocPrintServices(DocFlavor[] flavors, AttributeSet attributes) {
        return new MultiDocPrintService[0];
    }

    public PrintService getDefaultPrintService() {
        Printers[] p = Printers.list();
        return p.length == 0 ? null : new AmigaPrinter(p[0]);
    }
}

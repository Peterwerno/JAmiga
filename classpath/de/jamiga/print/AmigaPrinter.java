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
import javax.print.DocPrintJob;
import javax.print.PrintService;
import javax.print.ServiceUIFactory;
import javax.print.attribute.Attribute;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.AttributeSetUtilities;
import javax.print.attribute.HashPrintServiceAttributeSet;
import javax.print.attribute.PrintServiceAttribute;
import javax.print.attribute.PrintServiceAttributeSet;
import javax.print.attribute.standard.ColorSupported;
import javax.print.attribute.standard.PrinterIsAcceptingJobs;
import javax.print.attribute.standard.PrinterMakeAndModel;
import javax.print.attribute.standard.PrinterName;
import javax.print.event.PrintServiceAttributeListener;

/** A printer that is set up on the Amiga */
final class AmigaPrinter implements PrintService {
    final Printers printer;
    private final Abilities abilities;

    AmigaPrinter(Printers printer) {
        this.printer = printer;
        abilities = new Abilities(printer.isPostScript(), false, printer.paper);
    }

    public String getName() {
        return printer.name;
    }

    public DocPrintJob createPrintJob() {
        return new Job(this, null);
    }

    public PrintServiceAttributeSet getAttributes() {
        HashPrintServiceAttributeSet s = new HashPrintServiceAttributeSet();
        s.add(new PrinterName(printer.name, null));
        s.add(new PrinterMakeAndModel(printer.driver, null));
        s.add(PrinterIsAcceptingJobs.ACCEPTING_JOBS);
        s.add(ColorSupported.SUPPORTED);
        return AttributeSetUtilities.unmodifiableView(s);
    }

    public PrintServiceAttribute getAttribute(Class category) {
        if(category == null) throw new NullPointerException("category");
        if(!PrintServiceAttribute.class.isAssignableFrom(category)) throw new IllegalArgumentException("Not a PrintServiceAttribute");
        return (PrintServiceAttribute)getAttributes().get(category);
    }

    public DocFlavor[] getSupportedDocFlavors() {
        return abilities.flavors();
    }

    public boolean isDocFlavorSupported(DocFlavor flavor) {
        return abilities.supports(flavor);
    }

    public Class[] getSupportedAttributeCategories() {
        return abilities.categories();
    }

    public boolean isAttributeCategorySupported(Class category) {
        return abilities.supports(category);
    }

    public Object getDefaultAttributeValue(Class category) {
        return abilities.standard(category);
    }

    public Object getSupportedAttributeValues(Class category, DocFlavor flavor, AttributeSet attributes) {
        return abilities.values(category, flavor, attributes);
    }

    public boolean isAttributeValueSupported(Attribute value, DocFlavor flavor, AttributeSet attributes) {
        return abilities.supports(value, flavor, attributes);
    }

    public AttributeSet getUnsupportedAttributes(DocFlavor flavor, AttributeSet attributes) {
        return abilities.unsupported(flavor, attributes);
    }

    public ServiceUIFactory getServiceUIFactory() {
        return null;
    }

    // (what these attributes tell does not change)

    public void addPrintServiceAttributeListener(PrintServiceAttributeListener listener) {
    }

    public void removePrintServiceAttributeListener(PrintServiceAttributeListener listener) {
    }

    public boolean equals(Object o) {
        return o instanceof AmigaPrinter && ((AmigaPrinter)o).printer.unit == printer.unit && ((AmigaPrinter)o).printer.name.equals(printer.name);
    }

    public int hashCode() {
        return printer.name.hashCode() + printer.unit;
    }

    public String toString() {
        return "Amiga Printer : " + printer.name;
    }
}

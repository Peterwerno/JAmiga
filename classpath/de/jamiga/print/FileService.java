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

import java.io.OutputStream;
import javax.print.DocFlavor;
import javax.print.DocPrintJob;
import javax.print.ServiceUIFactory;
import javax.print.StreamPrintService;
import javax.print.StreamPrintServiceFactory;
import javax.print.attribute.Attribute;
import javax.print.attribute.AttributeSet;
import javax.print.attribute.HashPrintServiceAttributeSet;
import javax.print.attribute.PrintServiceAttribute;
import javax.print.attribute.PrintServiceAttributeSet;
import javax.print.event.PrintServiceAttributeListener;

/** Prints to a stream, as PostScript or PDF. Public for javax.print only. */
public final class FileService extends StreamPrintService {
    private static final String TYPE_PS = "application/postscript", TYPE_PDF = "application/pdf";

    public static final class PostScript extends StreamPrintServiceFactory {
        public String getOutputFormat() {
            return TYPE_PS;
        }

        public DocFlavor[] getSupportedDocFlavors() {
            return new Abilities(false, true, Printers.usualPaper()).flavors();
        }

        public StreamPrintService getPrintService(OutputStream out) {
            return new FileService(out, TYPE_PS);
        }
    }

    public static final class PDF extends StreamPrintServiceFactory {
        public String getOutputFormat() {
            return TYPE_PDF;
        }

        public DocFlavor[] getSupportedDocFlavors() {
            return new Abilities(false, true, Printers.usualPaper()).flavors();
        }

        public StreamPrintService getPrintService(OutputStream out) {
            return new FileService(out, TYPE_PDF);
        }
    }

    private final String type;
    private final Abilities abilities = new Abilities(false, true, Printers.usualPaper());

    private FileService(OutputStream out, String type) {
        super(out);
        this.type = type;
    }

    boolean isPdf() {
        return type == TYPE_PDF;
    }

    public String getOutputFormat() {
        return type;
    }

    public String getName() {
        return isPdf() ? "PDF output" : "Postscript output";
    }

    public DocPrintJob createPrintJob() {
        return new Job(this, null);
    }

    public PrintServiceAttributeSet getAttributes() {
        return new HashPrintServiceAttributeSet();
    }

    public PrintServiceAttribute getAttribute(Class category) {
        if(category == null) throw new NullPointerException("category");
        if(!PrintServiceAttribute.class.isAssignableFrom(category)) throw new IllegalArgumentException("Not a PrintServiceAttribute");
        return null;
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

    public void addPrintServiceAttributeListener(PrintServiceAttributeListener listener) {
    }

    public void removePrintServiceAttributeListener(PrintServiceAttributeListener listener) {
    }

    public String toString() {
        return getName();
    }
}

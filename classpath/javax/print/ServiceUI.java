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

package javax.print;

import de.jamiga.print.PrintDialog;
import java.awt.GraphicsConfiguration;
import java.awt.GraphicsEnvironment;
import java.awt.HeadlessException;
import javax.print.attribute.PrintRequestAttributeSet;

/** The dialog in which the user chooses a printer and how to print */
public class ServiceUI {
    public ServiceUI() {
    }

    /** @return the printer, or null: the user does not want to print */
    public static PrintService printDialog(GraphicsConfiguration gc, int x, int y, PrintService[] services,
            PrintService defaultService, DocFlavor flavor, PrintRequestAttributeSet attributes) throws HeadlessException {
        if(GraphicsEnvironment.isHeadless()) throw new HeadlessException();
        if(services == null || services.length == 0) throw new IllegalArgumentException("services must be non-null and non-empty");
        if(attributes == null) throw new IllegalArgumentException("attributes must be non-null");
        int first = 0;
        if(defaultService != null) {
            while(first < services.length && !services[first].equals(defaultService)) first++;
            if(first == services.length) throw new IllegalArgumentException("services must contain defaultService");
        }
        return new PrintDialog(services, first, attributes).ask(x, y);
    }
}

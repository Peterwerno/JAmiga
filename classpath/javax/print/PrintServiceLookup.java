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

import de.jamiga.print.SystemPrinters;
import gnu.classpath.ServiceFactory;
import java.util.Iterator;
import java.util.Vector;
import javax.print.attribute.AttributeSet;

/** Finds printers: those of the Amiga, and what programs have registered */
public abstract class PrintServiceLookup {
    /** What finds printers; the first is that of the Amiga */
    private static Vector lookups;
    private static final Vector services = new Vector();

    public PrintServiceLookup() {
    }

    private static synchronized Vector lookups() {
        if(lookups == null) {
            lookups = new Vector();
            lookups.addElement(new SystemPrinters());
            for(Iterator i = ServiceFactory.lookupProviders(PrintServiceLookup.class); i.hasNext(); ) lookups.addElement(i.next());
        }
        return (Vector)lookups.clone();
    }

    private static void addAll(Vector to, Object[] what) {
        if(what != null) for(int i = 0; i < what.length; i++) if(what[i] != null && !to.contains(what[i])) to.addElement(what[i]);
    }

    public static final PrintService[] lookupPrintServices(DocFlavor flavor, AttributeSet attributes) {
        Vector found = new Vector(), l = lookups();
        for(int i = 0; i < l.size(); i++) try {
            PrintServiceLookup p = (PrintServiceLookup)l.elementAt(i);
            addAll(found, flavor == null && attributes == null ? p.getPrintServices() : p.getPrintServices(flavor, attributes));
        }
        catch(Exception e) {
        }
        Vector own = (Vector)services.clone();
        for(int i = 0; i < own.size(); i++) {
            PrintService s = (PrintService)own.elementAt(i);
            if(SystemPrinters.fits(s, flavor, attributes) && !found.contains(s)) found.addElement(s);
        }
        PrintService[] result = new PrintService[found.size()];
        found.copyInto(result);
        return result;
    }

    public static final MultiDocPrintService[] lookupMultiDocPrintServices(DocFlavor[] flavors, AttributeSet attributes) {
        Vector found = new Vector(), l = lookups();
        for(int i = 0; i < l.size(); i++) try {
            addAll(found, ((PrintServiceLookup)l.elementAt(i)).getMultiDocPrintServices(flavors, attributes));
        }
        catch(Exception e) {
        }
        Vector own = (Vector)services.clone();
        for(int i = 0; i < own.size(); i++) {
            PrintService s = (PrintService)own.elementAt(i);
            boolean fits = s instanceof MultiDocPrintService && !found.contains(s);
            for(int k = 0; fits && flavors != null && k < flavors.length; k++) fits = SystemPrinters.fits(s, flavors[k], null);
            if(fits && SystemPrinters.fits(s, null, attributes)) found.addElement(s);
        }
        MultiDocPrintService[] result = new MultiDocPrintService[found.size()];
        found.copyInto(result);
        return result;
    }

    /** The one that javax.print.defaultPrinter names, or the first of the Amiga */
    public static final PrintService lookupDefaultPrintService() {
        String name = System.getProperty("javax.print.defaultPrinter");
        if(name != null) {
            PrintService[] all = lookupPrintServices(null, null);
            for(int i = 0; i < all.length; i++) if(all[i].getName().equals(name)) return all[i];
        }
        Vector l = lookups();
        for(int i = 0; i < l.size(); i++) try {
            PrintService s = ((PrintServiceLookup)l.elementAt(i)).getDefaultPrintService();
            if(s != null) return s;
        }
        catch(Exception e) {
        }
        return null;
    }

    public static boolean registerServiceProvider(PrintServiceLookup lookup) {
        Vector l = lookups();
        for(int i = 0; i < l.size(); i++) if(l.elementAt(i).getClass() == lookup.getClass()) return false;
        synchronized(PrintServiceLookup.class) {
            lookups.addElement(lookup);
        }
        return true;
    }

    public static boolean registerService(PrintService service) {
        if(service == null || service instanceof StreamPrintService) return false;
        synchronized(services) {
            if(services.contains(service)) return false;
            services.addElement(service);
        }
        return true;
    }

    public abstract PrintService[] getPrintServices(DocFlavor flavor, AttributeSet attributes);

    public abstract PrintService[] getPrintServices();

    public abstract MultiDocPrintService[] getMultiDocPrintServices(DocFlavor[] flavors, AttributeSet attributes);

    public abstract PrintService getDefaultPrintService();
}

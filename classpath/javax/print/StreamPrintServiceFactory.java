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

import de.jamiga.print.FileService;
import gnu.classpath.ServiceFactory;
import java.io.OutputStream;
import java.util.Iterator;
import java.util.Vector;

/** Makes "printers" that write to a stream */
public abstract class StreamPrintServiceFactory {
    public StreamPrintServiceFactory() {
    }

    /**
     * @param flavor what they have to print, or null
     * @param outputMimeType what they have to write, or null
     */
    public static StreamPrintServiceFactory[] lookupStreamPrintServiceFactories(DocFlavor flavor, String outputMimeType) {
        Vector all = new Vector(), found = new Vector();
        all.addElement(new FileService.PostScript());
        all.addElement(new FileService.PDF());
        for(Iterator i = ServiceFactory.lookupProviders(StreamPrintServiceFactory.class); i.hasNext(); ) all.addElement(i.next());
        for(int i = 0; i < all.size(); i++) {
            StreamPrintServiceFactory f = (StreamPrintServiceFactory)all.elementAt(i);
            if((outputMimeType == null || outputMimeType.equalsIgnoreCase(f.getOutputFormat())) && (flavor == null || f.isSupported(flavor)))
                found.addElement(f);
        }
        StreamPrintServiceFactory[] result = new StreamPrintServiceFactory[found.size()];
        found.copyInto(result);
        return result;
    }

    private boolean isSupported(DocFlavor flavor) {
        DocFlavor[] f = getSupportedDocFlavors();
        for(int i = 0; i < f.length; i++) if(f[i].equals(flavor)) return true;
        return false;
    }

    public abstract String getOutputFormat();

    public abstract DocFlavor[] getSupportedDocFlavors();

    public abstract StreamPrintService getPrintService(OutputStream out);
}

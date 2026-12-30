/*
 * TextData.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package de.jamiga.swing;

import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.awt.datatransfer.UnsupportedFlavorException;
import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.StringReader;

/**
 * A text in all the ways that programs may ask for.
 */
class TextData implements Transferable {
    private final String plain, html;

    /** (without HTML: null) */
    TextData(String plain, String html) {
        this.plain = plain;
        this.html = html;
    }

    private static DataFlavor[] flavors;

    private static synchronized DataFlavor[] all() {
        if(flavors == null)
            flavors = new DataFlavor[] {
                new DataFlavor("text/html; class=java.lang.String", null),
                new DataFlavor("text/html; class=java.io.Reader", null),
                new DataFlavor("text/html; charset=unicode; class=java.io.InputStream", null),
                new DataFlavor("text/plain; class=java.lang.String", null),
                new DataFlavor("text/plain; class=java.io.Reader", null),
                new DataFlavor("text/plain; charset=unicode; class=java.io.InputStream", null),
                new DataFlavor(DataFlavor.javaJVMLocalObjectMimeType + "; class=java.lang.String", null),
                DataFlavor.stringFlavor
            };
        return flavors;
    }

    public DataFlavor[] getTransferDataFlavors() {
        int from = html == null ? 3 : 0;
        DataFlavor[] f = new DataFlavor[all().length - from];
        System.arraycopy(all(), from, f, 0, f.length);
        return f;
    }

    public boolean isDataFlavorSupported(DataFlavor f) {
        DataFlavor[] all = getTransferDataFlavors();
        for(int i = 0; i < all.length; i++)
            if(all[i].equals(f)) return true;
        return false;
    }

    public Object getTransferData(DataFlavor f) throws UnsupportedFlavorException, IOException {
        if(!isDataFlavorSupported(f)) throw new UnsupportedFlavorException(f);
        String s = "html".equals(f.getSubType()) ? html : plain;
        if(f.isRepresentationClassReader()) return new StringReader(s);
        if(f.isRepresentationClassInputStream()) return new ByteArrayInputStream(s.getBytes("UTF-16"));
        return s;
    }
}

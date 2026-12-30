/*
 * StringSelection.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package java.awt.datatransfer;

import java.io.IOException;
import java.io.StringReader;

/**
 * A text for the clipboard or drag and drop.
 */
public class StringSelection implements Transferable, ClipboardOwner {
    private final String data;

    public StringSelection(String data) {
        this.data = data;
    }

    public DataFlavor[] getTransferDataFlavors() {
        return new DataFlavor[] { DataFlavor.stringFlavor, DataFlavor.plainTextFlavor };
    }

    public boolean isDataFlavorSupported(DataFlavor flavor) {
        return DataFlavor.stringFlavor.equals(flavor) || DataFlavor.plainTextFlavor.equals(flavor);
    }

    public Object getTransferData(DataFlavor flavor) throws UnsupportedFlavorException, IOException {
        if(DataFlavor.stringFlavor.equals(flavor)) return data;
        // (a Reader, though the flavor promises a stream: as the JDK does)
        if(DataFlavor.plainTextFlavor.equals(flavor)) return new StringReader(data == null ? "" : data);
        throw new UnsupportedFlavorException(flavor);
    }

    public void lostOwnership(Clipboard clipboard, Transferable contents) {
    }
}

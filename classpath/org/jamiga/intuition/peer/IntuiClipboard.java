/*
 * IntuiClipboard.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package org.jamiga.intuition.peer;

import java.awt.datatransfer.*;
import org.jamiga.intuition.Clip;

/**
 * The system clipboard: text goes to the Amiga's clipboard, so that other
 * programs can use it. Everything else stays in this Java program.
 */
class IntuiClipboard extends Clipboard {
    /** The number of our clip, 0: it was no text */
    private int number;

    IntuiClipboard() {
        super("System");
    }

    public void setContents(Transferable t, ClipboardOwner newOwner) {
        String text = null;
        if(t != null && t.isDataFlavorSupported(DataFlavor.stringFlavor)) {
            try {
                text = (String)t.getTransferData(DataFlavor.stringFlavor);
            }
            catch(Exception e) {}
        }
        Transferable old;
        ClipboardOwner oldOwner;
        synchronized(this) {
            old = contents;
            oldOwner = owner;
            contents = t;
            owner = newOwner;
            // Without a text the last one stays there: remember its number
            number = text == null ? Clip.current() : Clip.write(text);
        }
        if(oldOwner != null && oldOwner != newOwner) oldOwner.lostOwnership(this, old);
    }

    public Transferable getContents(Object requestor) {
        Transferable old;
        ClipboardOwner oldOwner;
        Transferable now;
        synchronized(this) {
            if(contents != null && Clip.current() == number) return contents;
            // Another program (or a text field) has put something there
            old = contents;
            oldOwner = owner;
            owner = null;
            contents = null;
            String text = Clip.read();
            now = text == null ? null : new StringSelection(text);
        }
        if(oldOwner != null) oldOwner.lostOwnership(this, old);
        return now;
    }
}

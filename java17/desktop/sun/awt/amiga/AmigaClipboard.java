/*
 * File:    java17/desktop/sun/awt/amiga/AmigaClipboard.java
 * Project: JAmiga
 *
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
 *
 */

package sun.awt.amiga;

import java.awt.Image;
import java.awt.datatransfer.DataFlavor;
import java.awt.datatransfer.Transferable;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.URI;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Map;
import sun.awt.datatransfer.DataTransferer;
import sun.awt.datatransfer.SunClipboard;
import sun.awt.datatransfer.ToolkitThreadBlockedHandler;

/** The clipboard of the system: text (IFF FTXT). */
final class AmigaClipboard extends SunClipboard {
    /** The name of flavormap.properties for text. */
    private static final String NAME = "UTF8_STRING";
    private static final long TEXT = 1;
    /** Icons of the Workbench, see AmigaDrop. */
    private static final String FILE_NAMES = "text/uri-list";
    static final long FILES = 2;

    private int number;
    private boolean ours;

    AmigaClipboard() {
        super("System");
    }

    @Override
    public long getID() {
        return 0;
    }

    /** Has another program put something there? */
    private void look() {
        if (ours && Intuition.clipNumber() != number) {
            ours = false;
            lostOwnershipNow(null);
        }
    }

    @Override
    public synchronized Transferable getContents(Object requestor) {
        look();
        return super.getContents(requestor);
    }

    @Override
    protected synchronized Transferable getContextContents() {
        look();
        return super.getContextContents();
    }

    @Override
    protected void clearNativeContext() {
    }

    @Override
    protected void setContentsNative(Transferable contents) {
        for (Map.Entry<Long, DataFlavor> e : transferer().getFormatsForTransferable(contents, getDefaultFlavorTable()).entrySet()) {
            if (e.getKey() != TEXT) continue;
            try {
                String text = new String(transferer().translateTransferable(contents, e.getValue(), TEXT), StandardCharsets.UTF_8);
                int end = text.indexOf(0);
                Intuition.setClipText(AmigaWindow.text(end < 0 ? text : text.substring(0, end)));
            } catch (IOException x) {
                x.printStackTrace();
            }
        }
        number = Intuition.clipNumber();
        ours = true;
    }

    @Override
    protected long[] getClipboardFormats() {
        return Intuition.clipText() == null ? new long[0] : new long[] { TEXT };
    }

    @Override
    protected byte[] getClipboardData(long format) throws IOException {
        byte[] text = format == TEXT ? Intuition.clipText() : null;
        if (text == null) throw new IOException("There is no text in the clipboard");
        return new String(text, AmigaWindow.charset()).getBytes(StandardCharsets.UTF_8);
    }

    @Override
    protected void registerClipboardViewerChecked() {
    }

    @Override
    protected void unregisterClipboardViewerChecked() {
    }

    private static final DataTransferer TRANSFERER = new DataTransferer() {
        private final ToolkitThreadBlockedHandler handler = new ToolkitThreadBlockedHandler() {
            @Override
            public void lock() {
            }

            @Override
            public void unlock() {
            }

            @Override
            public void enter() {
            }

            @Override
            public void exit() {
            }
        };

        @Override
        public String getDefaultUnicodeEncoding() {
            return "UTF-16BE";
        }

        @Override
        public boolean isLocaleDependentTextFormat(long format) {
            return false;
        }

        @Override
        public boolean isFileFormat(long format) {
            return false;
        }

        @Override
        public boolean isImageFormat(long format) {
            return false;
        }

        @Override
        protected Long getFormatForNativeAsLong(String name) {
            // (the others only have to be different)
            return NAME.equals(name) ? TEXT : FILE_NAMES.equals(name) ? FILES : 3 + (name.hashCode() & 0x7fffffffL);
        }

        @Override
        protected String getNativeForFormat(long format) {
            return format == TEXT ? NAME : format == FILES ? FILE_NAMES : "";
        }

        @Override
        protected boolean isURIListFormat(long format) {
            return format == FILES;
        }

        @Override
        protected URI[] dragQueryURIs(InputStream in, long format, Transferable contents) throws IOException {
            String[] lines = new String(in.readAllBytes(), StandardCharsets.UTF_8).split("\r\n");
            URI[] uris = new URI[lines.length];
            for (int i = 0; i < lines.length; i++) uris[i] = URI.create(lines[i]);
            return uris;
        }

        @Override
        protected ByteArrayOutputStream convertFileListToBytes(ArrayList<String> files) throws IOException {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            for (String file : files) {
                out.write(file.getBytes(StandardCharsets.UTF_8));
                out.write(0);
            }
            return out;
        }

        @Override
        protected String[] dragQueryFile(byte[] bytes) {
            return null;
        }

        @Override
        protected Image platformImageBytesToImage(byte[] bytes, long format) throws IOException {
            throw new IOException("There are no pictures in the clipboard");
        }

        @Override
        protected byte[] imageToPlatformBytes(Image image, long format) throws IOException {
            throw new IOException("There are no pictures in the clipboard");
        }

        @Override
        public ToolkitThreadBlockedHandler getToolkitThreadBlockedHandler() {
            return handler;
        }
    };

    static DataTransferer transferer() {
        return TRANSFERER;
    }
}

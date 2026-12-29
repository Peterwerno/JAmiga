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

import java.awt.print.PrinterException;
import java.net.URI;
import javax.print.URIException;

/** A place where nothing can be printed to */
final class PrintFailure extends PrinterException {
    final URI uri;

    PrintFailure(String text, URI uri) {
        super(text);
        this.uri = uri;
    }

    /** The same for javax.print */
    static final class Wrong extends javax.print.PrintException implements URIException {
        private final URI uri;

        Wrong(PrintFailure f) {
            super(f);
            uri = f.uri;
        }

        public URI getUnsupportedURI() {
            return uri;
        }

        public int getReason() {
            return URIException.URIInaccessible;
        }
    }
}

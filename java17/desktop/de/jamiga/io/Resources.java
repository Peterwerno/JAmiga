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

package de.jamiga.io;

import java.io.IOException;
import java.io.InputStream;

/** Files in the module java.desktop, for the version with Java 17 (Words needs them) */
public final class Resources {
    private Resources() {
    }

    /** The bytes of a resource, or null if there is none */
    public static byte[] read(String name) {
        try(InputStream in = Resources.class.getResourceAsStream("/" + name)) {
            return in == null ? null : in.readAllBytes();
        }
        catch(IOException e) {
            return null;
        }
    }
}

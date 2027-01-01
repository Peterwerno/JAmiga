/*
 * File:    java17/desktop/sun/awt/amiga/Ilbm.java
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

import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;

/**
 * The Amiga's own pictures, IFF ILBM: 1 to 8 bits with a palette, Extra
 * Halfbrite, HAM, 24 bits, masks and a transparent colour. Gives rows of ARGB.
 */
final class Ilbm {
    static final int FORM = 0x464F524D, ILBM = 0x494C424D;
    private static final int BMHD = 0x424D4844, CMAP = 0x434D4150, CAMG = 0x43414D47, BODY = 0x424F4459;
    private static final int OPAQUE = 0xFF000000;

    final int width, height;
    /** Is there a mask or a transparent colour? */
    final boolean transparent;
    private final int depth, masking, rowBytes, planes;
    private final boolean packed, ham;
    private final int[] palette = new int[256];
    /** The chunk BODY and the place in it */
    private final byte[] body;
    private int at;
    private boolean ended;

    /** Reads the picture; only its size if header is set */
    Ilbm(InputStream stream, boolean header) throws IOException {
        DataInputStream in = new DataInputStream(stream);
        if (in.readInt() != FORM) throw new IOException("Not an IFF file");
        in.readInt();
        if (in.readInt() != ILBM) throw new IOException("Not an IFF ILBM file");
        byte[] bmhd = null, cmap = null, data = null;
        int camg = 0;
        while (data == null && !(header && bmhd != null)) {
            int id, length;
            try {
                id = in.readInt();
                length = in.readInt();
            }
            catch (EOFException e) { throw new IOException("The picture is missing"); }
            // (a shortened file: what there is)
            byte[] chunk = read(in, length);
            if ((length & 1) != 0) in.read();
            if (id == BMHD && chunk.length >= 20) bmhd = chunk;
            else if (id == CMAP) cmap = chunk;
            else if (id == CAMG && chunk.length >= 4) camg = (chunk[2] & 255) << 8 | chunk[3] & 255;
            else if (id == BODY) data = chunk;
        }
        if (bmhd == null) throw new IOException("No chunk BMHD");
        body = data;
        width = word(bmhd, 0);
        height = word(bmhd, 2);
        depth = bmhd[8] & 255;
        masking = bmhd[9];
        packed = bmhd[10] == 1;
        if (width == 0 || height == 0 || bmhd[10] < 0 || bmhd[10] > 1 || depth < 1 || depth > 8 && depth != 24) throw new IOException("Unknown kind of IFF ILBM");
        for (int i = 0; i < 256; i++) {
            int v = 0;
            if (cmap != null && 3 * i + 2 < cmap.length) v = (cmap[3 * i] & 255) << 16 | (cmap[3 * i + 1] & 255) << 8 | cmap[3 * i + 2] & 255;
            else if (cmap == null && depth <= 8) v = (i << 8 - depth & 255) * 0x010101;
            palette[i] = OPAQUE | v;
        }
        ham = (camg & 0x800) != 0 && (depth == 6 || depth == 8);
        // Extra Halfbrite
        if ((camg & 0x80) != 0 && depth == 6 && !ham) for (int i = 0; i < 32; i++) palette[32 + i] = OPAQUE | palette[i] >> 1 & 0x7F7F7F;
        int colour = word(bmhd, 12);
        if (masking == 2 && colour < 256 && !ham && depth <= 8) palette[colour] = 0;
        transparent = masking == 1 || masking == 2;
        planes = depth + (masking == 1 ? 1 : 0);
        rowBytes = (width + 15 >> 4) << 1;
    }

    private static int word(byte[] b, int i) { return (b[i] & 255) << 8 | b[i + 1] & 255; }

    private static byte[] read(InputStream in, int length) throws IOException {
        if (length < 0) throw new IOException("Damaged IFF file");
        // (in pieces: a wrong length must not take all memory)
        ByteArrayOutputStream out = new ByteArrayOutputStream(Math.min(length, 65536));
        byte[] piece = new byte[Math.min(length, 65536)];
        while (length > 0) {
            int n = in.read(piece, 0, Math.min(length, piece.length));
            if (n < 0) break;
            out.write(piece, 0, n);
            length -= n;
        }
        return out.toByteArray();
    }

    /** The bytes of one row; false if the file ended */
    private boolean unpack(byte[] line) {
        for (int i = 0; i < planes; i++) {
            int d = i * rowBytes, stop = d + rowBytes;
            while (d < stop) {
                if (at >= body.length) return false;
                if (!packed) {
                    line[d++] = body[at++];
                    continue;
                }
                int k = body[at++];
                if (k >= 0) {
                    for (k++; k > 0 && at < body.length; k--, at++) if (d < stop) line[d++] = body[at];
                }
                else if (k != -128 && at < body.length) {
                    byte v = body[at++];
                    for (k = 1 - k; k > 0 && d < stop; k--) line[d++] = v;
                }
            }
        }
        return true;
    }

    private byte[] line;

    /** The next row */
    void row(int[] argb) {
        if (line == null) line = new byte[rowBytes * planes];
        if (!ended && !unpack(line)) ended = true;
        if (ended) {
            java.util.Arrays.fill(argb, 0, width, 0);
            return;
        }
        int colour = palette[0];
        for (int x = 0; x < width; x++) {
            int s = x >> 3, shift = 7 - (x & 7), v = 0;
            // (24 bits: red, green, blue; each from the lowest bit)
            for (int i = 0; i < depth; i++, s += rowBytes) v |= (line[s] >> shift & 1) << i;
            if (depth == 24) v = OPAQUE | (v & 255) << 16 | v & 0xFF00 | v >> 16;
            else if (!ham) v = palette[v];
            else {
                int low = v & (1 << depth - 2) - 1, c = depth == 6 ? low << 4 | low : low << 2 | low >> 4;
                switch (v >> depth - 2) {
                    case 0: colour = palette[low]; break;
                    case 1: colour = colour & 0xFFFFFF00 | c; break;
                    case 2: colour = colour & 0xFF00FFFF | c << 16; break;
                    default: colour = colour & 0xFFFF00FF | c << 8;
                }
                v = colour;
            }
            argb[x] = masking == 1 && (line[s] >> shift & 1) == 0 ? 0 : v;
        }
    }
}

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

import java.awt.Font;
import java.awt.FontMetrics;

/** The sizes of the letters on paper */
final class PaperMetrics extends FontMetrics {
    private final Outlines outlines;
    private final float size;

    PaperMetrics(Font font) {
        super(font);
        outlines = Outlines.get(font);
        size = font.getSize2D();
    }

    static int round(float f) {
        return (int)Math.floor(f + 0.5f);
    }

    public int getAscent() {
        return round(outlines.ascent * size);
    }

    public int getDescent() {
        return round(outlines.descent * size);
    }

    public int getLeading() {
        return round(outlines.leading * size);
    }

    public int getMaxAdvance() {
        int w = 0;
        for(char c = ' '; c < 256; c++) w = Math.max(w, charWidth(c));
        return w;
    }

    public int charWidth(char c) {
        return round(outlines.advance(c) * size);
    }

    public int charWidth(int c) {
        return charWidth((char)c);
    }

    public int stringWidth(String s) {
        return round(outlines.advance(s) * size);
    }

    public int charsWidth(char[] data, int off, int len) {
        return stringWidth(new String(data, off, len));
    }

    public int bytesWidth(byte[] data, int off, int len) {
        return stringWidth(new String(data, 0, off, len));
    }

    public int[] getWidths() {
        int[] w = new int[256];
        for(char c = 0; c < 256; c++) w[c] = charWidth(c);
        return w;
    }
}

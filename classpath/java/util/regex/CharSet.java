/*
 * File:    classpath/java/util/regex/CharSet.java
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

package java.util.regex;

/**
 * A set of characters: [a-z], \w, \p{L} ... Characters below 256 are looked
 * up in a table, the others are tested one by one when they occur.
 */
final class CharSet {

    private static final int RANGES = 0, FOLDED = 1, TYPES = 2, OR = 3, AND = 4, MINUS = 5, NOT = 6;

    final boolean[] low = new boolean[256];

    private final int kind;
    private String ranges;
    private int types;
    private CharSet a, b;

    private CharSet(int kind) {
        this.kind = kind;
    }

    /**
     * @param ranges (String) pairs of characters, first and last of each range
     * @param folded (boolean) upper and lower case are the same, for all of Unicode
     * @return the characters in these ranges
     */
    static CharSet ranges(String ranges, boolean folded) {
        CharSet s = new CharSet(folded ? FOLDED : RANGES);
        s.ranges = ranges;
        if(folded) {
            for(int c = 0; c < 256; c++) s.low[c] = s.high((char)c);
        } else {
            boolean[] low = s.low;
            for(int i = ranges.length() - 2; i >= 0; i -= 2) {
                int last = Math.min(ranges.charAt(i + 1), 255);
                for(int c = ranges.charAt(i); c <= last; c++) low[c] = true;
            }
        }
        return s;
    }

    /**
     * @param types (int) a bit for each type of Character.getType()
     * @return the characters of these types
     */
    static CharSet types(int types) {
        CharSet s = new CharSet(TYPES);
        s.types = types;
        for(int c = 0; c < 256; c++) s.low[c] = s.high((char)c);
        return s;
    }

    static CharSet or(CharSet a, CharSet b) {
        return combine(OR, a, b);
    }

    static CharSet and(CharSet a, CharSet b) {
        return combine(AND, a, b);
    }

    static CharSet minus(CharSet a, CharSet b) {
        return combine(MINUS, a, b);
    }

    static CharSet not(CharSet a) {
        return combine(NOT, a, a);
    }

    private static CharSet combine(int kind, CharSet a, CharSet b) {
        CharSet s = new CharSet(kind);
        s.a = a;
        s.b = b;
        boolean[] low = s.low, x = a.low, y = b.low;
        for(int c = 0; c < 256; c++) {
            switch(kind) {
                case OR:    low[c] = x[c] || y[c]; break;
                case AND:   low[c] = x[c] && y[c]; break;
                case MINUS: low[c] = x[c] && !y[c]; break;
                default:    low[c] = !x[c]; break;
            }
        }
        return s;
    }

    boolean has(char c) {
        return c < 256 ? low[c] : high(c);
    }

    private boolean inRanges(char c) {
        for(int i = ranges.length() - 2; i >= 0; i -= 2) {
            if(c >= ranges.charAt(i) && c <= ranges.charAt(i + 1)) return true;
        }
        return false;
    }

    private boolean high(char c) {
        switch(kind) {
            case RANGES: return inRanges(c);
            case FOLDED:
                char upper = Character.toUpperCase(c);
                return inRanges(c) || inRanges(upper) || inRanges(Character.toLowerCase(upper));
            case TYPES: return (types >> Character.getType(c) & 1) != 0;
            case OR:    return a.has(c) || b.has(c);
            case AND:   return a.has(c) && b.has(c);
            case MINUS: return a.has(c) && !b.has(c);
            default:    return !a.has(c);
        }
    }
}

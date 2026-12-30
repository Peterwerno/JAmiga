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

package de.jamiga.intuition.peer;

/** Draws on paper (de.jamiga.print) */
public interface PaperGraphics {
    /**
     * What is on the screen is printed: from now on (in what create() makes
     * of this, too) every text is as wide as it is there, as the program has
     * put the rest of the line where the text ends on the screen
     */
    void likeScreen();

    boolean isLikeScreen();
}

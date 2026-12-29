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

package java.awt.print;

/** The size of a page, which part of it can be printed on, and how it lies on the paper */
public class PageFormat implements Cloneable {
    /** The page is wider than high, its origin is at the bottom left of the paper */
    public static final int LANDSCAPE = 0;
    public static final int PORTRAIT = 1;
    /** The origin is at the top right of the paper */
    public static final int REVERSE_LANDSCAPE = 2;

    private Paper paper = new Paper();
    private int orientation = PORTRAIT;

    public PageFormat() {
    }

    public Object clone() {
        try {
            PageFormat f = (PageFormat)super.clone();
            f.paper = (Paper)paper.clone();
            return f;
        }
        catch(CloneNotSupportedException e) {
            return null;
        }
    }

    public double getWidth() {
        return orientation == PORTRAIT ? paper.getWidth() : paper.getHeight();
    }

    public double getHeight() {
        return orientation == PORTRAIT ? paper.getHeight() : paper.getWidth();
    }

    public double getImageableX() {
        switch(orientation) {
            case LANDSCAPE:
                return paper.getHeight() - (paper.getImageableY() + paper.getImageableHeight());
            case REVERSE_LANDSCAPE:
                return paper.getImageableY();
            default:
                return paper.getImageableX();
        }
    }

    public double getImageableY() {
        switch(orientation) {
            case LANDSCAPE:
                return paper.getImageableX();
            case REVERSE_LANDSCAPE:
                return paper.getWidth() - (paper.getImageableX() + paper.getImageableWidth());
            default:
                return paper.getImageableY();
        }
    }

    public double getImageableWidth() {
        return orientation == PORTRAIT ? paper.getImageableWidth() : paper.getImageableHeight();
    }

    public double getImageableHeight() {
        return orientation == PORTRAIT ? paper.getImageableHeight() : paper.getImageableWidth();
    }

    public Paper getPaper() {
        return (Paper)paper.clone();
    }

    public void setPaper(Paper paper) {
        this.paper = (Paper)paper.clone();
    }

    public void setOrientation(int orientation) throws IllegalArgumentException {
        if(orientation < LANDSCAPE || orientation > REVERSE_LANDSCAPE) throw new IllegalArgumentException();
        this.orientation = orientation;
    }

    public int getOrientation() {
        return orientation;
    }

    /** From the coordinates of the page to those of the paper, for AffineTransform */
    public double[] getMatrix() {
        switch(orientation) {
            case LANDSCAPE:
                return new double[] { 0, -1, 1, 0, 0, paper.getHeight() };
            case REVERSE_LANDSCAPE:
                return new double[] { 0, 1, -1, 0, paper.getWidth(), 0 };
            default:
                return new double[] { 1, 0, 0, 1, 0, 0 };
        }
    }
}

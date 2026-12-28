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

package java.awt.font;

import java.text.AttributedCharacterIterator;
import java.text.AttributedString;

/** Finds out how much of a paragraph fits into a line */
public final class TextMeasurer implements Cloneable
{
  private AttributedCharacterIterator text;
  private final FontRenderContext frc;
  private int start;
  /** Where each character begins, as if all were in one line, and the end */
  private float[] x;

  public TextMeasurer(AttributedCharacterIterator text, FontRenderContext frc)
  {
    this.frc = frc;
    setText(text);
  }

  private void setText(AttributedCharacterIterator text)
  {
    this.text = text;
    start = text.getBeginIndex();
    int end = text.getEndIndex();
    x = new float[end - start + 1];
    TextLayout all = new TextLayout(text, frc);
    java.awt.geom.Rectangle2D bounds = all.getBounds();
    for (int i = 0; i < x.length; i++)
      x[i] = all.getCaretInfo(i < x.length - 1 ? TextHitInfo.leading(i) : TextHitInfo.trailing(i - 1), bounds)[0];
  }

  protected Object clone()
  {
    try
      {
        return super.clone();
      }
    catch (CloneNotSupportedException e)
      {
        throw new InternalError();
      }
  }

  public void deleteChar(AttributedCharacterIterator newParagraph, int deletePos)
  {
    setText(newParagraph);
  }

  public void insertChar(AttributedCharacterIterator newParagraph, int insertPos)
  {
    setText(newParagraph);
  }

  private void check(int from, int limit)
  {
    if (from < start || limit <= from || limit > start + x.length - 1)
      throw new IllegalArgumentException("start or limit out of range");
  }

  public float getAdvanceBetween(int from, int limit)
  {
    check(from, limit);
    return x[limit - start] - x[from - start];
  }

  public TextLayout getLayout(int from, int limit)
  {
    check(from, limit);
    return new TextLayout(new AttributedString(text, from, limit).getIterator(), frc);
  }

  /** The first character that does not fit any more */
  public int getLineBreakIndex(int from, float maxAdvance)
  {
    int i = from - start;
    float max = x[i] + maxAdvance;
    while (i < x.length - 1 && x[i + 1] <= max)
      i++;
    return i + start;
  }
}

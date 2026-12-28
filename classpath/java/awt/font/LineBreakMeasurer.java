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
import java.text.BreakIterator;

/** Breaks a paragraph into lines */
public final class LineBreakMeasurer
{
  private AttributedCharacterIterator text;
  private final BreakIterator breaks;
  private final TextMeasurer measurer;
  private int position;
  private int limit;

  public LineBreakMeasurer(AttributedCharacterIterator text, FontRenderContext frc)
  {
    this(text, BreakIterator.getLineInstance(), frc);
  }

  public LineBreakMeasurer(AttributedCharacterIterator text, BreakIterator breaks, FontRenderContext frc)
  {
    this.breaks = breaks;
    measurer = new TextMeasurer(text, frc);
    setText(text);
  }

  private void setText(AttributedCharacterIterator newText)
  {
    text = newText;
    position = text.getBeginIndex();
    limit = text.getEndIndex();
    breaks.setText((AttributedCharacterIterator) text.clone());
  }

  public void deleteChar(AttributedCharacterIterator newParagraph, int deletePos)
  {
    measurer.deleteChar(newParagraph, deletePos);
    setText(newParagraph);
  }

  public void insertChar(AttributedCharacterIterator newParagraph, int insertPos)
  {
    measurer.insertChar(newParagraph, insertPos);
    setText(newParagraph);
  }

  public int getPosition()
  {
    return position;
  }

  public void setPosition(int newPosition)
  {
    if (newPosition < text.getBeginIndex() || newPosition > limit)
      throw new IllegalArgumentException("position is out of range");
    position = newPosition;
  }

  public TextLayout nextLayout(float wrappingWidth)
  {
    return nextLayout(wrappingWidth, limit, false);
  }

  public TextLayout nextLayout(float wrappingWidth, int offsetLimit, boolean requireNextWord)
  {
    if (position >= limit)
      return null;
    int next = nextOffset(wrappingWidth, offsetLimit, requireNextWord);
    if (next == position)
      return null;
    TextLayout line = measurer.getLayout(position, next);
    position = next;
    return line;
  }

  public int nextOffset(float wrappingWidth)
  {
    return nextOffset(wrappingWidth, limit, false);
  }

  public int nextOffset(float wrappingWidth, int offsetLimit, boolean requireNextWord)
  {
    if (position >= limit)
      return position;
    if (offsetLimit <= position)
      throw new IllegalArgumentException("offsetLimit must be after current position");
    int fits = measurer.getLineBreakIndex(position, wrappingWidth);
    int next = fits;
    if (fits < limit && !breaks.isBoundary(fits))
      {
        // Blanks at the end of a line may stand out
        if (Character.isWhitespace(text.setIndex(fits)))
          next = breaks.following(fits);
        else
          next = breaks.preceding(fits);
        // A word that is longer than the line
        if (next <= position)
          next = requireNextWord ? position : Math.max(position + 1, fits);
      }
    return Math.min(next, offsetLimit);
  }
}

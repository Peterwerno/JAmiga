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

package de.jamiga.xml;

import javax.xml.transform.ErrorListener;
import javax.xml.transform.TransformerException;

import org.xml.sax.ErrorHandler;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

/** Passes the errors of a parser on to the listener of a transformer */
final class Errors implements ErrorHandler
{
  private final ErrorListener listener;

  Errors(ErrorListener listener)
  {
    this.listener = listener;
  }

  private static TransformerException convert(SAXParseException e)
  {
    return new TransformerException(e.getMessage(), new Place(e), e);
  }

  public void warning(SAXParseException e) throws SAXException
  {
    if (listener != null)
      try
        {
          listener.warning(convert(e));
        }
      catch (TransformerException x)
        {
          throw new SAXException(x);
        }
  }

  public void error(SAXParseException e) throws SAXException
  {
    if (listener != null)
      try
        {
          listener.error(convert(e));
        }
      catch (TransformerException x)
        {
          throw new SAXException(x);
        }
  }

  public void fatalError(SAXParseException e) throws SAXException
  {
    if (listener != null)
      try
        {
          listener.fatalError(convert(e));
        }
      catch (TransformerException x)
        {
          throw new SAXException(x);
        }
    throw e;
  }
}

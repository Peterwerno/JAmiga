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

import javax.xml.transform.SourceLocator;

import org.xml.sax.SAXParseException;

/** Where the parser found an error */
final class Place implements SourceLocator
{
  private final SAXParseException e;

  Place(SAXParseException e)
  {
    this.e = e;
  }

  public String getPublicId()
  {
    return e.getPublicId();
  }

  public String getSystemId()
  {
    return e.getSystemId();
  }

  public int getLineNumber()
  {
    return e.getLineNumber();
  }

  public int getColumnNumber()
  {
    return e.getColumnNumber();
  }
}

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

import java.io.IOException;

import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerException;
import javax.xml.transform.sax.SAXResult;
import javax.xml.transform.sax.SAXSource;

import org.xml.sax.ContentHandler;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;
import org.xml.sax.XMLReader;
import org.xml.sax.ext.LexicalHandler;
import org.xml.sax.helpers.XMLFilterImpl;

/** An XMLReader that gives the events of a transformed document */
public final class TransformFilter extends XMLFilterImpl
{
  private final Transformer transformer;

  public TransformFilter(Transformer transformer)
  {
    this.transformer = transformer;
  }

  public void parse(String systemId) throws SAXException, IOException
  {
    parse(new InputSource(systemId));
  }

  public void parse(InputSource input) throws SAXException, IOException
  {
    ContentHandler content = getContentHandler();
    XMLReader parent = getParent();
    SAXResult result = new SAXResult(content);
    if (content instanceof LexicalHandler)
      result.setLexicalHandler((LexicalHandler) content);
    try
      {
        transformer.transform(parent == null ? new SAXSource(input) : new SAXSource(parent, input), result);
      }
    catch (TransformerException e)
      {
        throw new SAXException(e);
      }
  }
}

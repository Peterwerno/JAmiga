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

import org.xml.sax.Attributes;
import org.xml.sax.ContentHandler;
import org.xml.sax.Locator;
import org.xml.sax.SAXException;
import org.xml.sax.ext.LexicalHandler;

/** Leaves out the text between tags that is only white space: xsl:strip-space */
final class SpaceFilter implements ContentHandler, LexicalHandler
{
  private static final int STRIP = 1;
  private static final int PRESERVE = 2;

  private final TreeBuilder to;
  private final Transform.Spaces spaces;
  /** Whether to strip, and whether xml:space forbids it, for each open element */
  private byte[] state = new byte[16];
  private int depth;
  /** White space that waits for what comes next */
  private char[] waiting = new char[64];
  private int length;
  /** The last thing was other text */
  private boolean inText;

  SpaceFilter(TreeBuilder to, Transform.Spaces spaces)
  {
    this.to = to;
    this.spaces = spaces;
  }

  /** The text is at its end */
  private void end() throws SAXException
  {
    if (length > 0 && (state[depth] & (STRIP | PRESERVE)) != STRIP)
      to.characters(waiting, 0, length);
    length = 0;
    inText = false;
  }

  public void characters(char[] c, int off, int count) throws SAXException
  {
    if (!inText)
      {
        int end = off + count, i = off;
        while (i < end && (c[i] == ' ' || c[i] == '\n' || c[i] == '\t' || c[i] == '\r'))
          i++;
        if (i == end)
          {
            if (length + count > waiting.length)
              {
                char[] n = new char[2 * (length + count)];
                System.arraycopy(waiting, 0, n, 0, length);
                waiting = n;
              }
            System.arraycopy(c, off, waiting, length, count);
            length += count;
            return;
          }
        inText = true;
        if (length > 0)
          to.characters(waiting, 0, length);
        length = 0;
      }
    to.characters(c, off, count);
  }

  public void ignorableWhitespace(char[] c, int off, int count) throws SAXException
  {
    characters(c, off, count);
  }

  public void startElement(String uri, String localName, String qName, Attributes atts) throws SAXException
  {
    end();
    to.startElement(uri, localName, qName, atts);
    int s = state[depth] & PRESERVE;
    String space = atts.getValue("xml:space");
    if (space != null)
      s = space.equals("preserve") ? PRESERVE : 0;
    if (spaces.strip(uri == null ? "" : uri, localName == null || localName.length() == 0 ? qName : localName))
      s |= STRIP;
    if (++depth == state.length)
      {
        byte[] n = new byte[2 * depth];
        System.arraycopy(state, 0, n, 0, depth);
        state = n;
      }
    state[depth] = (byte) s;
  }

  public void endElement(String uri, String localName, String qName) throws SAXException
  {
    end();
    depth--;
    to.endElement(uri, localName, qName);
  }

  public void processingInstruction(String target, String data) throws SAXException
  {
    end();
    to.processingInstruction(target, data);
  }

  public void comment(char[] c, int off, int count) throws SAXException
  {
    end();
    to.comment(c, off, count);
  }

  public void skippedEntity(String name) throws SAXException
  {
    end();
    to.skippedEntity(name);
  }

  public void setDocumentLocator(Locator locator)
  {
  }

  public void startDocument() throws SAXException
  {
    to.startDocument();
  }

  public void endDocument() throws SAXException
  {
    to.endDocument();
  }

  public void startPrefixMapping(String prefix, String uri) throws SAXException
  {
    to.startPrefixMapping(prefix, uri);
  }

  public void endPrefixMapping(String prefix) throws SAXException
  {
    to.endPrefixMapping(prefix);
  }

  public void startDTD(String name, String publicId, String systemId) throws SAXException
  {
    to.startDTD(name, publicId, systemId);
  }

  public void endDTD() throws SAXException
  {
    to.endDTD();
  }

  public void startEntity(String name)
  {
  }

  public void endEntity(String name)
  {
  }

  public void startCDATA()
  {
  }

  public void endCDATA()
  {
  }
}

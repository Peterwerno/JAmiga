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

import org.w3c.dom.Attr;
import org.w3c.dom.DocumentType;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.xml.sax.ContentHandler;
import org.xml.sax.SAXException;
import org.xml.sax.ext.LexicalHandler;
import org.xml.sax.helpers.AttributesImpl;

/**
 * Sends a DOM tree as SAX events to a handler.
 */
public final class TreeWalker
{
  private static final String XMLNS = "http://www.w3.org/2000/xmlns/";

  private final ContentHandler content;
  private final LexicalHandler lexical;
  private final AttributesImpl atts = new AttributesImpl();
  /** The own serializer knows what to do with xmlns attributes */
  private final boolean serializer;

  /**
   * @param lexical for comments, CDATA and the DOCTYPE, may be null
   */
  public TreeWalker(ContentHandler content, LexicalHandler lexical)
  {
    this.content = content;
    this.lexical = lexical;
    serializer = content instanceof Serializer;
  }

  /** Sends the node with all below it, as a document of its own */
  public void walk(Node node) throws SAXException
  {
    content.startDocument();
    visit(node);
    content.endDocument();
  }

  private void visitChildren(Node node) throws SAXException
  {
    for (Node n = node.getFirstChild(); n != null; n = n.getNextSibling())
      visit(n);
  }

  private void visit(Node node) throws SAXException
  {
    char[] text;
    switch (node.getNodeType())
      {
      case Node.DOCUMENT_NODE:
      case Node.DOCUMENT_FRAGMENT_NODE:
        visitChildren(node);
        break;
      case Node.ELEMENT_NODE:
        element(node);
        break;
      case Node.TEXT_NODE:
        text = node.getNodeValue().toCharArray();
        content.characters(text, 0, text.length);
        break;
      case Node.CDATA_SECTION_NODE:
        text = node.getNodeValue().toCharArray();
        if (lexical != null)
          lexical.startCDATA();
        content.characters(text, 0, text.length);
        if (lexical != null)
          lexical.endCDATA();
        break;
      case Node.COMMENT_NODE:
        if (lexical != null)
          {
            text = node.getNodeValue().toCharArray();
            lexical.comment(text, 0, text.length);
          }
        break;
      case Node.PROCESSING_INSTRUCTION_NODE:
        content.processingInstruction(node.getNodeName(), node.getNodeValue());
        break;
      case Node.ENTITY_REFERENCE_NODE:
        if (node.getFirstChild() == null)
          content.skippedEntity(node.getNodeName());
        else
          visitChildren(node);
        break;
      case Node.DOCUMENT_TYPE_NODE:
        if (lexical != null)
          {
            DocumentType type = (DocumentType) node;
            lexical.startDTD(type.getName(), type.getPublicId(), type.getSystemId());
            lexical.endDTD();
          }
        break;
      default:
        break;
      }
  }

  private static String text(String s)
  {
    return s == null ? "" : s;
  }

  private static String prefix(String name)
  {
    return name.length() == 5 ? "" : name.substring(6);
  }

  private void element(Node node) throws SAXException
  {
    NamedNodeMap map = node.getAttributes();
    int count = map == null ? 0 : map.getLength();
    int mappings = 0;
    atts.clear();
    for (int i = 0; i < count; i++)
      {
        Attr a = (Attr) map.item(i);
        String name = a.getNodeName();
        String uri = text(a.getNamespaceURI());
        if (!serializer && (uri.equals(XMLNS) || name.equals("xmlns") || name.startsWith("xmlns:")))
          {
            content.startPrefixMapping(prefix(name), a.getNodeValue());
            mappings++;
          }
        else
          atts.addAttribute(uri, text(a.getLocalName()), name, "CDATA", a.getNodeValue());
      }
    String uri = text(node.getNamespaceURI());
    String local = text(node.getLocalName());
    String name = node.getNodeName();
    content.startElement(uri, local, name, atts);
    visitChildren(node);
    content.endElement(uri, local, name);
    for (int i = count - 1; i >= 0 && mappings > 0; i--)
      {
        String a = map.item(i).getNodeName();
        if (a.equals("xmlns") || a.startsWith("xmlns:"))
          {
            content.endPrefixMapping(prefix(a));
            mappings--;
          }
      }
  }
}

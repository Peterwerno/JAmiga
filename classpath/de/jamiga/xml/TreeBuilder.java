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

import gnu.xml.dom.DomAttr;
import gnu.xml.dom.DomDoctype;
import gnu.xml.dom.DomDocument;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;
import org.w3c.dom.Text;
import org.xml.sax.Attributes;
import org.xml.sax.ContentHandler;
import org.xml.sax.DTDHandler;
import org.xml.sax.Locator;
import org.xml.sax.SAXException;
import org.xml.sax.ext.Attributes2;
import org.xml.sax.ext.DeclHandler;
import org.xml.sax.ext.LexicalHandler;

/**
 * Makes a DOM tree of SAX events: a new document, or children of a node.
 */
public final class TreeBuilder implements ContentHandler, LexicalHandler, DTDHandler, DeclHandler
{
  private static final String XMLNS = "http://www.w3.org/2000/xmlns/";

  private final Document document;
  private final Node root;
  private final Node before;
  private Node top;
  private boolean inCdata;
  private boolean inDtd;
  private DomDoctype doctype;

  // What a DocumentBuilder may be set to
  boolean aware = true;
  boolean noWhitespace;
  boolean noComments;
  boolean coalescing;
  boolean expanding = true;

  /** Prefix mappings for the next element: prefix, URI ... */
  private String[] mappings = new String[8];
  private int mapped;

  /**
   * @param root the parent of the new nodes, or null for a new document
   * @param before its child behind the new nodes, or null
   */
  public TreeBuilder(Node root, Node before)
  {
    if (root == null)
      root = new DomDocument();
    this.root = root;
    this.before = before;
    top = root;
    document = root instanceof Document ? (Document) root : root.getOwnerDocument();
    building(true);
  }

  private void building(boolean on)
  {
    // No checks of names and no mutation events: the parser did it already
    if (document instanceof DomDocument)
      {
        ((DomDocument) document).setBuilding(on);
        document.setStrictErrorChecking(!on);
      }
  }

  Node getRoot()
  {
    return root;
  }

  private void add(Node node)
  {
    if (top == root && before != null)
      top.insertBefore(node, before);
    else
      top.appendChild(node);
  }

  public void setDocumentLocator(Locator locator)
  {
  }

  public void startDocument() throws SAXException
  {
  }

  public void endDocument() throws SAXException
  {
    building(false);
  }

  public void startPrefixMapping(String prefix, String uri) throws SAXException
  {
    if (mapped == mappings.length)
      {
        String[] n = new String[2 * mapped];
        System.arraycopy(mappings, 0, n, 0, mapped);
        mappings = n;
      }
    mappings[mapped++] = prefix;
    mappings[mapped++] = uri;
  }

  public void endPrefixMapping(String prefix) throws SAXException
  {
  }

  public void startElement(String uri, String localName, String qName, Attributes atts) throws SAXException
  {
    if (qName == null || qName.length() == 0)
      qName = localName;
    Element e = aware ? document.createElementNS(uri == null || uri.length() == 0 ? null : uri, qName)
      : document.createElement(qName);
    for (int i = 0; i < mapped; i += 2)
      e.setAttributeNS(XMLNS, mappings[i].length() == 0 ? "xmlns" : "xmlns:" + mappings[i], mappings[i + 1]);
    mapped = 0;
    int count = atts.getLength();
    for (int i = 0; i < count; i++)
      {
        String name = atts.getQName(i);
        if (name == null || name.length() == 0)
          name = atts.getLocalName(i);
        if (!aware)
          {
            e.setAttribute(name, atts.getValue(i));
            continue;
          }
        String u = atts.getURI(i);
        if (name.equals("xmlns") || name.startsWith("xmlns:"))
          u = XMLNS;
        e.setAttributeNS(u == null || u.length() == 0 ? null : u, name, atts.getValue(i));
      }
    if (atts instanceof Attributes2)
      for (int i = 0; i < count; i++)
        if (!((Attributes2) atts).isSpecified(i))
          {
            Object a = e.getAttributeNode(atts.getQName(i));
            if (a instanceof DomAttr)
              ((DomAttr) a).setSpecified(false);
          }
    add(e);
    top = e;
  }

  public void endElement(String uri, String localName, String qName) throws SAXException
  {
    top = top.getParentNode();
  }

  public void characters(char[] c, int off, int length) throws SAXException
  {
    boolean inCdata = this.inCdata && !coalescing;
    if (length == 0 || top instanceof Document)
      return;
    String s = new String(c, off, length);
    Node last = top == root && before != null ? before.getPreviousSibling() : top.getLastChild();
    if (last != null && last.getNodeType() == (inCdata ? Node.CDATA_SECTION_NODE : Node.TEXT_NODE))
      ((Text) last).appendData(s);
    else
      add(inCdata ? document.createCDATASection(s) : document.createTextNode(s));
  }

  public void ignorableWhitespace(char[] c, int off, int length) throws SAXException
  {
    if (!noWhitespace)
      characters(c, off, length);
  }

  public void processingInstruction(String target, String data) throws SAXException
  {
    if (!inDtd)
      add(document.createProcessingInstruction(target, data));
  }

  public void skippedEntity(String name) throws SAXException
  {
    if (!(top instanceof Document) && !name.startsWith("%"))
      add(document.createEntityReference(name));
  }

  public void startDTD(String name, String publicId, String systemId) throws SAXException
  {
    inDtd = true;
    if (root instanceof DomDocument && top == root && document.getDoctype() == null)
      {
        doctype = new DomDoctype((DomDocument) document, name, publicId, systemId);
        document.appendChild(doctype);
      }
  }

  public void endDTD() throws SAXException
  {
    inDtd = false;
    if (doctype != null)
      doctype.makeReadonly();
  }

  public void startEntity(String name) throws SAXException
  {
    if (expanding || inDtd || top instanceof Document)
      return;
    Node reference = document.createEntityReference(name);
    add(reference);
    top = reference;
  }

  public void endEntity(String name) throws SAXException
  {
    if (!expanding && !inDtd && top.getNodeType() == Node.ENTITY_REFERENCE_NODE)
      top = top.getParentNode();
  }

  public void startCDATA() throws SAXException
  {
    inCdata = true;
  }

  public void endCDATA() throws SAXException
  {
    inCdata = false;
  }

  public void comment(char[] c, int off, int length) throws SAXException
  {
    if (!inDtd && !noComments)
      add(document.createComment(new String(c, off, length)));
  }

  public void notationDecl(String name, String publicId, String systemId) throws SAXException
  {
    if (doctype != null)
      doctype.declareNotation(name, publicId, systemId);
  }

  public void unparsedEntityDecl(String name, String publicId, String systemId, String notation)
    throws SAXException
  {
    if (doctype != null)
      doctype.declareEntity(name, publicId, systemId, notation);
  }

  public void internalEntityDecl(String name, String value) throws SAXException
  {
    if (doctype != null && !name.startsWith("%"))
      doctype.declareEntity(name, null, null, null);
  }

  public void externalEntityDecl(String name, String publicId, String systemId) throws SAXException
  {
    if (doctype != null && !name.startsWith("%"))
      doctype.declareEntity(name, publicId, systemId, null);
  }

  public void elementDecl(String name, String model) throws SAXException
  {
    if (doctype != null)
      doctype.elementDecl(name, model);
  }

  public void attributeDecl(String element, String name, String type, String mode, String value)
    throws SAXException
  {
    if (doctype != null)
      doctype.attributeDecl(element, name, type, mode, value);
  }
}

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

import javax.xml.transform.Result;
import javax.xml.transform.Templates;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerConfigurationException;
import javax.xml.transform.TransformerException;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.sax.TemplatesHandler;
import javax.xml.transform.sax.TransformerHandler;

import org.w3c.dom.Document;
import org.xml.sax.Attributes;
import org.xml.sax.ContentHandler;
import org.xml.sax.Locator;
import org.xml.sax.SAXException;
import org.xml.sax.ext.LexicalHandler;

/**
 * The handlers of a SAXTransformerFactory. Without a stylesheet the events go
 * straight to the result; otherwise they become a tree, which is transformed
 * at the end of the document (or used as stylesheet).
 */
public final class EventTransformer implements TransformerHandler, TemplatesHandler
{
  private final Transformer transformer;
  private final TransformerFactory factory;
  private Templates templates;
  private Result result;
  private String systemId;
  private Transform.Output output;
  private TreeBuilder tree;
  private ContentHandler content;
  private LexicalHandler lexical;

  /** Transforms what it gets */
  public EventTransformer(Transformer transformer)
  {
    this.transformer = transformer;
    factory = null;
  }

  /** Makes a stylesheet of what it gets */
  public EventTransformer(TransformerFactory factory)
  {
    transformer = null;
    this.factory = factory;
  }

  public void setResult(Result result) throws IllegalArgumentException
  {
    if (result == null)
      throw new IllegalArgumentException("no result");
    this.result = result;
  }

  public void setSystemId(String systemId)
  {
    this.systemId = systemId;
  }

  public String getSystemId()
  {
    return systemId;
  }

  public Transformer getTransformer()
  {
    return transformer;
  }

  public Templates getTemplates()
  {
    return templates;
  }

  public void setDocumentLocator(Locator locator)
  {
    if (systemId == null && locator != null)
      systemId = locator.getSystemId();
  }

  /** Programs may call startPrefixMapping() or others first */
  private void open() throws SAXException
  {
    if (content != null)
      return;
    if (transformer instanceof IdentityTransformer)
      {
        if (result == null)
          throw new SAXException("no result");
        try
          {
            output = new Transform.Output(result, transformer.getOutputProperties());
          }
        catch (TransformerException e)
          {
            throw new SAXException(e);
          }
        content = output.content;
        lexical = output.lexical;
      }
    else
      {
        tree = new TreeBuilder(null, null);
        content = tree;
        lexical = tree;
      }
  }

  public void startDocument() throws SAXException
  {
    content = null;
    open();
    content.startDocument();
  }

  public void endDocument() throws SAXException
  {
    open();
    content.endDocument();
    try
      {
        if (output != null)
          output.close();
        else
          {
            Document document = (Document) tree.getRoot();
            if (systemId != null)
              document.setDocumentURI(systemId);
            DOMSource source = new DOMSource(document, systemId);
            tree = null;
            if (factory != null)
              templates = factory.newTemplates(source);
            else
              transformer.transform(source, result);
          }
      }
    catch (TransformerConfigurationException e)
      {
        throw new SAXException(e);
      }
    catch (TransformerException e)
      {
        throw new SAXException(e);
      }
    content = null;
    lexical = null;
    output = null;
  }

  public void startPrefixMapping(String prefix, String uri) throws SAXException
  {
    open();
    content.startPrefixMapping(prefix, uri);
  }

  public void endPrefixMapping(String prefix) throws SAXException
  {
    content.endPrefixMapping(prefix);
  }

  public void startElement(String uri, String localName, String qName, Attributes atts) throws SAXException
  {
    open();
    content.startElement(uri, localName, qName, atts);
  }

  public void endElement(String uri, String localName, String qName) throws SAXException
  {
    content.endElement(uri, localName, qName);
  }

  public void characters(char[] c, int off, int length) throws SAXException
  {
    open();
    content.characters(c, off, length);
  }

  public void ignorableWhitespace(char[] c, int off, int length) throws SAXException
  {
    open();
    content.ignorableWhitespace(c, off, length);
  }

  public void processingInstruction(String target, String data) throws SAXException
  {
    open();
    content.processingInstruction(target, data);
  }

  public void skippedEntity(String name) throws SAXException
  {
    open();
    content.skippedEntity(name);
  }

  public void startDTD(String name, String publicId, String systemId) throws SAXException
  {
    open();
    if (lexical != null)
      lexical.startDTD(name, publicId, systemId);
  }

  public void endDTD() throws SAXException
  {
    if (lexical != null)
      lexical.endDTD();
  }

  public void startEntity(String name) throws SAXException
  {
    if (lexical != null)
      lexical.startEntity(name);
  }

  public void endEntity(String name) throws SAXException
  {
    if (lexical != null)
      lexical.endEntity(name);
  }

  public void startCDATA() throws SAXException
  {
    open();
    if (lexical != null)
      lexical.startCDATA();
  }

  public void endCDATA() throws SAXException
  {
    if (lexical != null)
      lexical.endCDATA();
  }

  public void comment(char[] c, int off, int length) throws SAXException
  {
    open();
    if (lexical != null)
      lexical.comment(c, off, length);
  }

  public void notationDecl(String name, String publicId, String systemId)
  {
  }

  public void unparsedEntityDecl(String name, String publicId, String systemId, String notationName)
  {
  }
}

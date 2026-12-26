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

import gnu.xml.aelfred2.XmlReader;
import gnu.xml.dom.DomDocument;
import gnu.xml.dom.DomImpl;

import javax.xml.XMLConstants;
import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;

import org.w3c.dom.DOMImplementation;
import org.w3c.dom.Document;
import org.xml.sax.EntityResolver;
import org.xml.sax.ErrorHandler;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;

/**
 * Reads documents into trees: AElfred 2, TreeBuilder and gnu.xml.dom. The
 * factory of GNU Classpath sent the events through two filters more.
 */
public final class DocBuilderFactory extends DocumentBuilderFactory
{
  private static final String FEATURE = "http://xml.org/sax/features/";
  private static final String PROPERTY = "http://xml.org/sax/properties/";

  private boolean secure;

  public DocumentBuilder newDocumentBuilder() throws ParserConfigurationException
  {
    try
      {
        return new Builder(this);
      }
    catch (SAXException e)
      {
        throw new ParserConfigurationException(e.getMessage());
      }
  }

  public void setAttribute(String name, Object value)
  {
    throw new IllegalArgumentException(name);
  }

  public Object getAttribute(String name)
  {
    throw new IllegalArgumentException(name);
  }

  public void setFeature(String name, boolean value) throws ParserConfigurationException
  {
    if (!XMLConstants.FEATURE_SECURE_PROCESSING.equals(name))
      throw new ParserConfigurationException(name);
    secure = value;
  }

  public boolean getFeature(String name) throws ParserConfigurationException
  {
    if (!XMLConstants.FEATURE_SECURE_PROCESSING.equals(name))
      throw new ParserConfigurationException(name);
    return secure;
  }

  private static final class Builder extends DocumentBuilder implements ErrorHandler
  {
    private final XmlReader reader = new XmlReader();
    private final boolean aware;
    private final boolean validating;
    private final boolean noWhitespace;
    private final boolean noComments;
    private final boolean coalescing;
    private final boolean expanding;

    Builder(DocBuilderFactory f) throws SAXException
    {
      aware = f.isNamespaceAware();
      validating = f.isValidating();
      noWhitespace = f.isIgnoringElementContentWhitespace();
      noComments = f.isIgnoringComments();
      coalescing = f.isCoalescing();
      expanding = f.isExpandEntityReferences();
      reader.setFeature(FEATURE + "namespace-prefixes", true);
      reader.setFeature(FEATURE + "namespaces", aware);
      if (validating)
        reader.setFeature(FEATURE + "validation", true);
      reader.setErrorHandler(this);
    }

    public Document parse(InputSource source) throws SAXException, IOException
    {
      if (source == null)
        throw new IllegalArgumentException("no InputSource");
      TreeBuilder tree = new TreeBuilder(null, null);
      tree.aware = aware;
      tree.noWhitespace = noWhitespace;
      tree.noComments = noComments;
      tree.coalescing = coalescing;
      tree.expanding = expanding;
      reader.setContentHandler(tree);
      reader.setDTDHandler(tree);
      reader.setProperty(PROPERTY + "lexical-handler", tree);
      reader.setProperty(PROPERTY + "declaration-handler", tree);
      reader.parse(source);
      Document document = (Document) tree.getRoot();
      document.setDocumentURI(source.getSystemId());
      return document;
    }

    public boolean isNamespaceAware()
    {
      return aware;
    }

    public boolean isValidating()
    {
      return validating;
    }

    public void setEntityResolver(EntityResolver resolver)
    {
      reader.setEntityResolver(resolver);
    }

    public void setErrorHandler(ErrorHandler handler)
    {
      reader.setErrorHandler(handler == null ? this : handler);
    }

    public DOMImplementation getDOMImplementation()
    {
      return new DomImpl();
    }

    public Document newDocument()
    {
      return new DomDocument();
    }

    // For programs without an ErrorHandler

    public void warning(SAXParseException e)
    {
    }

    public void error(SAXParseException e)
    {
      if (validating)
        System.err.println("[Error] " + e.getSystemId() + ":" + e.getLineNumber() + ":" + e.getColumnNumber()
                           + ": " + e.getMessage());
    }

    public void fatalError(SAXParseException e) throws SAXException
    {
      throw e;
    }
  }
}

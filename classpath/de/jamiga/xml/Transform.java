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

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.URL;
import java.util.Properties;

import javax.xml.parsers.ParserConfigurationException;
import javax.xml.parsers.SAXParserFactory;
import javax.xml.transform.ErrorListener;
import javax.xml.transform.Result;
import javax.xml.transform.Source;
import javax.xml.transform.TransformerException;
import javax.xml.transform.dom.DOMResult;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.sax.SAXResult;
import javax.xml.transform.sax.SAXSource;
import javax.xml.transform.stream.StreamResult;
import javax.xml.transform.stream.StreamSource;

import org.w3c.dom.Document;
import org.w3c.dom.Node;
import org.xml.sax.ContentHandler;
import org.xml.sax.EntityResolver;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;
import org.xml.sax.SAXNotRecognizedException;
import org.xml.sax.SAXNotSupportedException;
import org.xml.sax.XMLReader;
import org.xml.sax.ext.LexicalHandler;

/**
 * What the transformers have in common: any Source sent as SAX events, and
 * the handlers for any Result.
 */
public final class Transform
{
  private static final String LEXICAL = "http://xml.org/sax/properties/lexical-handler";
  private static final String DECLARATIONS = "http://xml.org/sax/properties/declaration-handler";
  private static final String NAMESPACES = "http://xml.org/sax/features/namespaces";
  private static final String PREFIXES = "http://xml.org/sax/features/namespace-prefixes";

  private Transform()
  {
  }

  /** The handlers for a result */
  public static final class Output
  {
    public final ContentHandler content;
    public final LexicalHandler lexical;
    private final Result result;
    private OutputStream created;

    public Output(Result result, Properties properties) throws TransformerException
    {
      this.result = result;
      if (result instanceof SAXResult)
        {
          SAXResult r = (SAXResult) result;
          content = r.getHandler();
          if (content == null)
            throw new TransformerException("no handler in the SAXResult");
          lexical = r.getLexicalHandler() != null ? r.getLexicalHandler()
            : content instanceof LexicalHandler ? (LexicalHandler) content : null;
        }
      else if (result instanceof DOMResult)
        {
          DOMResult r = (DOMResult) result;
          TreeBuilder b = new TreeBuilder(r.getNode(), r.getNextSibling());
          content = b;
          lexical = b;
        }
      else if (result instanceof StreamResult)
        {
          StreamResult r = (StreamResult) result;
          Serializer s;
          try
            {
              if (r.getOutputStream() != null)
                s = new Serializer(r.getOutputStream(), properties);
              else if (r.getWriter() != null)
                s = new Serializer(r.getWriter(), properties);
              else
                {
                  created = open(r.getSystemId());
                  s = new Serializer(created, properties);
                }
            }
          catch (IOException e)
            {
              throw new TransformerException(e);
            }
          content = s;
          lexical = s;
        }
      else
        throw new TransformerException("unknown kind of result: " + result);
    }

    private static OutputStream open(String systemId) throws IOException, TransformerException
    {
      if (systemId == null)
        throw new TransformerException("no output in the StreamResult");
      return new FileOutputStream(systemId.startsWith("file:") ? new URL(systemId).getFile() : systemId);
    }

    /** Closes the file, if there is one, and passes the new tree on */
    public void close() throws TransformerException
    {
      if (result instanceof DOMResult && ((DOMResult) result).getNode() == null)
        ((DOMResult) result).setNode(((TreeBuilder) content).getRoot());
      if (created != null)
        try
          {
            OutputStream out = created;
            created = null;
            out.close();
          }
        catch (IOException e)
          {
            throw new TransformerException(e);
          }
    }

    /** After an error: closes the file and keeps quiet */
    public void abandon()
    {
      try
        {
          close();
        }
      catch (TransformerException e)
        {
        }
    }
  }

  /** The input of a source that is not a tree */
  static InputSource input(Source source) throws TransformerException
  {
    InputSource input = null;
    String systemId = source == null ? null : source.getSystemId();
    if (source instanceof SAXSource)
      input = ((SAXSource) source).getInputSource();
    else if (source instanceof StreamSource)
      {
        StreamSource s = (StreamSource) source;
        input = new InputSource();
        input.setByteStream(s.getInputStream());
        input.setCharacterStream(s.getReader());
        input.setPublicId(s.getPublicId());
      }
    if (input == null)
      input = new InputSource();
    if (input.getSystemId() == null && systemId != null)
      input.setSystemId(systemId);
    if (input.getByteStream() == null && input.getCharacterStream() == null && input.getSystemId() == null)
      throw new TransformerException("no input in the source");
    return input;
  }

  /**
   * Sends a source to handlers.
   * @param tree gets the DTD, or null
   */
  static void send(Source source, ContentHandler content, LexicalHandler lexical, TreeBuilder tree,
                   EntityResolver resolver, ErrorListener listener) throws TransformerException
  {
    try
      {
        if (source instanceof DOMSource)
          {
            Node node = ((DOMSource) source).getNode();
            if (node == null)
              node = new gnu.xml.dom.DomDocument();
            new TreeWalker(content, lexical).walk(node);
            return;
          }
        XMLReader reader = source instanceof SAXSource ? ((SAXSource) source).getXMLReader() : null;
        if (reader == null)
          {
            SAXParserFactory f = SAXParserFactory.newInstance();
            f.setNamespaceAware(true);
            reader = f.newSAXParser().getXMLReader();
          }
        else
          feature(reader, NAMESPACES, true);
        feature(reader, PREFIXES, false);
        if (lexical != null)
          try
            {
              reader.setProperty(LEXICAL, lexical);
            }
          catch (SAXException e)
            {
              // Then there are no comments
            }
        if (tree != null)
          {
            reader.setDTDHandler(tree);
            try
              {
                reader.setProperty(DECLARATIONS, tree);
              }
            catch (SAXException e)
              {
                // Then there are no identifiers
              }
          }
        reader.setContentHandler(content);
        if (resolver != null)
          reader.setEntityResolver(resolver);
        if (listener != null)
          reader.setErrorHandler(new Errors(listener));
        else if (reader.getErrorHandler() == null)
          reader.setErrorHandler(new Errors(null));
        reader.parse(input(source));
      }
    catch (SAXException e)
      {
        throw exception(e);
      }
    catch (IOException e)
      {
        throw new TransformerException(e);
      }
    catch (ParserConfigurationException e)
      {
        throw new TransformerException(e);
      }
  }

  private static void feature(XMLReader reader, String name, boolean on)
  {
    try
      {
        reader.setFeature(name, on);
      }
    catch (SAXNotRecognizedException e)
      {
      }
    catch (SAXNotSupportedException e)
      {
      }
  }

  /** Which elements lose the text that is only white space */
  public interface Spaces
  {
    boolean strip(String uri, String localName);
  }

  /**
   * The tree of a source, always a new one.
   * @param spaces null to keep all text
   */
  public static Document tree(Source source, Spaces spaces, EntityResolver resolver, ErrorListener listener)
    throws TransformerException
  {
    TreeBuilder b = new TreeBuilder(null, null);
    b.coalescing = true;
    if (spaces == null)
      send(source, b, b, b, resolver, listener);
    else
      {
        SpaceFilter f = new SpaceFilter(b, spaces);
        send(source, f, f, b, resolver, listener);
      }
    Document document = (Document) b.getRoot();
    if (source != null && source.getSystemId() != null)
      document.setDocumentURI(source.getSystemId());
    return document;
  }

  /** Writes a tree to a result */
  public static void write(Node node, Result result, Properties properties) throws TransformerException
  {
    Output output = new Output(result, properties);
    try
      {
        new TreeWalker(output.content, output.lexical).walk(node);
      }
    catch (SAXException e)
      {
        output.abandon();
        throw exception(e);
      }
    output.close();
  }

  public static TransformerException exception(SAXException e)
  {
    Exception inner = e.getException();
    if (inner instanceof TransformerException)
      return (TransformerException) inner;
    if (e instanceof org.xml.sax.SAXParseException)
      return new TransformerException(e.getMessage(), new Place((org.xml.sax.SAXParseException) e), e);
    return new TransformerException(inner != null ? (Throwable) inner : e);
  }

  /** A path or URL relative to a base, which may be null */
  public static String resolve(String base, String href)
  {
    if (base == null)
      return href;
    try
      {
        if (base.indexOf(':') < 2 || new File(base).isAbsolute() && !base.startsWith("file:"))
          base = new File(base).toURL().toString();
        return new URL(new URL(base), href).toString();
      }
    catch (IOException e)
      {
        return href;
      }
  }
}

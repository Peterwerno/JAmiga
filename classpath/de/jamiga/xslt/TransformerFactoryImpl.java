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

package de.jamiga.xslt;

import java.util.StringTokenizer;

import javax.xml.XMLConstants;
import javax.xml.transform.ErrorListener;
import javax.xml.transform.Source;
import javax.xml.transform.Templates;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerConfigurationException;
import javax.xml.transform.TransformerException;
import javax.xml.transform.URIResolver;
import javax.xml.transform.dom.DOMResult;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.sax.SAXResult;
import javax.xml.transform.sax.SAXSource;
import javax.xml.transform.sax.SAXTransformerFactory;
import javax.xml.transform.sax.TemplatesHandler;
import javax.xml.transform.sax.TransformerHandler;
import javax.xml.transform.stream.StreamResult;
import javax.xml.transform.stream.StreamSource;

import org.w3c.dom.Document;
import org.w3c.dom.Node;
import org.xml.sax.XMLFilter;

import de.jamiga.xml.EventTransformer;
import de.jamiga.xml.IdentityTransformer;
import de.jamiga.xml.Transform;
import de.jamiga.xml.TransformFilter;

/** What TransformerFactory.newInstance() gives */
public final class TransformerFactoryImpl extends SAXTransformerFactory
{
  private URIResolver resolver;
  private ErrorListener listener;
  private boolean secure;

  public Templates newTemplates(Source source) throws TransformerConfigurationException
  {
    return new Compiler(resolver, listener).compile(source);
  }

  public Transformer newTransformer(Source source) throws TransformerConfigurationException
  {
    return newTemplates(source).newTransformer();
  }

  public Transformer newTransformer() throws TransformerConfigurationException
  {
    return new IdentityTransformer(resolver, listener);
  }

  public TransformerHandler newTransformerHandler() throws TransformerConfigurationException
  {
    return new EventTransformer(newTransformer());
  }

  public TransformerHandler newTransformerHandler(Source source) throws TransformerConfigurationException
  {
    return new EventTransformer(newTransformer(source));
  }

  public TransformerHandler newTransformerHandler(Templates templates) throws TransformerConfigurationException
  {
    return new EventTransformer(templates.newTransformer());
  }

  public TemplatesHandler newTemplatesHandler() throws TransformerConfigurationException
  {
    return new EventTransformer(this);
  }

  public XMLFilter newXMLFilter(Source source) throws TransformerConfigurationException
  {
    return newXMLFilter(newTemplates(source));
  }

  public XMLFilter newXMLFilter(Templates templates) throws TransformerConfigurationException
  {
    return new TransformFilter(templates.newTransformer());
  }

  /** The stylesheet named by a document with &lt;?xml-stylesheet ...?&gt; */
  public Source getAssociatedStylesheet(Source source, String media, String title, String charset)
    throws TransformerConfigurationException
  {
    try
      {
        Node node = source instanceof DOMSource ? ((DOMSource) source).getNode() : null;
        if (node == null)
          node = Transform.tree(source, null, null, listener);
        Document document = node instanceof Document ? (Document) node : node.getOwnerDocument();
        for (Node n = document.getFirstChild(); n != null; n = n.getNextSibling())
          {
            if (n.getNodeType() != Node.PROCESSING_INSTRUCTION_NODE || !n.getNodeName().equals("xml-stylesheet"))
              continue;
            String data = n.getNodeValue(), type = value(data, "type"), href = value(data, "href");
            if (href == null || type == null || type.indexOf("xsl") < 0 && type.indexOf("xml") < 0
                || !fits(media, value(data, "media")) || !fits(title, value(data, "title"))
                || !fits(charset, value(data, "charset")))
              continue;
            String base = source.getSystemId() != null ? source.getSystemId() : document.getDocumentURI();
            if (href.startsWith("#"))
              {
                Node e = document.getElementById(href.substring(1));
                if (e != null)
                  return new DOMSource(e, base);
              }
            Source s = resolver == null ? null : resolver.resolve(href, base);
            return s != null ? s : new StreamSource(Transform.resolve(base, href));
          }
      }
    catch (TransformerException e)
      {
        throw new TransformerConfigurationException(e);
      }
    throw new TransformerConfigurationException("the document names no stylesheet");
  }

  private static boolean fits(String wanted, String value)
  {
    if (wanted == null || value == null)
      return wanted == null;
    StringTokenizer st = new StringTokenizer(value, ", ");
    while (st.hasMoreTokens())
      if (st.nextToken().equals(wanted))
        return true;
    return value.equals(wanted);
  }

  /** The value of name="value" */
  private static String value(String data, String name)
  {
    for (int i = data.indexOf(name); i >= 0; i = data.indexOf(name, i + 1))
      {
        int at = i + name.length();
        if (i > 0 && data.charAt(i - 1) > ' ')
          continue;
        while (at < data.length() && data.charAt(at) <= ' ')
          at++;
        if (at >= data.length() || data.charAt(at++) != '=')
          continue;
        while (at < data.length() && data.charAt(at) <= ' ')
          at++;
        int end = at < data.length() ? data.indexOf(data.charAt(at), at + 1) : -1;
        if (end > 0)
          return data.substring(at + 1, end);
      }
    return null;
  }

  public void setURIResolver(URIResolver resolver)
  {
    this.resolver = resolver;
  }

  public URIResolver getURIResolver()
  {
    return resolver;
  }

  public void setErrorListener(ErrorListener listener) throws IllegalArgumentException
  {
    if (listener == null)
      throw new IllegalArgumentException("no ErrorListener");
    this.listener = listener;
  }

  public ErrorListener getErrorListener()
  {
    return listener;
  }

  public void setFeature(String name, boolean value) throws TransformerConfigurationException
  {
    if (!XMLConstants.FEATURE_SECURE_PROCESSING.equals(name))
      throw new TransformerConfigurationException("unknown feature: " + name);
    secure = value;
  }

  public boolean getFeature(String name)
  {
    if (XMLConstants.FEATURE_SECURE_PROCESSING.equals(name))
      return secure;
    return StreamSource.FEATURE.equals(name) || StreamResult.FEATURE.equals(name) || DOMSource.FEATURE.equals(name)
      || DOMResult.FEATURE.equals(name) || SAXSource.FEATURE.equals(name) || SAXResult.FEATURE.equals(name)
      || FEATURE.equals(name) || FEATURE_XMLFILTER.equals(name);
  }

  public void setAttribute(String name, Object value) throws IllegalArgumentException
  {
    // Programs ask for the indentation of Xalan and go on without it
    if (!"indent-number".equals(name))
      throw new IllegalArgumentException("unknown attribute: " + name);
  }

  public Object getAttribute(String name) throws IllegalArgumentException
  {
    throw new IllegalArgumentException("unknown attribute: " + name);
  }
}

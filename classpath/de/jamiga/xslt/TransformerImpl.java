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

import javax.xml.transform.ErrorListener;
import javax.xml.transform.Result;
import javax.xml.transform.Source;
import javax.xml.transform.TransformerException;
import javax.xml.transform.URIResolver;
import javax.xml.transform.dom.DOMSource;

import org.w3c.dom.Node;
import org.xml.sax.SAXException;

import de.jamiga.xml.BaseTransformer;
import de.jamiga.xml.Transform;
import de.jamiga.xpath.NodeSet;

/** A transformer with a stylesheet */
final class TransformerImpl extends BaseTransformer
{
  private final Compiled sheet;

  TransformerImpl(Compiled sheet, URIResolver resolver, ErrorListener listener)
  {
    super(sheet.output, resolver, listener);
    this.sheet = sheet;
  }

  public void transform(Source source, Result result) throws TransformerException
  {
    try
      {
        run(source, result);
      }
    catch (TransformerException e)
      {
        if (listener != null)
          listener.fatalError(e);
        throw e;
      }
  }

  private void run(Source source, Result result) throws TransformerException
  {
    Node root = null;
    if (source instanceof DOMSource && sheet.spaces() == null)
      {
        root = ((DOMSource) source).getNode();
        if (root != null && root.getNodeType() != Node.DOCUMENT_NODE
            && root.getNodeType() != Node.DOCUMENT_FRAGMENT_NODE)
          root = null;	// it becomes a document of its own
      }
    if (root == null)
      root = Transform.tree(source, sheet.spaces(), null, listener);
    Transform.Output output = new Transform.Output(result, properties);
    boolean done = false;
    try
      {
        Out out = new Out(output.content, output.lexical);
        Run r = new Run(sheet, root, out, parameters, resolver, listener);
        output.content.startDocument();
        for (int i = 0; i < sheet.all.length; i++)
          r.global(sheet.all[i]);
        r.apply(new NodeSet(root), sheet.mode(null), null);
        out.flush();
        output.content.endDocument();
        done = true;
      }
    catch (SAXException e)
      {
        throw Transform.exception(e);
      }
    catch (RuntimeException e)
      {
        // Errors in expressions have no other way
        Throwable cause = e.getCause();
        if (cause instanceof SAXException)
          throw Transform.exception((SAXException) cause);
        throw cause instanceof TransformerException ? (TransformerException) cause : new TransformerException(e);
      }
    finally
      {
        if (!done)
          output.abandon();
      }
    output.close();
  }
}

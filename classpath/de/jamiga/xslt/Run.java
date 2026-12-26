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

import java.io.StringWriter;
import java.util.HashMap;
import java.util.Hashtable;
import java.util.Properties;

import javax.xml.transform.ErrorListener;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Source;
import javax.xml.transform.TransformerException;
import javax.xml.transform.URIResolver;
import javax.xml.transform.stream.StreamResult;
import javax.xml.transform.stream.StreamSource;

import org.w3c.dom.Document;
import org.w3c.dom.Node;
import org.xml.sax.SAXException;

import de.jamiga.xml.Transform;
import de.jamiga.xpath.Context;
import de.jamiga.xpath.Expr;
import de.jamiga.xpath.NodeSet;
import de.jamiga.xpath.Pattern;
import de.jamiga.xpath.XPathError;

/** One transformation: where it is, and what it has found out */
final class Run extends Context
{
  /** Stands in globals while a variable is being computed */
  private static final Object COMPUTING = new Object();

  final Compiled sheet;
  private final Hashtable parameters;
  private final URIResolver resolver;
  private final ErrorListener listener;
  final Node root;
  Out out;

  /** What the caller of the current template gave */
  Args args;
  Template template;
  Mode mode;
  /** A call that ends the template: done by call(), so that recursion does not need the stack */
  Template next;
  Args nextArgs;

  private final Object[] globals;
  /** For each Key: root of a tree to its values */
  private final HashMap[] keys;
  private final HashMap documents = new HashMap();
  private final HashMap ids = new HashMap();
  /** The owner of the nodes in fragments */
  private Document owner;
  /** For xsl:number: the last node counted, and its number */
  final Node[] counted;
  final int[] counts;

  Run(Compiled sheet, Node root, Out out, Hashtable parameters, URIResolver resolver, ErrorListener listener)
  {
    this.sheet = sheet;
    this.root = root;
    this.out = out;
    this.parameters = parameters;
    this.resolver = resolver;
    this.listener = listener;
    globals = new Object[sheet.globals];
    keys = new HashMap[sheet.keys.size()];
    counted = new Node[sheet.numbers];
    counts = new int[sheet.numbers];
    node = root;
    current = root;
  }

  static boolean matches(Pattern[] patterns, Node node, Run r)
  {
    for (int i = 0; i < patterns.length; i++)
      if (patterns[i].matches(node, r))
        return true;
    return false;
  }

  void run(Instr i) throws TransformerException, SAXException
  {
    for (; i != null; i = i.next)
      i.run(this);
  }

  /** Runs instructions for the text in their result */
  String string(Instr body) throws TransformerException, SAXException
  {
    if (body == null)
      return "";
    if (body.next == null && body instanceof Instr.Text)
      return ((Instr.Text) body).text;
    Out saved = out;
    out = new Out((Document) null);
    run(body);
    String s = out.string();
    out = saved;
    return s;
  }

  private Document owner()
  {
    if (owner == null)
      owner = new gnu.xml.dom.DomDocument();
    return owner;
  }

  Fragment fragment(Instr body) throws TransformerException, SAXException
  {
    if (body.next == null && body instanceof Instr.Text)
      return new Fragment(owner(), ((Instr.Text) body).text);
    Out saved = out;
    out = new Out(owner());
    run(body);
    Fragment f = out.fragment();
    out = saved;
    return f;
  }

  // ----- templates -----

  void call(Template t, Args args) throws TransformerException, SAXException
  {
    Object[] variables = this.variables;
    Args savedArgs = this.args;
    Template saved = template;
    while (t != null)
      {
        this.variables = t.slots == 0 ? null : new Object[t.slots];
        this.args = args;
        template = t;
        next = null;
        run(t.body);
        t = next;
        args = nextArgs;
        next = null;
      }
    this.variables = variables;
    this.args = savedArgs;
    template = saved;
  }

  /** xsl:apply-templates */
  void apply(NodeSet set, Mode mode, Args args) throws TransformerException, SAXException
  {
    Node savedNode = node;
    int savedPosition = position, savedSize = size;
    Mode savedMode = this.mode;
    size = set.size();
    this.mode = mode;
    for (int i = 0; i < set.size(); i++)
      {
        node = set.item(i);
        current = node;
        position = i + 1;
        apply(args, 0, Integer.MAX_VALUE);
      }
    node = savedNode;
    current = savedNode;
    position = savedPosition;
    size = savedSize;
    this.mode = savedMode;
  }

  /** Finds the template for the node */
  void apply(Args args, int lowest, int highest) throws TransformerException, SAXException
  {
    Template t = mode.find(node, this, lowest, highest);
    if (t != null)
      {
        call(t, args);
        return;
      }
    switch (node.getNodeType())
      {
      case Node.ELEMENT_NODE:
      case Node.DOCUMENT_NODE:
      case Node.DOCUMENT_FRAGMENT_NODE:
        if (node.getFirstChild() != null)
          apply(sheet.children.nodes(this), mode, null);
        break;
      case Node.TEXT_NODE:
      case Node.CDATA_SECTION_NODE:
      case Node.ATTRIBUTE_NODE:
        out.text(NodeSet.string(node));
      }
  }

  // ----- variables -----

  Object global(Global g)
  {
    Object value = globals[g.index];
    if (value == COMPUTING)
      throw new XPathError("$" + g.name + " needs itself");
    if (value != null)
      return value;
    globals[g.index] = COMPUTING;
    if (g.parameter)
      value = parameters.get(g.name);
    if (value != null)
      value = Expr.fromJava(value);
    else
      {
        Object[] savedVariables = variables;
        Node savedNode = node, savedCurrent = current;
        int savedPosition = position, savedSize = size;
        Args savedArgs = args;
        Template savedTemplate = template;
        Mode savedMode = mode;
        variables = new Object[g.slots];
        node = root;
        current = root;
        position = 1;
        size = 1;
        template = null;
        mode = sheet.mode(null);
        try
          {
            value = g.value.get(this);
          }
        catch (TransformerException e)
          {
            throw new XPathError(e);
          }
        catch (SAXException e)
          {
            throw new XPathError(e);
          }
        variables = savedVariables;
        node = savedNode;
        current = savedCurrent;
        position = savedPosition;
        size = savedSize;
        args = savedArgs;
        template = savedTemplate;
        mode = savedMode;
      }
    globals[g.index] = value;
    return value;
  }

  // ----- for the functions -----

  NodeSet key(Key key, String value, Node root)
  {
    HashMap trees = keys[key.index];
    if (trees == null)
      trees = keys[key.index] = new HashMap();
    HashMap map = (HashMap) trees.get(root);
    if (map == null)
      {
        map = key.build(root, this);
        trees.put(root, map);
      }
    return (NodeSet) map.get(value);
  }

  String id(Node node)
  {
    String id = (String) ids.get(node);
    if (id == null)
      {
        id = "N" + (ids.size() + 1);
        ids.put(node, id);
      }
    return id;
  }

  /** The document at a URI, or null */
  Document document(String href, String base)
  {
    String uri = Transform.resolve(base, href);
    if (documents.containsKey(uri))
      return (Document) documents.get(uri);
    Document d = null;
    try
      {
        Source source = resolver == null ? null : resolver.resolve(href, base);
        if (source == null)
          source = new StreamSource(uri);
        d = Transform.tree(source, sheet.spaces(), null, listener);
        if (d.getDocumentURI() == null)
          d.setDocumentURI(uri);
      }
    catch (TransformerException e)
      {
        TransformerException x = new TransformerException("document \"" + href + "\" cannot be read: " + e.getMessage(), e);
        try
          {
            if (listener != null)
              listener.error(x);
            else
              System.err.println(x.getMessage());
          }
        catch (TransformerException y)
          {
            throw new XPathError(y);
          }
      }
    documents.put(uri, d);
    return d;
  }

  void message(Fragment f, boolean terminate) throws TransformerException
  {
    String s = f.text();
    if (s == null)
      {
        StringWriter w = new StringWriter();
        Properties p = new Properties();
        p.setProperty(OutputKeys.METHOD, "xml");
        p.setProperty(OutputKeys.OMIT_XML_DECLARATION, "yes");
        Transform.write(f.item(0), new StreamResult(w), p);
        s = w.toString();
      }
    if (listener != null)
      listener.warning(new TransformerException(s));
    else
      System.err.println(s);
    if (terminate)
      throw new TransformerException("ended by xsl:message: " + s);
  }
}

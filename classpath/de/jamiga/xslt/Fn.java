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

import java.util.HashSet;

import javax.xml.xpath.XPathExpressionException;

import org.w3c.dom.Document;
import org.w3c.dom.DocumentType;
import org.w3c.dom.Entity;
import org.w3c.dom.Node;

import de.jamiga.xpath.Context;
import de.jamiga.xpath.Expr;
import de.jamiga.xpath.NodeSet;
import de.jamiga.xpath.Parser;
import de.jamiga.xpath.Path;
import de.jamiga.xpath.XPathError;

/** The functions that XSLT adds to those of XPath */
final class Fn extends Expr
{
  private static final int CURRENT = 0;
  private static final int KEY = 1;
  private static final int DOCUMENT = 2;
  private static final int FORMAT_NUMBER = 3;
  private static final int GENERATE_ID = 4;
  private static final int UNPARSED_ENTITY_URI = 5;
  private static final int SYSTEM_PROPERTY = 6;
  private static final int ELEMENT_AVAILABLE = 7;
  private static final int FUNCTION_AVAILABLE = 8;
  // From here on with a namespace: http://exslt.org
  private static final int NODE_SET = 9;
  private static final int OBJECT_TYPE = 10;
  private static final int DIFFERENCE = 11;
  private static final int INTERSECTION = 12;
  private static final int DISTINCT = 13;
  private static final int LEADING = 14;
  private static final int TRAILING = 15;
  private static final int HAS_SAME_NODE = 16;

  private static final String[] NAMES = { "current", "key", "document", "format-number", "generate-id",
                                          "unparsed-entity-uri", "system-property", "element-available",
                                          "function-available", "node-set", "object-type", "difference",
                                          "intersection", "distinct", "leading", "trailing", "has-same-node" };
  /** Fewest and most arguments */
  private static final String LIMITS = "0022122301111111111111222211222222";
  private static final int[] TYPES = { NODES, NODES, NODES, STRING, STRING, STRING, UNKNOWN, BOOLEAN, BOOLEAN,
                                      NODES, STRING, NODES, NODES, NODES, NODES, NODES, BOOLEAN };

  private static final String INSTRUCTIONS =
    " apply-imports apply-templates attribute call-template choose comment copy copy-of element fallback for-each if "
    + "message number processing-instruction text value-of variable ";

  private final int code;
  private final Expr[] args;
  private final Compiled sheet;
  /** The prefixes that hold where it is used: prefix and URI by turns */
  private final String[] scope;
  /** The stylesheet that it is in, for document() */
  private final Document source;

  private Fn(int code, Expr[] args, Compiled sheet, String[] scope, Document source)
  {
    this.code = code;
    this.args = args;
    this.sheet = sheet;
    this.scope = scope;
    this.source = source;
  }

  private static int find(String uri, String local)
  {
    int from = 0, to = NODE_SET;
    if (uri.length() > 0)
      {
        from = uri.equals("http://exslt.org/common") ? NODE_SET : uri.equals("http://exslt.org/sets") ? DIFFERENCE : to;
        to = from == NODE_SET ? DIFFERENCE : from == DIFFERENCE ? NAMES.length : to;
        if (from == to && (local.equals("node-set") || local.equals("nodeset"))
            && (uri.equals("urn:schemas-microsoft-com:xslt") || uri.startsWith("http://xml.apache.org/xalan")
                || uri.startsWith("http://icl.com/saxon")))
          return NODE_SET;
      }
    for (int i = from; i < to; i++)
      if (NAMES[i].equals(local))
        return i;
    return -1;
  }

  /** @return null if there is no such function */
  static Expr create(String uri, String local, Expr[] args, Compiled sheet, String[] scope, Document source)
    throws XPathExpressionException
  {
    int code = find(uri, local);
    if (code < 0)
      return null;
    int least = LIMITS.charAt(2 * code) - '0', most = LIMITS.charAt(2 * code + 1) - '0';
    if (args.length < least || args.length > most)
      throw new XPathExpressionException("wrong number of arguments for " + local + "()");
    return new Fn(code, args, sheet, scope, code == DOCUMENT ? source : null);
  }

  public int type()
  {
    return TYPES[code];
  }

  /** The name with the URI in place of the prefix */
  private String name(int i, Context c)
  {
    String s = args[i].string(c);
    int colon = s.indexOf(':');
    if (colon < 0)
      return s;
    String uri = Compiler.lookup(scope, s.substring(0, colon));
    if (uri == null)
      throw new XPathError("unknown prefix: " + s);
    return "{" + uri + "}" + s.substring(colon + 1);
  }

  public Object eval(Context c)
  {
    Run r = (Run) c;
    switch (code)
      {
      case CURRENT:
        return new NodeSet(c.current);
      case KEY:
        return key(r);
      case DOCUMENT:
        return document(r);
      case FORMAT_NUMBER:
        {
          String name = args.length < 3 ? "" : name(2, c);
          Numbers n = (Numbers) sheet.formats.get(name);
          if (n == null)
            {
              if (name.length() > 0)
                throw new XPathError("unknown xsl:decimal-format " + name);
              n = new Numbers();
            }
          return n.format(args[0].number(c), args[1].string(c));
        }
      case GENERATE_ID:
        {
          if (args.length == 0)
            return r.id(c.node);
          NodeSet set = args[0].nodes(c);
          return set.size() == 0 ? "" : r.id(set.item(0));
        }
      case UNPARSED_ENTITY_URI:
        {
          Document d = c.node instanceof Document ? (Document) c.node : c.node.getOwnerDocument();
          DocumentType t = d.getDoctype();
          Node e = t == null ? null : t.getEntities().getNamedItem(args[0].string(c));
          String s = e == null || ((Entity) e).getNotationName() == null ? null : ((Entity) e).getSystemId();
          return s == null ? "" : s;
        }
      case SYSTEM_PROPERTY:
        {
          String s = name(0, c);
          if (!s.startsWith("{"))
            s = System.getProperty(s);
          else if (s.equals("{" + Compiler.XSL + "}version"))
            return "1.0";
          else
            s = s.equals("{" + Compiler.XSL + "}vendor") ? "JAmiga"
              : s.equals("{" + Compiler.XSL + "}vendor-url") ? "https://jamiga.de/" : null;
          return s == null ? "" : s;
        }
      case ELEMENT_AVAILABLE:
        {
          String s = name(0, c), start = "{" + Compiler.XSL + "}";
          return valueOf(s.startsWith(start) && INSTRUCTIONS.indexOf(" " + s.substring(start.length()) + " ") >= 0);
        }
      case FUNCTION_AVAILABLE:
        {
          String s = name(0, c);
          int end = s.indexOf('}');
          return valueOf(end < 0 ? Parser.isFunction(s) || find("", s) >= 0
                         : find(s.substring(1, end), s.substring(end + 1)) >= 0);
        }
      case OBJECT_TYPE:
        {
          Object o = args[0].eval(c);
          return o instanceof Fragment ? "RTF" : o instanceof NodeSet ? "node-set" : o instanceof String ? "string"
            : o instanceof Boolean ? "boolean" : "number";
        }
      case DIFFERENCE:
      case INTERSECTION:
      case DISTINCT:
      case LEADING:
      case TRAILING:
        return set(args[0].nodes(c), args.length < 2 ? null : args[1].nodes(c));
      case HAS_SAME_NODE:
        {
          NodeSet a = args[0].nodes(c), b = args[1].nodes(c);
          for (int i = 0; i < a.size(); i++)
            if (contains(b, a.item(i)))
              return Boolean.TRUE;
          return Boolean.FALSE;
        }
      default:
        {
          Object o = args[0].eval(c);
          if (o instanceof NodeSet)
            return o;
          throw new XPathError("not a set of nodes: " + toString(o));
        }
      }
  }

  private static boolean contains(NodeSet set, Node node)
  {
    for (int i = 0; i < set.size(); i++)
      if (set.item(i) == node)
        return true;
    return false;
  }

  /** The functions that take nodes out of a */
  private NodeSet set(NodeSet a, NodeSet b)
  {
    NodeSet result = new NodeSet();
    if (code == DISTINCT)
      {
        HashSet seen = new HashSet();
        for (int i = 0; i < a.size(); i++)
          if (seen.add(a.string(i)))
            result.add(a.item(i));
        return result;
      }
    if (code == DIFFERENCE || code == INTERSECTION)
      {
        for (int i = 0; i < a.size(); i++)
          if (contains(b, a.item(i)) == (code == INTERSECTION))
            result.add(a.item(i));
        return result;
      }
    // What is before or behind the first node of b
    if (b.size() == 0)
      return a;
    int at = 0;
    while (at < a.size() && a.item(at) != b.item(0))
      at++;
    if (at < a.size())
      for (int i = code == LEADING ? 0 : at + 1; i < (code == LEADING ? at : a.size()); i++)
        result.add(a.item(i));
    return result;
  }

  private NodeSet key(Run r)
  {
    String name = name(0, r);
    Key key = (Key) sheet.keys.get(name);
    if (key == null)
      throw new XPathError("unknown xsl:key " + name);
    Node root = Path.root(r.node);
    Object o = args[1].eval(r);
    NodeSet found;
    if (!(o instanceof NodeSet))
      {
        found = r.key(key, toString(o), root);
        return found == null ? new NodeSet() : found;
      }
    NodeSet all = new NodeSet(), set = (NodeSet) o;
    for (int i = 0; i < set.size(); i++)
      {
        found = r.key(key, set.string(i), root);
        if (found != null)
          all.addAll(found);
      }
    all.order();
    return all;
  }

  private NodeSet document(Run r)
  {
    Object o = args[0].eval(r);
    String base = null;
    if (args.length > 1)
      {
        NodeSet set = args[1].nodes(r);
        if (set.size() > 0)
          base = base(set.item(0));
      }
    NodeSet all = new NodeSet();
    if (!(o instanceof NodeSet) || o instanceof Fragment)
      {
        add(toString(o), args.length > 1 ? base : source.getDocumentURI(), args.length > 1, r, all);
        return all;
      }
    NodeSet set = (NodeSet) o;
    for (int i = 0; i < set.size(); i++)
      add(set.string(i), args.length > 1 ? base : base(set.item(i)), true, r, all);
    all.order();
    return all;
  }

  private static String base(Node node)
  {
    return (node instanceof Document ? (Document) node : node.getOwnerDocument()).getDocumentURI();
  }

  private void add(String href, String base, boolean other, Run r, NodeSet to)
  {
    int fragment = href.indexOf('#');
    if (fragment >= 0)
      href = href.substring(0, fragment);
    Node d = href.length() == 0 && !other ? source : (Node) r.document(href, base);
    if (d != null)
      to.add(d);
  }
}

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

package de.jamiga.xpath;

import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;

/** A step of a path: axis, node test and predicates */
final class Step
{
  static final int CHILD = 0;
  static final int DESCENDANT = 1;
  static final int DESCENDANT_OR_SELF = 2;
  static final int SELF = 3;
  static final int ATTRIBUTE = 4;
  static final int NAMESPACE = 5;
  static final int FOLLOWING = 6;
  static final int FOLLOWING_SIBLING = 7;
  static final int PARENT = 8;
  /** From here on backwards */
  static final int ANCESTOR = 9;
  static final int ANCESTOR_OR_SELF = 10;
  static final int PRECEDING = 11;
  static final int PRECEDING_SIBLING = 12;
  static final String[] AXES = { "child", "descendant", "descendant-or-self", "self", "attribute", "namespace",
                                 "following", "following-sibling", "parent", "ancestor", "ancestor-or-self",
                                 "preceding", "preceding-sibling" };

  static final int NODE = 0;
  static final int TEXT = 1;
  static final int COMMENT = 2;
  /** with a target in local, or null */
  static final int PI = 3;
  static final int ANY = 4;
  static final int ANY_IN_URI = 5;
  static final int NAME = 6;

  int axis;
  final int test;
  /** "" for none */
  final String uri;
  final String local;
  Expr[] predicates;
  /** Whether a predicate asks for the position */
  boolean positional;

  private static final Expr[] NONE = new Expr[0];

  Step(int axis, int test, String uri, String local)
  {
    this.axis = axis;
    this.test = test;
    this.uri = uri;
    this.local = local;
    predicates = NONE;
  }

  void add(Expr predicate, boolean asksPosition)
  {
    Expr[] p = new Expr[predicates.length + 1];
    System.arraycopy(predicates, 0, p, 0, p.length - 1);
    p[p.length - 1] = predicate;
    predicates = p;
    int type = predicate.type();
    positional |= asksPosition || type == Expr.NUMBER || type == Expr.UNKNOWN;
  }

  boolean isAny()
  {
    return axis == DESCENDANT_OR_SELF && test == NODE && predicates.length == 0;
  }

  /** Whether the results of several nodes have to be sorted */
  boolean ordered()
  {
    return axis == ATTRIBUTE || axis == SELF;
  }

  static boolean isText(int type)
  {
    return type == Node.TEXT_NODE || type == Node.CDATA_SECTION_NODE;
  }

  /** For XPath, pieces of text next to each other are one node: the first of them */
  private static boolean continues(Node text)
  {
    Node before = text.getPreviousSibling();
    return before != null && isText(before.getNodeType());
  }

  boolean test(Node node)
  {
    int type = node.getNodeType();
    switch (test)
      {
      case NODE:
        return type != Node.DOCUMENT_TYPE_NODE && !(isText(type) && continues(node));
      case TEXT:
        return isText(type) && !continues(node);
      case COMMENT:
        return type == Node.COMMENT_NODE;
      case PI:
        return type == Node.PROCESSING_INSTRUCTION_NODE && (local == null || local.equals(node.getNodeName()));
      }
    if (type != (axis == ATTRIBUTE || axis == NAMESPACE ? Node.ATTRIBUTE_NODE : Node.ELEMENT_NODE))
      return false;
    if (test == ANY)
      return true;
    if (axis == NAMESPACE)
      {
        String name = node.getNodeName();
        return test == NAME && local.equals(name.length() == 5 ? "" : name.substring(6));
      }
    if (test == NAME && !local.equals(NodeSet.localName(node)))
      return false;
    String u = node.getNamespaceURI();
    return u == null ? uri.length() == 0 : uri.equals(u);
  }

  /** Adds the nodes for one context node, in document order */
  void select(Node context, NodeSet to, Context c)
  {
    int start = to.size();
    walk(context, to);
    if (predicates.length > 0)
      filter(to, start, c);
    if (axis >= ANCESTOR)
      to.reverse(start);
  }

  void filter(NodeSet set, int start, Context c)
  {
    Node node = c.node;
    int position = c.position, size = c.size;
    for (int p = 0; p < predicates.length; p++)
      {
        Expr e = predicates[p];
        int type = e.type(), end = set.size(), good = start;
        if (e instanceof Constant && type == Expr.NUMBER)
          {
            double d = ((Constant) e).number;
            if (d >= 1 && d <= end - start && d == (int) d)
              set.set(good++, set.item(start + (int) d - 1));
            set.cut(good);
            continue;
          }
        c.size = end - start;
        for (int i = start; i < end; i++)
          {
            Node n = set.item(i);
            c.node = n;
            c.position = i - start + 1;
            boolean ok;
            if (type == Expr.BOOLEAN || type == Expr.NODES || type == Expr.STRING)
              ok = e.bool(c);
            else
              {
                Object o = e.eval(c);
                ok = o instanceof Double ? ((Double) o).doubleValue() == c.position : Expr.toBoolean(o);
              }
            if (ok)
              set.set(good++, n);
          }
        set.cut(good);
      }
    c.node = node;
    c.position = position;
    c.size = size;
  }

  private void walk(Node context, NodeSet to)
  {
    boolean attribute = context.getNodeType() == Node.ATTRIBUTE_NODE;
    switch (axis)
      {
      case SELF:
        if (test(context))
          to.add(context);
        break;
      case CHILD:
        if (!attribute)
          children(context, to);
        break;
      case DESCENDANT_OR_SELF:
        if (test(context))
          to.add(context);
        // fall through
      case DESCENDANT:
        if (!attribute)
          down(context, to);
        break;
      case PARENT:
        {
          Node p = NodeSet.parent(context);
          if (p != null && test(p))
            to.add(p);
          break;
        }
      case ANCESTOR_OR_SELF:
        if (test(context))
          to.add(context);
        // fall through
      case ANCESTOR:
        for (Node p = NodeSet.parent(context); p != null; p = p.getParentNode())
          if (test(p))
            to.add(p);
        break;
      case FOLLOWING_SIBLING:
        if (!attribute)
          for (Node n = context.getNextSibling(); n != null; n = n.getNextSibling())
            if (test(n))
              to.add(n);
        break;
      case PRECEDING_SIBLING:
        if (!attribute)
          for (Node n = context.getPreviousSibling(); n != null; n = n.getPreviousSibling())
            if (test(n))
              to.add(n);
        break;
      case FOLLOWING:
        if (attribute)
          {
            context = NodeSet.parent(context);
            down(context, to);
          }
        for (Node p = context; p != null; p = p.getParentNode())
          for (Node n = p.getNextSibling(); n != null; n = n.getNextSibling())
            {
              if (test(n))
                to.add(n);
              down(n, to);
            }
        break;
      case PRECEDING:
        if (attribute)
          context = NodeSet.parent(context);
        for (Node p = context; p != null; p = p.getParentNode())
          for (Node n = p.getPreviousSibling(); n != null; n = n.getPreviousSibling())
            {
              up(n, to);
              if (test(n))
                to.add(n);
            }
        break;
      case ATTRIBUTE:
        {
          NamedNodeMap map = context.getAttributes();
          int len = map == null ? 0 : map.getLength();
          for (int i = 0; i < len; i++)
            {
              Node a = map.item(i);
              if (!NodeSet.isNamespace(a) && test(a))
                to.add(a);
            }
          break;
        }
      case NAMESPACE:
        {
          if (context.getNodeType() != Node.ELEMENT_NODE)
            break;
          int start = to.size();
          for (Node p = context; p != null; p = p.getParentNode())
            {
              NamedNodeMap map = p.getAttributes();
              int len = map == null ? 0 : map.getLength();
          search:
              for (int i = 0; i < len; i++)
                {
                  Node a = map.item(i);
                  if (!NodeSet.isNamespace(a) || !test(a))
                    continue;
                  for (int j = start; j < to.size(); j++)
                    if (to.item(j).getNodeName().equals(a.getNodeName()))
                      continue search;
                  to.add(a);
                }
            }
          // xmlns="" takes a namespace away
          int good = start;
          for (int i = start; i < to.size(); i++)
            if (to.item(i).getNodeValue().length() > 0)
              to.set(good++, to.item(i));
          to.cut(good);
        }
      }
  }

  private void children(Node context, NodeSet to)
  {
    for (Node n = context.getFirstChild(); n != null; n = n.getNextSibling())
      if (n.getNodeType() == Node.ENTITY_REFERENCE_NODE)
        children(n, to);
      else if (test(n))
        to.add(n);
  }

  private void down(Node context, NodeSet to)
  {
    int type = context.getNodeType();
    if (type == Node.TEXT_NODE || type == Node.DOCUMENT_TYPE_NODE)
      return;
    for (Node n = context.getFirstChild(); n != null; n = n.getNextSibling())
      {
        if (test(n))
          to.add(n);
        down(n, to);
      }
  }

  private void up(Node context, NodeSet to)
  {
    if (context.getNodeType() == Node.DOCUMENT_TYPE_NODE)
      return;
    for (Node n = context.getLastChild(); n != null; n = n.getPreviousSibling())
      {
        up(n, to);
        if (test(n))
          to.add(n);
      }
  }

  // ----- patterns -----

  /** Whether select() of the parent gives the node */
  boolean matches(Node node, Context c)
  {
    if (axis == DESCENDANT_OR_SELF)
      return true;
    boolean attribute = node.getNodeType() == Node.ATTRIBUTE_NODE;
    if (attribute != (axis == ATTRIBUTE) || !test(node) || attribute && NodeSet.isNamespace(node))
      return false;
    Node parent = NodeSet.parent(node);
    if (parent == null)
      return false;
    if (predicates.length == 0)
      return true;
    if (positional)
      {
        NodeSet all = new NodeSet();
        select(parent, all, c);
        for (int i = 0; i < all.size(); i++)
          if (all.item(i) == node)
            return true;
        return false;
      }
    return accepts(node, c);
  }

  /** Predicates that do not ask for the position */
  boolean accepts(Node node, Context c)
  {
    Node saved = c.node;
    c.node = node;
    boolean ok = true;
    for (int i = 0; ok && i < predicates.length; i++)
      ok = predicates[i].bool(c);
    c.node = saved;
    return ok;
  }
}

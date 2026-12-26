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

import java.util.ArrayList;

import javax.xml.xpath.XPathExpressionException;

import org.w3c.dom.Node;

/** A pattern of XSLT, one of those between the "|" */
public final class Pattern
{
  /** With key() or id() at the front */
  private final Expr first;
  private final boolean absolute;
  private final Step[] steps;

  private Pattern(Path p, Expr first)
  {
    this.first = first;
    absolute = p != null && p.absolute;
    steps = p == null ? new Step[0] : p.steps;
  }

  public static Pattern[] parse(String source, Names names) throws XPathExpressionException
  {
    ArrayList list = new ArrayList();
    add(Parser.parse(source, names), list, source);
    Pattern[] p = new Pattern[list.size()];
    list.toArray(p);
    return p;
  }

  private static void add(Expr e, ArrayList to, String source) throws XPathExpressionException
  {
    if (e instanceof Operator && ((Operator) e).op == Operator.UNION)
      {
        add(((Operator) e).a, to, source);
        add(((Operator) e).b, to, source);
        return;
      }
    if (!(e instanceof Path))
      {
        if (e.type() != Expr.NODES)
          throw new XPathExpressionException("not a pattern: " + source);
        to.add(new Pattern(null, e));
        return;
      }
    Path p = (Path) e;
    for (int i = 0; i < p.steps.length; i++)
      {
        int axis = p.steps[i].axis;
        if (axis != Step.CHILD && axis != Step.ATTRIBUTE && axis != Step.DESCENDANT && !p.steps[i].isAny())
          throw new XPathExpressionException("not a pattern: " + source);
      }
    to.add(new Pattern(p, p.first));
  }

  /** As in XSLT 1.0, 5.5 */
  public double priority()
  {
    if (first != null || steps.length != 1 || absolute || steps[0].predicates.length > 0)
      return 0.5;
    switch (steps[0].test)
      {
      case Step.NAME:
        return 0;
      case Step.PI:
        return steps[0].local == null ? -0.5 : 0;
      case Step.ANY_IN_URI:
        return -0.25;
      default:
        return -0.5;
      }
  }

  /** The local name of the elements that can match, or null for others */
  public String elementName()
  {
    if (steps.length == 0)
      return null;
    Step s = steps[steps.length - 1];
    return s.axis != Step.ATTRIBUTE && s.test == Step.NAME ? s.local : null;
  }

  public boolean matches(Node node, Context c)
  {
    return matches(steps.length - 1, node, c);
  }

  private static boolean isRoot(Node node)
  {
    int type = node.getNodeType();
    return type == Node.DOCUMENT_NODE || type == Node.DOCUMENT_FRAGMENT_NODE;
  }

  private boolean matches(int i, Node node, Context c)
  {
    if (node == null)
      return false;
    if (i < 0)
      {
        if (first == null)
          return !absolute || isRoot(node);
        Node saved = c.node;
        c.node = node;
        NodeSet set = first.nodes(c);
        c.node = saved;
        for (int j = 0; j < set.size(); j++)
          if (set.item(j) == node)
            return true;
        return false;
      }
    Step s = steps[i];
    if (s.isAny())
      {
        for (Node n = node; n != null; n = NodeSet.parent(n))
          if (matches(i - 1, n, c))
            return true;
        return false;
      }
    int axis = s.axis;
    boolean below = axis == Step.DESCENDANT;
    if (below)
      {
        // Predicates count among the children: there are none that count here
        if (node.getNodeType() == Node.ATTRIBUTE_NODE || isRoot(node) || !s.test(node)
            || s.predicates.length > 0 && !s.accepts(node, c))
          return false;
      }
    else if (!s.matches(node, c))
      return false;
    if (i == 0 && first == null && !absolute)
      return true;
    Node parent = NodeSet.parent(node);
    if (!below)
      return matches(i - 1, parent, c);
    for (; parent != null; parent = parent.getParentNode())
      if (matches(i - 1, parent, c))
        return true;
    return false;
  }
}

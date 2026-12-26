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

import org.w3c.dom.Node;

/** A location path */
public final class Path extends Expr
{
  /** Where it starts, or null for the context node or the root */
  final Expr first;
  final boolean absolute;
  Step[] steps;

  Path(Expr first, boolean absolute, Step[] steps)
  {
    this.first = first;
    this.absolute = absolute;
    this.steps = steps;
  }

  /** "//x" is descendant::x, but not with positions */
  void simplify()
  {
    int n = 0;
    for (int i = 0; i < steps.length; i++)
      {
        Step s = steps[i];
        if (n > 0 && s.axis == Step.CHILD && !s.positional && steps[n - 1].isAny())
          {
            s.axis = Step.DESCENDANT;
            steps[n - 1] = s;
          }
        else
          steps[n++] = s;
      }
    if (n < steps.length)
      {
        Step[] s = new Step[n];
        System.arraycopy(steps, 0, s, 0, n);
        steps = s;
      }
  }

  public int type()
  {
    return NODES;
  }

  /** The root of the tree that a node is in */
  public static Node root(Node node)
  {
    if (node.getNodeType() != Node.ATTRIBUTE_NODE && node.getOwnerDocument() != null)
      {
        // Usually it is the document
        Node document = node.getOwnerDocument();
        for (Node p = node; ; node = p)
          {
            p = p.getParentNode();
            if (p == document)
              return p;
            if (p == null)
              return node;
          }
      }
    for (Node p = node; p != null; p = NodeSet.parent(p))
      node = p;
    return node;
  }

  public Object eval(Context c)
  {
    return nodes(c);
  }

  public NodeSet nodes(Context c)
  {
    NodeSet set = null;
    Node one = null;
    if (first != null)
      set = first.nodes(c);
    else
      one = absolute ? root(c.node) : c.node;
    if (steps.length == 0)
      return set != null ? set : new NodeSet(one);
    for (int i = 0; i < steps.length; i++)
      {
        Step s = steps[i];
        NodeSet result = new NodeSet();
        if (one != null)
          s.select(one, result, c);
        else
          {
            int size = set.size();
            // Nodes that are inside of each other give results out of order
            boolean nested = !s.ordered();
            if (nested && s.axis <= Step.DESCENDANT_OR_SELF)
              {
                nested = false;
                for (int j = 1; j < size && !nested; j++)
                  nested = contains(set.item(j - 1), set.item(j));
              }
            for (int j = 0; j < size; j++)
              s.select(set.item(j), result, c);
            if (nested && size > 1)
              result.order();
          }
        set = result;
        one = null;
        if (set.size() == 0)
          break;
      }
    return set;
  }

  private static boolean contains(Node outer, Node inner)
  {
    if (outer.getFirstChild() == null)
      return false;
    for (Node p = NodeSet.parent(inner); p != null; p = p.getParentNode())
      if (p == outer)
        return true;
    return false;
  }

  public String string(Context c)
  {
    // The value of an attribute, without a set for it
    if (first == null && steps.length == 1 && steps[0].axis == Step.ATTRIBUTE && steps[0].test == Step.NAME
        && steps[0].predicates.length == 0 && !absolute && c.node.getNodeType() == Node.ELEMENT_NODE)
      {
        Step s = steps[0];
        org.w3c.dom.Element e = (org.w3c.dom.Element) c.node;
        return s.uri.length() == 0 ? e.getAttribute(s.local) : e.getAttributeNS(s.uri, s.local);
      }
    return nodes(c).string();
  }
}

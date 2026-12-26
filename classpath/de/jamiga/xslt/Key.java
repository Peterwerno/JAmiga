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

import java.util.ArrayList;
import java.util.HashMap;

import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;

import de.jamiga.xpath.Expr;
import de.jamiga.xpath.NodeSet;
import de.jamiga.xpath.Pattern;

/** All xsl:key of a name */
final class Key
{
  final int index;
  /** Pattern[] and Expr by turns */
  private final ArrayList parts = new ArrayList();

  Key(int index)
  {
    this.index = index;
  }

  void add(Pattern[] match, Expr use)
  {
    parts.add(match);
    parts.add(use);
  }

  /** Value to NodeSet for a whole tree */
  HashMap build(Node root, Run r)
  {
    HashMap map = new HashMap();
    Node node = r.node, current = r.current;
    int position = r.position, size = r.size;
    r.position = 1;
    r.size = 1;
    visit(root, r, map);
    r.node = node;
    r.current = current;
    r.position = position;
    r.size = size;
    return map;
  }

  private void visit(Node node, Run r, HashMap map)
  {
    int type = node.getNodeType();
    if (type == Node.DOCUMENT_TYPE_NODE)
      return;
    for (int i = 0; i < parts.size(); i += 2)
      if (Run.matches((Pattern[]) parts.get(i), node, r))
        {
          r.node = node;
          r.current = node;
          Object o = ((Expr) parts.get(i + 1)).eval(r);
          if (o instanceof NodeSet)
            for (int j = 0; j < ((NodeSet) o).size(); j++)
              put(map, ((NodeSet) o).string(j), node);
          else
            put(map, Expr.toString(o), node);
        }
    if (type == Node.ELEMENT_NODE && node.hasAttributes())
      {
        NamedNodeMap atts = node.getAttributes();
        for (int i = 0; i < atts.getLength(); i++)
          visit(atts.item(i), r, map);
      }
    if (type != Node.ATTRIBUTE_NODE)
      for (Node n = node.getFirstChild(); n != null; n = n.getNextSibling())
        visit(n, r, map);
  }

  private static void put(HashMap map, String value, Node node)
  {
    NodeSet set = (NodeSet) map.get(value);
    if (set == null)
      map.put(value, new NodeSet(node));
    else if (set.item(set.size() - 1) != node)
      set.add(node);
  }
}

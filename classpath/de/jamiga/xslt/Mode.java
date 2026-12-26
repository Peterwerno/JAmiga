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

import org.w3c.dom.Node;

import de.jamiga.xpath.NodeSet;

/** The rules of a mode */
final class Mode
{
  final String name;
  /** The best one first */
  private final ArrayList rules = new ArrayList();
  /** Local name of an element to the rules that may match */
  private final HashMap byName = new HashMap();
  private Rule[] others;

  Mode(String name)
  {
    this.name = name;
  }

  void add(Rule rule)
  {
    int i = 0;
    while (i < rules.size() && ((Rule) rules.get(i)).isBefore(rule))
      i++;
    rules.add(i, rule);
  }

  /** After the last add() */
  void complete()
  {
    others = select(null);
    for (int i = 0; i < rules.size(); i++)
      {
        String s = ((Rule) rules.get(i)).pattern.elementName();
        if (s != null && !byName.containsKey(s))
          byName.put(s, select(s));
      }
  }

  private Rule[] select(String name)
  {
    ArrayList list = new ArrayList();
    for (int i = 0; i < rules.size(); i++)
      {
        String s = ((Rule) rules.get(i)).pattern.elementName();
        if (s == null || s.equals(name))
          list.add(rules.get(i));
      }
    Rule[] r = new Rule[list.size()];
    list.toArray(r);
    return r;
  }

  /** The template for a node, or null for the built-in ones */
  Template find(Node node, Run r, int lowest, int highest)
  {
    Rule[] list = null;
    if (node.getNodeType() == Node.ELEMENT_NODE)
      list = (Rule[]) byName.get(NodeSet.localName(node));
    if (list == null)
      list = others;
    for (int i = 0; i < list.length; i++)
      {
        Rule rule = list[i];
        if (rule.template.precedence <= highest && rule.template.precedence >= lowest
            && rule.pattern.matches(node, r))
          return rule.template;
      }
    return null;
  }
}

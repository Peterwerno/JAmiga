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

import org.w3c.dom.Attr;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

import gnu.xml.dom.DomNode;

/** Nodes in document order, none of them twice */
public class NodeSet implements NodeList
{
  private Node[] nodes;
  private int size;

  public NodeSet()
  {
    nodes = new Node[8];
  }

  public NodeSet(Node node)
  {
    nodes = new Node[] { node };
    size = 1;
  }

  public final int size()
  {
    return size;
  }

  public int getLength()
  {
    return size;
  }

  public Node item(int i)
  {
    return i >= 0 && i < size ? nodes[i] : null;
  }

  /** The string value of the first node */
  public String string()
  {
    return size == 0 ? "" : string(0);
  }

  /** The string value of one of them */
  public String string(int i)
  {
    return string(item(i));
  }

  /** At the end, without a check */
  public final void add(Node node)
  {
    if (size == nodes.length)
      {
        Node[] n = new Node[2 * size + 6];
        System.arraycopy(nodes, 0, n, 0, size);
        nodes = n;
      }
    nodes[size++] = node;
  }

  final void set(int i, Node node)
  {
    nodes[i] = node;
  }

  final void cut(int size)
  {
    this.size = size;
  }

  final void reverse(int from)
  {
    for (int i = from, j = size - 1; i < j; i++, j--)
      {
        Node n = nodes[i];
        nodes[i] = nodes[j];
        nodes[j] = n;
      }
  }

  public final void addAll(NodeSet other)
  {
    for (int i = 0; i < other.size; i++)
      add(other.item(i));
  }

  /** Sorts the nodes and drops what is there twice */
  public final void order()
  {
    int i = 1;
    while (i < size && compare(nodes[i - 1], nodes[i]) < 0)
      i++;
    if (i >= size)
      return;	// the usual case
    sort(nodes, new Node[size], 0, size);
    int n = 1;
    for (i = 1; i < size; i++)
      if (nodes[i] != nodes[n - 1])
        nodes[n++] = nodes[i];
    size = n;
  }

  private static void sort(Node[] a, Node[] help, int from, int to)
  {
    if (to - from < 2)
      return;
    int middle = (from + to) >> 1;
    sort(a, help, from, middle);
    sort(a, help, middle, to);
    if (compare(a[middle - 1], a[middle]) <= 0)
      return;
    System.arraycopy(a, from, help, from, middle - from);
    int i = from, j = middle, k = from;
    while (i < middle)
      if (j < to && compare(a[j], help[i]) < 0)
        a[k++] = a[j++];
      else
        a[k++] = help[i++];
  }

  // ----- nodes -----

  public static Node parent(Node node)
  {
    return node.getNodeType() == Node.ATTRIBUTE_NODE ? ((Attr) node).getOwnerElement() : node.getParentNode();
  }

  private static int depth(Node node)
  {
    int d = 0;
    if (node instanceof DomNode)
      {
        if (node.getNodeType() == Node.ATTRIBUTE_NODE)
          {
            // Its own depth is that of the time when it was set
            node = parent(node);
            d = 1;
          }
        return node == null ? 0 : ((DomNode) node).depth + d;
      }
    while ((node = parent(node)) != null)
      d++;
    return d;
  }

  /** Less than 0 if a comes before b */
  public static int compare(Node a, Node b)
  {
    if (a == b)
      return 0;
    int da = depth(a), db = depth(b), d = da - db;
    for (; da > db; da--)
      a = parent(a);
    for (; db > da; db--)
      b = parent(b);
    if (a == b)
      return d;
    while (true)
      {
        Node pa = parent(a), pb = parent(b);
        if (pa == pb && pa != null)
          break;
        if (pa == null || pb == null)
          return System.identityHashCode(a) < System.identityHashCode(b) ? -1 : 1;	// different trees
        a = pa;
        b = pb;
      }
    boolean aa = a.getNodeType() == Node.ATTRIBUTE_NODE, ab = b.getNodeType() == Node.ATTRIBUTE_NODE;
    if (aa != ab)
      return aa ? -1 : 1;
    if (a instanceof DomNode)
      return ((DomNode) a).index - ((DomNode) b).index;
    if (aa)
      return a.getNodeName().compareTo(b.getNodeName());
    while ((a = a.getNextSibling()) != null)
      if (a == b)
        return -1;
    return 1;
  }

  /** The string value of a node */
  public static String string(Node node)
  {
    switch (node.getNodeType())
      {
      case Node.DOCUMENT_NODE:
      case Node.DOCUMENT_FRAGMENT_NODE:
      case Node.ELEMENT_NODE:
      case Node.ENTITY_REFERENCE_NODE:
        {
          Node child = node.getFirstChild();
          if (child == null)
            return "";
          if (child.getNextSibling() == null)
            {
              int type = child.getNodeType();
              if (type == Node.TEXT_NODE || type == Node.CDATA_SECTION_NODE)
                return child.getNodeValue();
            }
          StringBuffer b = new StringBuffer();
          strings(child, b);
          return b.toString();
        }
      case Node.TEXT_NODE:
      case Node.CDATA_SECTION_NODE:
        {
          // Several pieces are one node for XPath
          String s = node.getNodeValue();
          while ((node = node.getNextSibling()) != null && Step.isText(node.getNodeType()))
            s = s + node.getNodeValue();
          return s;
        }
      default:
        {
          String s = node.getNodeValue();
          return s == null ? "" : s;
        }
      }
  }

  private static void strings(Node node, StringBuffer to)
  {
    for (; node != null; node = node.getNextSibling())
      switch (node.getNodeType())
        {
        case Node.TEXT_NODE:
        case Node.CDATA_SECTION_NODE:
          to.append(node.getNodeValue());
          break;
        case Node.ELEMENT_NODE:
        case Node.ENTITY_REFERENCE_NODE:
          strings(node.getFirstChild(), to);
        }
  }

  public static String localName(Node node)
  {
    String s = node.getLocalName();
    if (s == null)
      {
        s = node.getNodeName();
        s = s.substring(s.indexOf(':') + 1);
      }
    return s;
  }

  public static boolean isNamespace(Node attribute)
  {
    String name = attribute.getNodeName();
    return name.startsWith("xmlns") && (name.length() == 5 || name.charAt(5) == ':');
  }
}

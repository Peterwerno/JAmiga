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

package gnu.xml.dom;

import java.util.ArrayList;

import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

/**
 * The result of getElementsByTagName(). JAmiga's own: the one of GNU
 * Classpath searched the tree again for each item and was told each change
 * by events. This one searches on from the item found last, and starts again
 * when an element came or went (DomDocument.changes).
 */
final class TagList implements NodeList
{
  private final DomNode root;
  private final DomDocument document;
  private final String uri;
  private final String name;
  private final ArrayList found = new ArrayList();
  /** Where the search goes on, null at the end */
  private DomNode at;
  private int changes;

  /** @param uri null: name is a qualified name */
  TagList(DomNode root, String uri, String name)
  {
    this.root = root;
    document = root instanceof DomDocument ? (DomDocument) root : root.owner;
    this.uri = uri;
    this.name = name;
    at = root;
    changes = document.changes;
  }

  private void search(int count)
  {
    if (changes != document.changes)
      {
        found.clear();
        at = root;
        changes = document.changes;
      }
    while (at != null && found.size() < count)
      {
        DomNode node = at;
        if (node.first != null && node.nodeType != Node.DOCUMENT_TYPE_NODE)
          node = node.first;
        else
          {
            while (node != root && node.next == null)
              node = node.parent;
            if (node == root)
              {
                at = null;
                return;
              }
            node = node.next;
          }
        at = node;
        if (node.nodeType == Node.ELEMENT_NODE && matches(node))
          found.add(node);
      }
  }

  private boolean matches(DomNode node)
  {
    if (uri == null)
      return name.equals(node.getNodeName()) || name.equals("*");
    if (!name.equals("*") && !name.equals(node.getLocalName()))
      return false;
    if (uri.equals("*"))
      return true;
    String u = node.getNamespaceURI();
    return uri.equals(u == null ? "" : u);
  }

  public synchronized Node item(int index)
  {
    if (index < 0)
      return null;
    search(index + 1);
    return index < found.size() ? (Node) found.get(index) : null;
  }

  public synchronized int getLength()
  {
    search(Integer.MAX_VALUE);
    return found.size();
  }
}

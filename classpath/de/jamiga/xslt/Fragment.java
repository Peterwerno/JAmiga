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

import org.w3c.dom.Document;
import org.w3c.dom.Node;

import de.jamiga.xpath.NodeSet;

/**
 * A result tree fragment: the content of xsl:variable. Mostly it is text
 * only; then there are no nodes unless somebody wants to see them.
 */
final class Fragment extends NodeSet
{
  private final Document owner;
  /** null if there are nodes */
  private final String text;
  private Node root;

  Fragment(Document owner, String text)
  {
    super(null);
    this.owner = owner;
    this.text = text;
  }

  Fragment(Node root)
  {
    super(root);
    owner = null;
    text = null;
    this.root = root;
  }

  /** null if there is more than text */
  String text()
  {
    return text;
  }

  public Node item(int i)
  {
    if (i != 0)
      return null;
    if (root == null)
      {
        root = owner.createDocumentFragment();
        if (text.length() > 0)
          root.appendChild(owner.createTextNode(text));
      }
    return root;
  }

  public String string(int i)
  {
    return text != null ? text : string(root);
  }
}

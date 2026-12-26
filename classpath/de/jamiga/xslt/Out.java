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
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.xml.sax.ContentHandler;
import org.xml.sax.SAXException;
import org.xml.sax.ext.LexicalHandler;
import org.xml.sax.helpers.AttributesImpl;

import javax.xml.transform.Result;

import de.jamiga.xml.TreeBuilder;
import de.jamiga.xpath.NodeSet;

/**
 * Takes the result of the instructions. It goes to handlers, or becomes a
 * string or a Fragment. The start of an element waits until its attributes
 * are complete.
 */
final class Out
{
  private static final String XMLNS = "http://www.w3.org/2000/xmlns/";
  private static final String XML = "http://www.w3.org/XML/1998/namespace";

  private ContentHandler content;
  private LexicalHandler lexical;
  /** The text, as long as there is nothing else, or null */
  private StringBuffer text;
  /** For the nodes of a Fragment; null if only text is wanted */
  private final Document owner;
  private Node root;
  /** Open elements that are left out, as only text is wanted */
  private int ignored;
  private char[] chars = new char[256];

  // The element whose start waits
  private boolean pending;
  private String uri;
  private String name;
  private AttributesImpl atts = new AttributesImpl();

  /** Prefix and URI of the declarations of all open elements */
  private String[] spaces = new String[16];
  private int spacesUsed;
  /** The open elements: name, URI; and where their declarations begin */
  private String[] open = new String[32];
  private int[] marks = new int[16];
  private int depth;

  Out(ContentHandler content, LexicalHandler lexical)
  {
    this.content = content;
    this.lexical = lexical;
    owner = null;
  }

  /**
   * For a Fragment or a string.
   * @param owner of the nodes, or null for a string
   */
  Out(Document owner)
  {
    this.owner = owner;
    text = new StringBuffer();
  }

  String string()
  {
    return text.toString();
  }

  Fragment fragment() throws SAXException
  {
    flush();
    return text != null ? new Fragment(owner, text.toString()) : new Fragment(root);
  }

  /** Something else than text comes; returns whether it is wanted */
  private boolean nodes() throws SAXException
  {
    if (text == null)
      return true;
    if (owner == null)
      return false;
    root = owner.createDocumentFragment();
    TreeBuilder b = new TreeBuilder(root, null);
    content = b;
    lexical = b;
    String s = text.toString();
    text = null;
    text(s);
    return true;
  }

  // ----- text -----

  void text(String s) throws SAXException
  {
    int length = s.length();
    if (length == 0)
      return;
    if (text != null)
      {
        if (ignored == 0)
          text.append(s);
        return;
      }
    if (pending)
      flush();
    if (length > chars.length)
      chars = new char[length + 256];
    s.getChars(0, length, chars, 0);
    content.characters(chars, 0, length);
  }

  /** Text that is written without escapes, where there is a file */
  void raw(String s) throws SAXException
  {
    if (text != null || content instanceof TreeBuilder)
      {
        text(s);
        return;
      }
    flush();
    content.processingInstruction(Result.PI_DISABLE_OUTPUT_ESCAPING, "");
    text(s);
    content.processingInstruction(Result.PI_ENABLE_OUTPUT_ESCAPING, "");
  }

  void comment(String s) throws SAXException
  {
    if (!nodes())
      return;
    flush();
    if (lexical == null)
      return;
    int i;
    while ((i = s.indexOf("--")) >= 0)
      s = s.substring(0, i + 1) + " " + s.substring(i + 1);
    if (s.endsWith("-"))
      s = s + " ";
    lexical.comment(s.toCharArray(), 0, s.length());
  }

  void instruction(String target, String data) throws SAXException
  {
    if (!nodes())
      return;
    flush();
    int i;
    while ((i = data.indexOf("?>")) >= 0)
      data = data.substring(0, i + 1) + " " + data.substring(i + 1);
    i = 0;
    while (i < data.length() && data.charAt(i) <= ' ')
      i++;
    content.processingInstruction(target, data.substring(i));
  }

  // ----- elements -----

  void start(String uri, String name) throws SAXException
  {
    if (!nodes())
      {
        ignored++;
        return;
      }
    flush();
    if (depth == marks.length)
      {
        int[] m = new int[2 * depth];
        System.arraycopy(marks, 0, m, 0, depth);
        marks = m;
        String[] o = new String[4 * depth];
        System.arraycopy(open, 0, o, 0, 2 * depth);
        open = o;
      }
    marks[depth] = spacesUsed;
    this.uri = uri;
    this.name = name;
    pending = true;
  }

  void end() throws SAXException
  {
    if (text != null)
      {
        ignored--;
        return;
      }
    flush();
    depth--;
    String name = open[2 * depth];
    content.endElement(open[2 * depth + 1], name.substring(name.indexOf(':') + 1), name);
    while (spacesUsed > marks[depth])
      {
        spacesUsed -= 2;
        content.endPrefixMapping(spaces[spacesUsed]);
      }
  }

  /** The URI of a prefix, or null */
  private String bound(String prefix)
  {
    for (int i = spacesUsed - 2; i >= 0; i -= 2)
      if (spaces[i].equals(prefix))
        return spaces[i + 1];
    return prefix.length() == 0 ? "" : prefix.equals("xml") ? XML : null;
  }

  /** The URI if the waiting element itself declares the prefix */
  private String declared(String prefix)
  {
    for (int i = marks[depth]; i < spacesUsed; i += 2)
      if (spaces[i].equals(prefix))
        return spaces[i + 1];
    return null;
  }

  private void bind(String prefix, String uri)
  {
    if (spacesUsed == spaces.length)
      {
        String[] n = new String[2 * spacesUsed];
        System.arraycopy(spaces, 0, n, 0, spacesUsed);
        spaces = n;
      }
    spaces[spacesUsed++] = prefix;
    spaces[spacesUsed++] = uri;
  }

  private static String prefix(String name)
  {
    int colon = name.indexOf(':');
    return colon < 0 ? "" : name.substring(0, colon);
  }

  /** A namespace node for the waiting element */
  void declare(String prefix, String uri)
  {
    if (!pending || uri.equals(bound(prefix)))
      return;
    // The names of the element and its attributes come first
    if (prefix.equals(prefix(name)) && !uri.equals(this.uri) || declared(prefix) != null)
      return;
    bind(prefix, uri);
  }

  /** @param name with a prefix that is only a proposal */
  void attribute(String uri, String name, String value) throws SAXException
  {
    if (!pending)
      return;	// too late, or not below an element
    int colon = name.indexOf(':');
    String local = name.substring(colon + 1);
    if (uri.length() == 0)
      name = local;
    else if (uri.equals(XML))
      name = "xml:" + local;
    else
      {
        String prefix = colon < 0 ? "" : name.substring(0, colon);
        String there = prefix.length() == 0 || prefix.equals("xml") ? null : bound(prefix);
        if (prefix.length() == 0 || prefix.equals("xml") || !uri.equals(there))
          {
            boolean taken = prefix.length() == 0 || prefix.equals("xml") || declared(prefix) != null
              || prefix.equals(prefix(this.name));
            if (taken)
              {
                // One that there is, or a new one
                prefix = null;
                for (int i = spacesUsed - 2; i >= 0 && prefix == null; i -= 2)
                  if (spaces[i + 1].equals(uri) && spaces[i].length() > 0 && uri.equals(bound(spaces[i])))
                    prefix = spaces[i];
                for (int n = 0; prefix == null; n++)
                  if (bound("ns" + n) == null && !prefix(this.name).equals("ns" + n))
                    prefix = "ns" + n;
              }
            if (!uri.equals(bound(prefix)))
              bind(prefix, uri);
          }
        name = prefix + ":" + local;
      }
    int i = atts.getIndex(uri, local);
    if (i >= 0)
      atts.setAttribute(i, uri, local, name, "CDATA", value);
    else
      atts.addAttribute(uri, local, name, "CDATA", value);
  }

  /** Sends the start of the waiting element */
  void flush() throws SAXException
  {
    if (!pending)
      return;
    String prefix = prefix(name);
    if (!prefix.equals("xml") && !uri.equals(bound(prefix)))
      {
        if (prefix.length() > 0 && uri.length() == 0)
          name = name.substring(prefix.length() + 1);
        else
          bind(prefix, uri);
        if (!uri.equals(bound(prefix(name))))
          bind("", uri);
      }
    pending = false;
    for (int i = marks[depth]; i < spacesUsed; i += 2)
      content.startPrefixMapping(spaces[i], spaces[i + 1]);
    open[2 * depth] = name;
    open[2 * depth + 1] = uri;
    depth++;
    content.startElement(uri, name.substring(name.indexOf(':') + 1), name, atts);
    if (atts.getLength() > 0)
      atts.clear();
  }

  // ----- copies -----

  static String uri(Node node)
  {
    String s = node.getNamespaceURI();
    return s == null ? "" : s;
  }

  /** The namespaces that hold for an element, all or its own only */
  void namespaces(Node element, boolean all)
  {
    if (!pending)
      return;
    String[] seen = null;
    int n = 0;
    for (Node e = element; e != null && e.getNodeType() == Node.ELEMENT_NODE; e = all ? e.getParentNode() : null)
      {
        if (!e.hasAttributes())
          continue;
        NamedNodeMap map = e.getAttributes();
        int length = map.getLength();
    next:
        for (int i = 0; i < length; i++)
          {
            Node a = map.item(i);
            if (!NodeSet.isNamespace(a))
              continue;
            String prefix = a.getNodeName();
            prefix = prefix.length() == 5 ? "" : prefix.substring(6);
            for (int j = 0; j < n; j++)
              if (seen[j].equals(prefix))
                continue next;
            if (seen == null)
              seen = new String[8];
            else if (n == seen.length)
              {
                String[] s = new String[2 * n];
                System.arraycopy(seen, 0, s, 0, n);
                seen = s;
              }
            seen[n++] = prefix;
            if (a.getNodeValue().length() > 0)
              declare(prefix, a.getNodeValue());
          }
      }
  }

  /** Copies a node with all that is in it */
  void copy(Node node, boolean top) throws SAXException
  {
    switch (node.getNodeType())
      {
      case Node.DOCUMENT_NODE:
      case Node.DOCUMENT_FRAGMENT_NODE:
      case Node.ENTITY_REFERENCE_NODE:
        for (Node n = node.getFirstChild(); n != null; n = n.getNextSibling())
          copy(n, top && n.getNodeType() == Node.ELEMENT_NODE);
        break;
      case Node.ELEMENT_NODE:
        {
          start(uri(node), node.getNodeName());
          if (top || node.hasAttributes())
            {
              namespaces(node, top);
              attributes(node);
            }
          for (Node n = node.getFirstChild(); n != null; n = n.getNextSibling())
            copy(n, false);
          end();
          break;
        }
      case Node.ATTRIBUTE_NODE:
        {
          String name = node.getNodeName();
          if (NodeSet.isNamespace(node))
            declare(name.length() == 5 ? "" : name.substring(6), node.getNodeValue());
          else
            attribute(uri(node), name, node.getNodeValue());
          break;
        }
      case Node.TEXT_NODE:
      case Node.CDATA_SECTION_NODE:
        text(top ? NodeSet.string(node) : node.getNodeValue());
        break;
      case Node.COMMENT_NODE:
        comment(node.getNodeValue());
        break;
      case Node.PROCESSING_INSTRUCTION_NODE:
        instruction(node.getNodeName(), node.getNodeValue());
      }
  }

  private void attributes(Node element) throws SAXException
  {
    if (!pending)
      return;
    NamedNodeMap map = element.getAttributes();
    int length = map.getLength();
    for (int i = 0; i < length; i++)
      {
        Node a = map.item(i);
        if (!NodeSet.isNamespace(a))
          attribute(uri(a), a.getNodeName(), a.getNodeValue());
      }
  }
}

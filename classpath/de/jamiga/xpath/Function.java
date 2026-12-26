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

import java.util.StringTokenizer;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;

/** The functions of XPath 1.0 */
final class Function extends Expr
{
  private static final int LAST = 0;
  private static final int POSITION = 1;
  private static final int COUNT = 2;
  private static final int ID = 3;
  private static final int LOCAL_NAME = 4;
  private static final int NAMESPACE_URI = 5;
  private static final int NAME = 6;
  private static final int STRING_ = 7;
  private static final int CONCAT = 8;
  private static final int STARTS_WITH = 9;
  private static final int CONTAINS = 10;
  private static final int SUBSTRING_BEFORE = 11;
  private static final int SUBSTRING_AFTER = 12;
  private static final int SUBSTRING = 13;
  private static final int STRING_LENGTH = 14;
  private static final int NORMALIZE_SPACE = 15;
  private static final int TRANSLATE = 16;
  private static final int BOOLEAN_ = 17;
  private static final int NOT = 18;
  private static final int TRUE = 19;
  private static final int FALSE = 20;
  private static final int LANG = 21;
  private static final int NUMBER_ = 22;
  private static final int SUM = 23;
  private static final int FLOOR = 24;
  private static final int CEILING = 25;
  private static final int ROUND = 26;

  /** Name, fewest and most arguments (9: any), type of the value */
  private static final String[] ALL = {
    "last 00n", "position 00n", "count 11n", "id 11#", "local-name 01s", "namespace-uri 01s", "name 01s",
    "string 01s", "concat 29s", "starts-with 22b", "contains 22b", "substring-before 22s", "substring-after 22s",
    "substring 23s", "string-length 01n", "normalize-space 01s", "translate 33s", "boolean 11b", "not 11b",
    "true 00b", "false 00b", "lang 11b", "number 01n", "sum 11n", "floor 11n", "ceiling 11n", "round 11n"
  };

  private final int code;
  private final Expr[] args;
  private final int type;
  private final Expr a;

  private Function(int code, Expr[] args, char type)
  {
    this.code = code;
    this.args = args;
    this.type = type == 'n' ? NUMBER : type == 's' ? STRING : type == 'b' ? BOOLEAN : NODES;
    a = args.length > 0 ? args[0] : null;
  }

  static boolean exists(String name)
  {
    for (int i = 0; i < ALL.length; i++)
      if (ALL[i].startsWith(name) && ALL[i].charAt(name.length()) == ' ')
        return true;
    return false;
  }

  /** @return null if there is no such function */
  static Expr create(String name, Expr[] args) throws javax.xml.xpath.XPathExpressionException
  {
    for (int i = 0; i < ALL.length; i++)
      {
        int n = name.length();
        if (!ALL[i].startsWith(name) || ALL[i].charAt(n) != ' ')
          continue;
        int most = ALL[i].charAt(n + 2) - '0';
        if (args.length < ALL[i].charAt(n + 1) - '0' || args.length > most && most < 9)
          throw new javax.xml.xpath.XPathExpressionException("wrong number of arguments for " + name + "()");
        return new Function(i, args, ALL[i].charAt(n + 3));
      }
    return null;
  }

  boolean asksPosition()
  {
    return code <= POSITION;
  }

  public int type()
  {
    return type;
  }

  public Object eval(Context c)
  {
    switch (type)
      {
      case NUMBER:
        return new Double(number(c));
      case STRING:
        return string(c);
      case BOOLEAN:
        return valueOf(bool(c));
      default:
        return id(c);
      }
  }

  private String text(Context c)
  {
    return a == null ? NodeSet.string(c.node) : a.string(c);
  }

  public double number(Context c)
  {
    switch (code)
      {
      case LAST:
        return c.size;
      case POSITION:
        return c.position;
      case COUNT:
        return a.nodes(c).size();
      case STRING_LENGTH:
        return text(c).length();
      case NUMBER_:
        return a == null ? toNumber(NodeSet.string(c.node)) : a.number(c);
      case SUM:
        {
          NodeSet set = a.nodes(c);
          double sum = 0;
          for (int i = 0; i < set.size(); i++)
            sum += toNumber(set.string(i));
          return sum;
        }
      case FLOOR:
        return Math.floor(a.number(c));
      case CEILING:
        return Math.ceil(a.number(c));
      case ROUND:
        return round(a.number(c));
      default:
        return toNumber(eval(c));
      }
  }

  static double round(double d)
  {
    if (d >= -0.5 && d < 0)
      return -0.0;
    return Double.isNaN(d) || Double.isInfinite(d) ? d : Math.floor(d + 0.5);
  }

  public boolean bool(Context c)
  {
    switch (code)
      {
      case STARTS_WITH:
        return a.string(c).startsWith(args[1].string(c));
      case CONTAINS:
        return a.string(c).indexOf(args[1].string(c)) >= 0;
      case BOOLEAN_:
        return a.bool(c);
      case NOT:
        return !a.bool(c);
      case TRUE:
        return true;
      case FALSE:
        return false;
      case LANG:
        {
          String wanted = a.string(c);
          for (Node n = c.node; n != null; n = NodeSet.parent(n))
            if (n instanceof Element && ((Element) n).hasAttribute("xml:lang"))
              {
                String s = ((Element) n).getAttribute("xml:lang");
                return s.equalsIgnoreCase(wanted)
                  || s.length() > wanted.length() && s.charAt(wanted.length()) == '-'
                     && s.substring(0, wanted.length()).equalsIgnoreCase(wanted);
              }
          return false;
        }
      default:
        return toBoolean(eval(c));
      }
  }

  public String string(Context c)
  {
    switch (code)
      {
      case LOCAL_NAME:
      case NAMESPACE_URI:
      case NAME:
        return name(c);
      case STRING_:
        return text(c);
      case CONCAT:
        {
          StringBuffer b = new StringBuffer();
          for (int i = 0; i < args.length; i++)
            b.append(args[i].string(c));
          return b.toString();
        }
      case SUBSTRING_BEFORE:
        {
          String s = a.string(c);
          int i = s.indexOf(args[1].string(c));
          return i < 0 ? "" : s.substring(0, i);
        }
      case SUBSTRING_AFTER:
        {
          String s = a.string(c), t = args[1].string(c);
          int i = s.indexOf(t);
          return i < 0 ? "" : s.substring(i + t.length());
        }
      case SUBSTRING:
        {
          String s = a.string(c);
          double from = round(args[1].number(c)), to = s.length() + 1;
          if (args.length > 2)
            to = Math.min(to, from + round(args[2].number(c)));
          from = Math.max(from, 1);
          return from < to ? s.substring((int) from - 1, (int) to - 1) : "";
        }
      case NORMALIZE_SPACE:
        return normalize(text(c));
      case TRANSLATE:
        {
          String s = a.string(c), from = args[1].string(c), to = args[2].string(c);
          StringBuffer b = new StringBuffer(s.length());
          for (int i = 0; i < s.length(); i++)
            {
              char x = s.charAt(i);
              int j = from.indexOf(x);
              if (j < 0)
                b.append(x);
              else if (j < to.length())
                b.append(to.charAt(j));
            }
          return b.toString();
        }
      default:
        return toString(eval(c));
      }
  }

  static String normalize(String s)
  {
    int n = s.length();
    StringBuffer b = new StringBuffer(n);
    boolean space = false;
    for (int i = 0; i < n; i++)
      {
        char x = s.charAt(i);
        if (isSpace(x))
          space = true;
        else
          {
            if (space && b.length() > 0)
              b.append(' ');
            space = false;
            b.append(x);
          }
      }
    return b.toString();
  }

  private String name(Context c)
  {
    Node n = c.node;
    if (a != null)
      {
        NodeSet set = a.nodes(c);
        if (set.size() == 0)
          return "";
        n = set.item(0);
      }
    switch (n.getNodeType())
      {
      case Node.ATTRIBUTE_NODE:
        if (NodeSet.isNamespace(n))
          return code == NAMESPACE_URI || n.getNodeName().length() == 5 ? "" : n.getNodeName().substring(6);
        // fall through
      case Node.ELEMENT_NODE:
        {
          if (code == NAME)
            return n.getNodeName();
          if (code == LOCAL_NAME)
            return NodeSet.localName(n);
          String uri = n.getNamespaceURI();
          return uri == null ? "" : uri;
        }
      case Node.PROCESSING_INSTRUCTION_NODE:
        return code == NAMESPACE_URI ? "" : n.getNodeName();
      default:
        return "";
      }
  }

  private NodeSet id(Context c)
  {
    Object o = a.eval(c);
    NodeSet result = new NodeSet();
    Node n = c.node;
    Document d = n instanceof Document ? (Document) n : n.getOwnerDocument();
    if (o instanceof NodeSet)
      for (int i = 0; i < ((NodeSet) o).size(); i++)
        id(((NodeSet) o).string(i), d, result);
    else
      id(toString(o), d, result);
    result.order();
    return result;
  }

  private static void id(String ids, Document d, NodeSet to)
  {
    StringTokenizer st = new StringTokenizer(ids);
    while (st.hasMoreTokens())
      {
        Node e = d.getElementById(st.nextToken());
        if (e != null)
          to.add(e);
      }
  }
}

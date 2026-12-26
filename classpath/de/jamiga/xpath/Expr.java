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

import java.io.IOException;

import javax.xml.namespace.QName;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.ParserConfigurationException;
import javax.xml.xpath.XPathConstants;
import javax.xml.xpath.XPathExpression;
import javax.xml.xpath.XPathExpressionException;

import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;

/**
 * A compiled expression of XPath 1.0. Values are String, Double, Boolean
 * and NodeSet.
 */
public abstract class Expr implements XPathExpression
{
  public static final int UNKNOWN = 0;
  public static final int STRING = 1;
  public static final int NUMBER = 2;
  public static final int BOOLEAN = 3;
  public static final int NODES = 4;

  /** What is known of the value before */
  public int type()
  {
    return UNKNOWN;
  }

  public abstract Object eval(Context c);

  // The same for a type that is wanted: faster without the objects

  public String string(Context c)
  {
    return toString(eval(c));
  }

  public double number(Context c)
  {
    return toNumber(eval(c));
  }

  public boolean bool(Context c)
  {
    return toBoolean(eval(c));
  }

  /** @throws XPathError if it is something else */
  public NodeSet nodes(Context c)
  {
    Object o = eval(c);
    if (!(o instanceof NodeSet))
      throw new XPathError("not a set of nodes: " + toString(o));
    return (NodeSet) o;
  }

  // ----- conversions -----

  public static String toString(Object o)
  {
    if (o instanceof String)
      return (String) o;
    if (o instanceof NodeSet)
      return ((NodeSet) o).string();
    if (o instanceof Double)
      return toString(((Double) o).doubleValue());
    return String.valueOf(o);
  }

  public static String toString(double d)
  {
    long l = (long) d;
    if (l == d && l > -1000000000000000L && l < 1000000000000000L)
      return (int) l == l ? Integer.toString((int) l) : Long.toString(l);
    if (Double.isNaN(d) || Double.isInfinite(d))
      return Double.toString(d);
    // XPath has no exponents
    String s = Double.toString(d);
    int e = s.indexOf('E');
    if (e < 0)
      return s.endsWith(".0") ? s.substring(0, s.length() - 2) : s;
    int exponent = Integer.parseInt(s.substring(e + 1));
    boolean minus = s.charAt(0) == '-';
    int dot = s.indexOf('.');
    String digits = s.substring(minus ? 1 : 0, dot) + (s.substring(dot + 1, e).equals("0") ? "" : s.substring(dot + 1, e));
    int point = dot - (minus ? 1 : 0) + exponent;
    StringBuffer b = new StringBuffer(minus ? "-" : "");
    if (point <= 0)
      {
        b.append("0.");
        for (int i = point; i < 0; i++)
          b.append('0');
        b.append(digits);
      }
    else if (point >= digits.length())
      {
        b.append(digits);
        for (int i = digits.length(); i < point; i++)
          b.append('0');
      }
    else
      b.append(digits.substring(0, point)).append('.').append(digits.substring(point));
    return b.toString();
  }

  public static double toNumber(Object o)
  {
    if (o instanceof Double)
      return ((Double) o).doubleValue();
    if (o instanceof Boolean)
      return ((Boolean) o).booleanValue() ? 1 : 0;
    return toNumber(toString(o));
  }

  public static double toNumber(String s)
  {
    int i = 0, end = s.length();
    while (i < end && isSpace(s.charAt(i)))
      i++;
    while (end > i && isSpace(s.charAt(end - 1)))
      end--;
    int start = i;
    boolean minus = i < end && s.charAt(i) == '-';
    if (minus)
      i++;
    int digits = 0, value = 0;
    boolean dot = false;
    for (; i < end; i++)
      {
        char c = s.charAt(i);
        if (c == '.' && !dot)
          dot = true;
        else if (c < '0' || c > '9')
          return Double.NaN;
        else
          {
            digits++;
            if (digits < 10)
              value = 10 * value + c - '0';
          }
      }
    if (digits == 0)
      return Double.NaN;
    if (!dot && digits < 10 && value != 0)
      return minus ? -value : value;
    return Double.parseDouble(s.substring(start, end));
  }

  public static boolean isSpace(char c)
  {
    return c == ' ' || c == '\n' || c == '\t' || c == '\r';
  }

  public static boolean toBoolean(Object o)
  {
    if (o instanceof Boolean)
      return ((Boolean) o).booleanValue();
    if (o instanceof NodeSet)
      return ((NodeSet) o).size() > 0;
    if (o instanceof Double)
      {
        double d = ((Double) o).doubleValue();
        return d != 0 && !Double.isNaN(d);
      }
    return toString(o).length() > 0;
  }

  public static Boolean valueOf(boolean b)
  {
    return b ? Boolean.TRUE : Boolean.FALSE;
  }

  /** A value of a program, for a parameter or from a resolver */
  public static Object fromJava(Object o)
  {
    if (o == null)
      return "";
    if (o instanceof String || o instanceof Double || o instanceof Boolean || o instanceof NodeSet)
      return o;
    if (o instanceof Number)
      return new Double(((Number) o).doubleValue());
    if (o instanceof Node)
      return new NodeSet((Node) o);
    if (o instanceof NodeList)
      {
        NodeList l = (NodeList) o;
        NodeSet set = new NodeSet();
        for (int i = 0; i < l.getLength(); i++)
          set.add(l.item(i));
        set.order();
        return set;
      }
    return o.toString();
  }

  // ----- XPathExpression -----

  public Object evaluate(Object item, QName type) throws XPathExpressionException
  {
    if (type == null)
      throw new NullPointerException();
    Context c = new Context();
    if (item instanceof NodeList && !(item instanceof Node))
      item = ((NodeList) item).item(0);
    if (item != null && !(item instanceof Node))
      throw new XPathExpressionException("not a node: " + item);
    c.node = item == null ? new gnu.xml.dom.DomDocument() : (Node) item;
    try
      {
        if (type.equals(XPathConstants.STRING))
          return string(c);
        if (type.equals(XPathConstants.NUMBER))
          return new Double(number(c));
        if (type.equals(XPathConstants.BOOLEAN))
          return valueOf(bool(c));
        if (type.equals(XPathConstants.NODESET))
          return nodes(c);
        if (type.equals(XPathConstants.NODE))
          return nodes(c).item(0);
      }
    catch (RuntimeException e)
      {
        throw new XPathExpressionException(e);
      }
    throw new IllegalArgumentException("unknown type: " + type);
  }

  public String evaluate(Object item) throws XPathExpressionException
  {
    return (String) evaluate(item, XPathConstants.STRING);
  }

  public Object evaluate(InputSource source, QName type) throws XPathExpressionException
  {
    try
      {
        DocumentBuilderFactory f = DocumentBuilderFactory.newInstance();
        f.setNamespaceAware(true);
        return evaluate(f.newDocumentBuilder().parse(source), type);
      }
    catch (SAXException e)
      {
        throw new XPathExpressionException(e);
      }
    catch (IOException e)
      {
        throw new XPathExpressionException(e);
      }
    catch (ParserConfigurationException e)
      {
        throw new XPathExpressionException(e);
      }
  }

  public String evaluate(InputSource source) throws XPathExpressionException
  {
    return (String) evaluate(source, XPathConstants.STRING);
  }
}

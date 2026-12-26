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

import javax.xml.transform.TransformerException;

import org.w3c.dom.Node;
import org.xml.sax.SAXException;

import de.jamiga.xpath.Expr;
import de.jamiga.xpath.NodeSet;
import de.jamiga.xpath.Pattern;

/** An instruction of a template */
abstract class Instr
{
  /** The one behind it */
  Instr next;

  abstract void run(Run r) throws TransformerException, SAXException;

  static final class Text extends Instr
  {
    final String text;
    private final boolean raw;

    Text(String text, boolean raw)
    {
      this.text = text;
      this.raw = raw;
    }

    void run(Run r) throws SAXException
    {
      if (raw)
        r.out.raw(text);
      else
        r.out.text(text);
    }
  }

  static final class ValueOf extends Instr
  {
    private final Expr select;
    private final boolean raw;

    ValueOf(Expr select, boolean raw)
    {
      this.select = select;
      this.raw = raw;
    }

    void run(Run r) throws SAXException
    {
      String s = select.string(r);
      if (raw)
        r.out.raw(s);
      else
        r.out.text(s);
    }
  }

  /** An element of the stylesheet that is part of the result */
  static final class Literal extends Instr
  {
    String uri;
    String name;
    /** Prefix and URI by turns */
    String[] spaces;
    /** URI and name by turns */
    String[] names;
    Expr[] values;
    AttributeSet[] sets;
    Instr body;

    void run(Run r) throws TransformerException, SAXException
    {
      Out out = r.out;
      out.start(uri, name);
      for (int i = 0; i < spaces.length; i += 2)
        out.declare(spaces[i], spaces[i + 1]);
      if (sets != null)
        AttributeSet.run(sets, r);
      for (int i = 0; i < values.length; i++)
        out.attribute(names[2 * i], names[2 * i + 1], values[i].string(r));
      if (body != null)
        r.run(body);
      out.end();
    }
  }

  /** xsl:element and xsl:attribute */
  static final class Named extends Instr
  {
    private final boolean attribute;
    private final Expr name;
    private final Expr space;
    /** The prefixes that hold here, for names known only later: prefix and URI by turns */
    private final String[] scope;
    AttributeSet[] sets;
    Instr body;

    Named(boolean attribute, Expr name, Expr space, String[] scope)
    {
      this.attribute = attribute;
      this.name = name;
      this.space = space;
      this.scope = scope;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      String s = name.string(r);
      Compiler.checkName(s);
      int colon = s.indexOf(':');
      String uri;
      if (space != null)
        uri = space.string(r);
      else if (colon < 0 && attribute)
        uri = "";
      else
        {
          uri = Compiler.lookup(scope, colon < 0 ? "" : s.substring(0, colon));
          if (uri == null)
            throw new TransformerException("unknown prefix: " + s);
        }
      if (uri.length() == 0 && colon >= 0)
        s = s.substring(colon + 1);
      if (attribute)
        {
          if (s.equals("xmlns"))
            throw new TransformerException("xsl:attribute cannot make xmlns");
          r.out.attribute(uri, s, r.string(body));
          return;
        }
      r.out.start(uri, s);
      if (sets != null)
        AttributeSet.run(sets, r);
      if (body != null)
        r.run(body);
      r.out.end();
    }
  }

  static final class Copy extends Instr
  {
    AttributeSet[] sets;
    Instr body;

    void run(Run r) throws TransformerException, SAXException
    {
      Node node = r.node;
      switch (node.getNodeType())
        {
        case Node.ELEMENT_NODE:
          r.out.start(Out.uri(node), node.getNodeName());
          r.out.namespaces(node, true);
          if (sets != null)
            AttributeSet.run(sets, r);
          if (body != null)
            r.run(body);
          r.out.end();
          break;
        case Node.DOCUMENT_NODE:
        case Node.DOCUMENT_FRAGMENT_NODE:
          if (body != null)
            r.run(body);
          break;
        default:
          r.out.copy(node, true);
        }
    }
  }

  static final class CopyOf extends Instr
  {
    private final Expr select;

    CopyOf(Expr select)
    {
      this.select = select;
    }

    void run(Run r) throws SAXException
    {
      Object o = select.eval(r);
      if (!(o instanceof NodeSet) || o instanceof Fragment && ((Fragment) o).text() != null)
        {
          r.out.text(Expr.toString(o));
          return;
        }
      NodeSet set = (NodeSet) o;
      for (int i = 0; i < set.size(); i++)
        r.out.copy(set.item(i), true);
    }
  }

  /** xsl:comment and xsl:processing-instruction */
  static final class Special extends Instr
  {
    private final Expr name;
    private final Instr body;

    /** @param name null for a comment */
    Special(Expr name, Instr body)
    {
      this.name = name;
      this.body = body;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      String s = r.string(body);
      if (name == null)
        r.out.comment(s);
      else
        r.out.instruction(name.string(r), s);
    }
  }

  /** xsl:if, and xsl:choose as a chain of them */
  static final class If extends Instr
  {
    /** null for xsl:otherwise */
    private final Expr test;
    final Instr body;
    If otherwise;

    If(Expr test, Instr body)
    {
      this.test = test;
      this.body = body;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      for (If i = this; i != null; i = i.otherwise)
        if (i.test == null || i.test.bool(r))
          {
            if (i.body != null)
              r.run(i.body);
            return;
          }
    }
  }

  static final class ForEach extends Instr
  {
    private final Expr select;
    private final Sort[] sorts;
    private final Instr body;

    ForEach(Expr select, Sort[] sorts, Instr body)
    {
      this.select = select;
      this.sorts = sorts;
      this.body = body;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      NodeSet set = select.nodes(r);
      int size = set.size();
      if (size == 0 || body == null)
        return;
      if (sorts != null)
        set = Sort.sort(sorts, set, r);
      Node node = r.node;
      int position = r.position, savedSize = r.size;
      Template template = r.template;
      r.template = null;	// xsl:apply-imports has no meaning here
      r.size = size;
      for (int i = 0; i < size; i++)
        {
          r.node = set.item(i);
          r.current = r.node;
          r.position = i + 1;
          r.run(body);
        }
      r.node = node;
      r.current = node;
      r.position = position;
      r.size = savedSize;
      r.template = template;
    }
  }

  /** xsl:with-param */
  static final class With
  {
    String name;
    Value value;
    With next;

    static Args args(With w, Run r) throws TransformerException, SAXException
    {
      Args args = null;
      for (; w != null; w = w.next)
        args = new Args(w.name, w.value.get(r), args);
      return args;
    }
  }

  static final class Apply extends Instr
  {
    private final Expr select;
    private final Sort[] sorts;
    private final Mode mode;
    private final With with;

    Apply(Expr select, Sort[] sorts, Mode mode, With with)
    {
      this.select = select;
      this.sorts = sorts;
      this.mode = mode;
      this.with = with;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      NodeSet set = select.nodes(r);
      if (set.size() == 0)
        return;
      if (sorts != null)
        set = Sort.sort(sorts, set, r);
      r.apply(set, mode, With.args(with, r));
    }
  }

  static final class ApplyImports extends Instr
  {
    void run(Run r) throws TransformerException, SAXException
    {
      if (r.template == null)
        throw new TransformerException("xsl:apply-imports without a template");
      r.apply(null, r.template.lowest, r.template.precedence - 1);
    }
  }

  static final class Call extends Instr
  {
    private final String name;
    private final With with;
    Template template;
    /** The last thing that its template does */
    boolean last;

    Call(String name, With with)
    {
      this.name = name;
      this.with = with;
    }

    String name()
    {
      return name;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      Args args = With.args(with, r);
      if (last)
        {
          r.next = template;
          r.nextArgs = args;
        }
      else
        r.call(template, args);
    }
  }

  /** xsl:variable and xsl:param in a template */
  static final class Define extends Instr
  {
    /** null for a variable */
    private final String parameter;
    private final int slot;
    private final Value value;

    Define(String parameter, int slot, Value value)
    {
      this.parameter = parameter;
      this.slot = slot;
      this.value = value;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      if (parameter != null)
        for (Args a = r.args; a != null; a = a.next)
          if (a.name.equals(parameter))
            {
              r.variables[slot] = a.value;
              return;
            }
      r.variables[slot] = value.get(r);
    }
  }

  static final class Message extends Instr
  {
    private final Instr body;
    private final boolean terminate;

    Message(Instr body, boolean terminate)
    {
      this.body = body;
      this.terminate = terminate;
    }

    void run(Run r) throws TransformerException, SAXException
    {
      r.message(r.fragment(body == null ? new Text("", false) : body), terminate);
    }
  }

  /** What cannot be done, but may never be reached */
  static final class Fail extends Instr
  {
    private final String message;

    Fail(String message)
    {
      this.message = message;
    }

    void run(Run r) throws TransformerException
    {
      throw new TransformerException(message);
    }
  }

  static final class Number extends Instr
  {
    static final int SINGLE = 0;
    static final int MULTIPLE = 1;
    static final int ANY = 2;

    Expr value;
    int level;
    /** null: what is like the node itself */
    Pattern[] count;
    Pattern[] from;
    Expr format;
    Expr separator;
    Expr groupSize;
    /** Where the last result is, or -1 if it cannot be used again */
    int index;

    void run(Run r) throws SAXException
    {
      int[] numbers;
      String s = null;
      if (value != null)
        {
          double d = value.number(r);
          if (Double.isNaN(d) || Double.isInfinite(d) || d < 0.5)
            s = Expr.toString(d);
          numbers = new int[] { (int) Math.floor(d + 0.5) };
        }
      else
        numbers = count(r);
      if (s == null)
        {
          double size = groupSize == null ? 0 : groupSize.number(r);
          s = Numbers.number(numbers, format == null ? "1" : format.string(r),
                             separator == null ? "" : separator.string(r), (int) size);
        }
      r.out.text(s);
    }

    private boolean counts(Node node, Run r)
    {
      if (count != null)
        return Run.matches(count, node, r);
      Node own = r.current;
      if (node.getNodeType() != own.getNodeType())
        return false;
      return own.getNodeType() != Node.ELEMENT_NODE && own.getNodeType() != Node.PROCESSING_INSTRUCTION_NODE
        || NodeSet.localName(node).equals(NodeSet.localName(own)) && Out.uri(node).equals(Out.uri(own));
    }

    private int[] count(Run r)
    {
      if (level == ANY)
        {
          int n = any(r);
          return n == 0 ? new int[0] : new int[] { n };
        }
      int[] numbers = new int[0];
      for (Node n = r.node; n != null; n = NodeSet.parent(n))
        {
          if (from != null && Run.matches(from, n, r) && (n != r.node || level == MULTIPLE))
            break;
          if (!counts(n, r))
            continue;
          int[] longer = new int[numbers.length + 1];
          System.arraycopy(numbers, 0, longer, 1, numbers.length);
          numbers = longer;
          numbers[0] = level == SINGLE ? siblings(n, r) : 1;
          if (level == SINGLE)
            break;
          for (Node s = n.getPreviousSibling(); s != null; s = s.getPreviousSibling())
            if (counts(s, r))
              numbers[0]++;
        }
      return numbers;
    }

    /** Often the one before was counted just now */
    private boolean known(Node n, Run r)
    {
      return index >= 0 && r.counted[index] == n && (count != null || n.getNodeName().equals(r.current.getNodeName()));
    }

    private void remember(Node n, int number, Run r)
    {
      if (index < 0)
        return;
      r.counted[index] = n;
      r.counts[index] = number;
    }

    private int siblings(Node node, Run r)
    {
      int number = 0;
      for (Node s = node; s != null; s = s.getPreviousSibling())
        {
          if (known(s, r))
            {
              number += r.counts[index];
              break;
            }
          if (counts(s, r))
            number++;
        }
      remember(node, number, r);
      return number;
    }

    private int any(Run r)
    {
      int number = 0;
      Node n = r.node;
      while (n != null)
        {
          if (known(n, r))
            {
              number += r.counts[index];
              break;
            }
          if (from != null && n != r.node && Run.matches(from, n, r))
            break;
          if (counts(n, r))
            number++;
          Node before = n.getNodeType() == Node.ATTRIBUTE_NODE ? null : n.getPreviousSibling();
          if (before == null)
            n = NodeSet.parent(n);
          else
            {
              n = before;
              while (n.getNodeType() == Node.ELEMENT_NODE && n.getLastChild() != null)
                n = n.getLastChild();
            }
        }
      remember(r.node, number, r);
      return number;
    }
  }
}

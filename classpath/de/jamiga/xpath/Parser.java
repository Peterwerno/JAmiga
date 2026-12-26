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

import java.util.ArrayList;

import javax.xml.xpath.XPathExpressionException;

/** Compiles expressions and patterns */
public final class Parser
{
  private static final int END = 0;
  /** An operator or bracket, in text */
  private static final int SYMBOL = 1;
  private static final int NAME = 2;
  private static final int LITERAL = 3;
  private static final int NUMBER = 4;
  /** a:* */
  private static final int ANY_IN = 5;
  private static final int VARIABLE = 6;

  private final String source;
  private final Names names;
  private int at;
  // The token at hand
  private int kind;
  private String text;
  private boolean afterOperand;
  /** position() or last() was seen */
  private boolean position;

  private Parser(String source, Names names) throws XPathExpressionException
  {
    this.source = source;
    this.names = names;
    next();
  }

  public static Expr parse(String source, Names names) throws XPathExpressionException
  {
    Parser p = new Parser(source, names);
    Expr e = p.or();
    if (p.kind != END)
      throw p.error("unexpected \"" + p.text + "\"");
    return e;
  }

  public static boolean isFunction(String name)
  {
    return Function.exists(name);
  }

  private XPathExpressionException error(String message)
  {
    return new XPathExpressionException(message + " in: " + source);
  }

  // ----- tokens -----

  private static boolean isNameStart(char c)
  {
    return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '_' || c >= 0xc0 && c != 0xd7 && c != 0xf7;
  }

  private static boolean isNamePart(char c)
  {
    return isNameStart(c) || c >= '0' && c <= '9' || c == '-' || c == '.' || c == 0xb7;
  }

  private String name()
  {
    int start = at;
    while (at < source.length() && isNamePart(source.charAt(at)))
      at++;
    return source.substring(start, at);
  }

  private char peek(int i)
  {
    return at + i < source.length() ? source.charAt(at + i) : 0;
  }

  private void next() throws XPathExpressionException
  {
    afterOperand = kind == NAME || kind == LITERAL || kind == NUMBER || kind == ANY_IN || kind == VARIABLE
      || kind == SYMBOL && (text.equals(")") || text.equals("]") || text.equals(".") || text.equals("..")
                            || text == ANY);
    while (Expr.isSpace(peek(0)))
      at++;
    char c = peek(0);
    if (c == 0)
      {
        kind = END;
        text = "end";
        return;
      }
    if (isNameStart(c))
      {
        String s = name();
        if (afterOperand)
          {
            if (!s.equals("and") && !s.equals("or") && !s.equals("div") && !s.equals("mod"))
              throw error("unexpected \"" + s + "\"");
            kind = SYMBOL;
          }
        else
          {
            kind = NAME;
            if (peek(0) == ':' && peek(1) != ':')
              {
                at++;
                if (peek(0) == '*')
                  {
                    at++;
                    kind = ANY_IN;
                  }
                else if (isNameStart(peek(0)))
                  s = s + ":" + name();
                else
                  throw error("name expected after " + s + ":");
              }
          }
        text = s.intern();
        return;
      }
    if (c >= '0' && c <= '9' || c == '.' && peek(1) >= '0' && peek(1) <= '9')
      {
        int start = at;
        while (peek(0) >= '0' && peek(0) <= '9')
          at++;
        if (peek(0) == '.')
          {
            at++;
            while (peek(0) >= '0' && peek(0) <= '9')
              at++;
          }
        kind = NUMBER;
        text = source.substring(start, at);
        return;
      }
    if (c == '"' || c == '\'')
      {
        int end = source.indexOf(c, at + 1);
        if (end < 0)
          throw error("missing " + c);
        kind = LITERAL;
        text = source.substring(at + 1, end);
        at = end + 1;
        return;
      }
    if (c == '$')
      {
        at++;
        if (!isNameStart(peek(0)))
          throw error("name expected after $");
        String s = name();
        if (peek(0) == ':' && isNameStart(peek(1)))
          {
            at++;
            s = s + ":" + name();
          }
        kind = VARIABLE;
        text = s;
        return;
      }
    kind = SYMBOL;
    char d = peek(1);
    if (c == '*')
      {
        // A multiplication or a name test
        at++;
        text = afterOperand ? "times" : ANY;
        return;
      }
    int length = c == '/' && d == '/' || c == ':' && d == ':' || c == '.' && d == '.' || c == '!' && d == '='
      || (c == '<' || c == '>') && d == '=' ? 2 : 1;
    if (length == 1 && "()[]@,/|+-=<>.".indexOf(c) < 0)
      throw error("unexpected \"" + c + "\"");
    text = source.substring(at, at + length).intern();
    at += length;
  }

  private static final String ANY = "*";

  /** Takes a symbol if it is at hand */
  private boolean take(String symbol) throws XPathExpressionException
  {
    if (kind != SYMBOL || text != symbol)
      return false;
    next();
    return true;
  }

  private void expect(String symbol) throws XPathExpressionException
  {
    if (!take(symbol))
      throw error("\"" + symbol + "\" expected instead of \"" + text + "\"");
  }

  // ----- expressions -----

  private Expr or() throws XPathExpressionException
  {
    Expr e = and();
    while (take("or"))
      e = new Operator(Operator.OR, e, and());
    return e;
  }

  private Expr and() throws XPathExpressionException
  {
    Expr e = equality();
    while (take("and"))
      e = new Operator(Operator.AND, e, equality());
    return e;
  }

  private Expr equality() throws XPathExpressionException
  {
    Expr e = relation();
    while (true)
      if (take("="))
        e = new Operator(Operator.EQ, e, relation());
      else if (take("!="))
        e = new Operator(Operator.NE, e, relation());
      else
        return e;
  }

  private Expr relation() throws XPathExpressionException
  {
    Expr e = sum();
    while (true)
      if (take("<"))
        e = new Operator(Operator.LT, e, sum());
      else if (take("<="))
        e = new Operator(Operator.LE, e, sum());
      else if (take(">"))
        e = new Operator(Operator.GT, e, sum());
      else if (take(">="))
        e = new Operator(Operator.GE, e, sum());
      else
        return e;
  }

  private Expr sum() throws XPathExpressionException
  {
    Expr e = product();
    while (true)
      if (take("+"))
        e = new Operator(Operator.PLUS, e, product());
      else if (take("-"))
        e = new Operator(Operator.MINUS, e, product());
      else
        return e;
  }

  private Expr product() throws XPathExpressionException
  {
    Expr e = unary();
    while (true)
      if (take("times"))
        e = new Operator(Operator.TIMES, e, unary());
      else if (take("div"))
        e = new Operator(Operator.DIV, e, unary());
      else if (take("mod"))
        e = new Operator(Operator.MOD, e, unary());
      else
        return e;
  }

  private Expr unary() throws XPathExpressionException
  {
    if (take("-"))
      return new Operator(Operator.NEGATIVE, unary(), null);
    Expr e = path();
    while (take("|"))
      e = new Operator(Operator.UNION, e, path());
    return e;
  }

  private Expr path() throws XPathExpressionException
  {
    ArrayList steps = new ArrayList();
    Expr first = null;
    boolean absolute = false;
    if (kind == SYMBOL && text == "/")
      {
        next();
        absolute = true;
        if (!isStep())
          return new Path(null, true, new Step[0]);
        steps.add(step());
      }
    else if (take("//"))
      {
        absolute = true;
        steps.add(any());
        steps.add(step());
      }
    else if (isStep())
      steps.add(step());
    else
      {
        first = primary();
        if (kind == SYMBOL && text == "[")
          {
            Step s = new Step(Step.SELF, Step.NODE, "", null);
            predicates(s);
            first = new Filter(first, s);
          }
      }
    while (kind == SYMBOL && (text == "/" || text == "//"))
      {
        if (text == "//")
          steps.add(any());
        next();
        steps.add(step());
      }
    if (steps.isEmpty())
      return first;
    Step[] s = new Step[steps.size()];
    steps.toArray(s);
    Path p = new Path(first, absolute, s);
    p.simplify();
    return p;
  }

  private static Step any()
  {
    return new Step(Step.DESCENDANT_OR_SELF, Step.NODE, "", null);
  }

  private boolean isStep()
  {
    if (kind == ANY_IN)
      return true;
    if (kind == SYMBOL)
      return text == "." || text == ".." || text == "@" || text == ANY;
    if (kind != NAME)
      return false;
    // A function, but not a node type
    int i = 0;
    while (Expr.isSpace(peek(i)))
      i++;
    return peek(i) != '(' || nodeType(text) >= 0;
  }

  private static int nodeType(String name)
  {
    return name.equals("node") ? Step.NODE : name.equals("text") ? Step.TEXT : name.equals("comment") ? Step.COMMENT
      : name.equals("processing-instruction") ? Step.PI : -1;
  }

  private Step step() throws XPathExpressionException
  {
    if (take("."))
      return new Step(Step.SELF, Step.NODE, "", null);
    if (take(".."))
      return new Step(Step.PARENT, Step.NODE, "", null);
    int axis = Step.CHILD;
    if (take("@"))
      axis = Step.ATTRIBUTE;
    else if (kind == NAME)
      {
        while (Expr.isSpace(peek(0)))
          at++;
        if (peek(0) == ':' && peek(1) == ':')
          {
            for (axis = 0; !Step.AXES[axis].equals(text); axis++)
              if (axis == Step.AXES.length - 1)
                throw error("unknown axis " + text);
            at += 2;
            kind = SYMBOL;
            text = "::";
            next();
          }
      }
    Step s;
    if (take(ANY))
      s = new Step(axis, Step.ANY, "", null);
    else if (kind == ANY_IN)
      {
        s = new Step(axis, Step.ANY_IN_URI, uri(text), null);
        next();
      }
    else if (kind == NAME)
      {
        String name = text;
        next();
        int type = nodeType(name);
        if (type >= 0 && kind == SYMBOL && text == "(")
          {
            next();
            String target = null;
            if (type == Step.PI && kind == LITERAL)
              {
                target = text;
                next();
              }
            expect(")");
            s = new Step(axis, type, "", target);
          }
        else
          {
            int colon = name.indexOf(':');
            s = new Step(axis, Step.NAME, colon < 0 ? "" : uri(name.substring(0, colon)), name.substring(colon + 1));
          }
      }
    else
      throw error("unexpected \"" + text + "\"");
    predicates(s);
    return s;
  }

  private void predicates(Step s) throws XPathExpressionException
  {
    while (take("["))
      {
        boolean saved = position;
        position = false;
        Expr e = or();
        s.add(e, position);
        position = saved;
        expect("]");
      }
  }

  private String uri(String prefix) throws XPathExpressionException
  {
    if (prefix.equals("xml"))
      return "http://www.w3.org/XML/1998/namespace";
    String uri = names == null ? null : names.uri(prefix);
    if (uri == null || uri.length() == 0)
      throw error("unknown prefix " + prefix);
    return uri;
  }

  private Expr primary() throws XPathExpressionException
  {
    String s = text;
    switch (kind)
      {
      case LITERAL:
        next();
        return new Constant(s);
      case NUMBER:
        next();
        return new Constant(Expr.toNumber(s));
      case VARIABLE:
        {
          next();
          int colon = s.indexOf(':');
          Expr e = names == null ? null
            : names.variable(colon < 0 ? "" : uri(s.substring(0, colon)), s.substring(colon + 1));
          if (e == null)
            throw error("unknown variable $" + s);
          return e;
        }
      case NAME:
        {
          next();
          expect("(");
          ArrayList list = new ArrayList();
          if (!take(")"))
            {
              do
                list.add(or());
              while (take(","));
              expect(")");
            }
          Expr[] args = new Expr[list.size()];
          list.toArray(args);
          int colon = s.indexOf(':');
          Expr e = null;
          if (colon < 0)
            e = Function.create(s, args);
          if (e == null && names != null)
            e = names.function(colon < 0 ? "" : uri(s.substring(0, colon)), s.substring(colon + 1), args);
          if (e == null)
            throw error("unknown function " + s + "()");
          if (e instanceof Function)
            position |= ((Function) e).asksPosition();
          return e;
        }
      }
    if (take("("))
      {
        Expr e = or();
        expect(")");
        return e;
      }
    throw error("unexpected \"" + text + "\"");
  }
}

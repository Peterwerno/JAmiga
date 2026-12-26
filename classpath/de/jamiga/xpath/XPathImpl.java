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

import javax.xml.namespace.NamespaceContext;
import javax.xml.namespace.QName;
import javax.xml.xpath.XPath;
import javax.xml.xpath.XPathExpression;
import javax.xml.xpath.XPathExpressionException;
import javax.xml.xpath.XPathFunction;
import javax.xml.xpath.XPathFunctionException;
import javax.xml.xpath.XPathFunctionResolver;
import javax.xml.xpath.XPathVariableResolver;

import org.xml.sax.InputSource;

final class XPathImpl implements XPath, Names
{
  private final XPathVariableResolver firstVariables;
  private final XPathFunctionResolver firstFunctions;
  private NamespaceContext namespaces;
  private XPathVariableResolver variables;
  private XPathFunctionResolver functions;

  XPathImpl(XPathVariableResolver variables, XPathFunctionResolver functions)
  {
    firstVariables = variables;
    firstFunctions = functions;
    reset();
  }

  public void reset()
  {
    namespaces = null;
    variables = firstVariables;
    functions = firstFunctions;
  }

  public void setXPathVariableResolver(XPathVariableResolver resolver)
  {
    if (resolver == null)
      throw new NullPointerException();
    variables = resolver;
  }

  public XPathVariableResolver getXPathVariableResolver()
  {
    return variables;
  }

  public void setXPathFunctionResolver(XPathFunctionResolver resolver)
  {
    if (resolver == null)
      throw new NullPointerException();
    functions = resolver;
  }

  public XPathFunctionResolver getXPathFunctionResolver()
  {
    return functions;
  }

  public void setNamespaceContext(NamespaceContext context)
  {
    if (context == null)
      throw new NullPointerException();
    namespaces = context;
  }

  public NamespaceContext getNamespaceContext()
  {
    return namespaces;
  }

  public XPathExpression compile(String expression) throws XPathExpressionException
  {
    return Parser.parse(expression, this);
  }

  public Object evaluate(String expression, Object item, QName type) throws XPathExpressionException
  {
    return compile(expression).evaluate(item, type);
  }

  public String evaluate(String expression, Object item) throws XPathExpressionException
  {
    return compile(expression).evaluate(item);
  }

  public Object evaluate(String expression, InputSource source, QName type) throws XPathExpressionException
  {
    return compile(expression).evaluate(source, type);
  }

  public String evaluate(String expression, InputSource source) throws XPathExpressionException
  {
    return compile(expression).evaluate(source);
  }

  // ----- Names -----

  public String uri(String prefix)
  {
    return namespaces == null ? null : namespaces.getNamespaceURI(prefix);
  }

  public Expr variable(String uri, String local)
  {
    return variables == null ? null : new Variable(variables, new QName(uri, local));
  }

  private static final class Variable extends Expr
  {
    private final XPathVariableResolver resolver;
    private final QName name;

    Variable(XPathVariableResolver resolver, QName name)
    {
      this.resolver = resolver;
      this.name = name;
    }

    public Object eval(Context c)
    {
      Object o = resolver.resolveVariable(name);
      if (o == null)
        throw new XPathError("unknown variable $" + name);
      return fromJava(o);
    }
  }

  public Expr function(String uri, String local, Expr[] args) throws XPathExpressionException
  {
    XPathFunction f = functions == null || uri.length() == 0 ? null
      : functions.resolveFunction(new QName(uri, local), args.length);
    return f == null ? null : new Call(f, args);
  }

  private static final class Call extends Expr
  {
    private final XPathFunction function;
    private final Expr[] args;

    Call(XPathFunction function, Expr[] args)
    {
      this.function = function;
      this.args = args;
    }

    public Object eval(Context c)
    {
      ArrayList list = new ArrayList(args.length);
      for (int i = 0; i < args.length; i++)
        list.add(args[i].eval(c));
      try
        {
          return fromJava(function.evaluate(list));
        }
      catch (XPathFunctionException e)
        {
          throw new XPathError(e);
        }
    }
  }
}

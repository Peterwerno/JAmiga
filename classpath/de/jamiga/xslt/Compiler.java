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
import java.util.Iterator;
import java.util.Properties;
import java.util.StringTokenizer;

import javax.xml.transform.ErrorListener;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Source;
import javax.xml.transform.TransformerConfigurationException;
import javax.xml.transform.TransformerException;
import javax.xml.transform.URIResolver;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamSource;
import javax.xml.xpath.XPathExpressionException;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;

import de.jamiga.xml.Transform;
import de.jamiga.xpath.Expr;
import de.jamiga.xpath.Names;
import de.jamiga.xpath.NodeSet;
import de.jamiga.xpath.Parser;
import de.jamiga.xpath.Pattern;

/** Makes instructions of the elements of a stylesheet */
final class Compiler implements Names
{
  static final String XSL = "http://www.w3.org/1999/XSL/Transform";
  private static final String XML = "http://www.w3.org/XML/1998/namespace";

  private final URIResolver resolver;
  private final ErrorListener listener;
  private final Compiled sheet;

  /** The addresses of the stylesheets that are being read */
  private final ArrayList reading = new ArrayList();
  private int precedence;
  private int position;
  private final HashMap globals = new HashMap();
  private final HashMap sets = new HashMap();
  /** Name to Template */
  private final HashMap named = new HashMap();
  /** URI in the stylesheet to { URI, prefix } in the result */
  private final HashMap aliases = new HashMap();
  /** Elements to compile when all names are known: Element, Template or AttributeSet */
  private final ArrayList later = new ArrayList();
  private final ArrayList calls = new ArrayList();

  /** Where the compiler is */
  private Element element;
  /** Its prefixes, once somebody needs them */
  private String[] scope;
  private Element scopeOf;
  /** Variables that can be seen: name and slot by turns */
  private final ArrayList visible = new ArrayList();
  private int slots;
  private int mostSlots;
  private boolean variableUsed;

  Compiler(URIResolver resolver, ErrorListener listener)
  {
    this.resolver = resolver;
    this.listener = listener;
    sheet = new Compiled(resolver, listener);
  }

  Compiled compile(Source source) throws TransformerConfigurationException
  {
    try
      {
        sheet.children = Parser.parse("node()", null);
        stylesheet(root(source));
        bodies();
        return sheet;
      }
    catch (XPathExpressionException e)
      {
        throw report(new TransformerConfigurationException(where(e.getMessage()), e));
      }
    catch (TransformerConfigurationException e)
      {
        throw report(e);
      }
    catch (TransformerException e)
      {
        throw report(new TransformerConfigurationException(e.getMessage(), e));
      }
  }

  private TransformerConfigurationException report(TransformerConfigurationException e)
  {
    if (listener != null)
      try
        {
          listener.fatalError(e);
        }
      catch (TransformerException x)
        {
          // It is thrown anyway
        }
    return e;
  }

  private String where(String message)
  {
    if (element == null)
      return message;
    String uri = element.getOwnerDocument().getDocumentURI();
    return message + " (<" + element.getNodeName() + ">" + (uri == null ? "" : " in " + uri) + ")";
  }

  private TransformerConfigurationException error(String message)
  {
    return new TransformerConfigurationException(where(message));
  }

  // ----- names -----

  /** The URI of a prefix in a list of both */
  static String lookup(String[] scope, String prefix)
  {
    if (prefix.equals("xml"))
      return XML;
    for (int i = 0; i < scope.length; i += 2)
      if (scope[i].equals(prefix))
        return scope[i + 1];
    return prefix.length() == 0 ? "" : null;
  }

  static void checkName(String s) throws TransformerException
  {
    int length = s.length();
    boolean start = true, colon = false, ok = length > 0;
    for (int i = 0; ok && i < length; i++)
      {
        char c = s.charAt(i);
        if (c == ':')
          {
            ok = !start && !colon && i < length - 1;
            colon = true;
            start = true;
          }
        else
          {
            ok = Character.isLetter(c) || c == '_' || c >= 0x300
              || !start && (c >= '0' && c <= '9' || c == '-' || c == '.' || c == 0xb7);
            start = false;
          }
      }
    if (!ok)
      throw new TransformerException("not a name: \"" + s + "\"");
  }

  /** Prefixes and URIs that hold at the element */
  private String[] scope()
  {
    if (scopeOf == element)
      return scope;
    ArrayList list = new ArrayList();
    for (Node e = element; e != null && e.getNodeType() == Node.ELEMENT_NODE; e = e.getParentNode())
      {
        NamedNodeMap map = e.hasAttributes() ? e.getAttributes() : null;
    next:
        for (int i = 0; map != null && i < map.getLength(); i++)
          {
            Node a = map.item(i);
            if (!NodeSet.isNamespace(a))
              continue;
            String prefix = a.getNodeName();
            prefix = prefix.length() == 5 ? "" : prefix.substring(6);
            for (int j = 0; j < list.size(); j += 2)
              if (list.get(j).equals(prefix))
                continue next;
            list.add(prefix);
            list.add(a.getNodeValue());
          }
      }
    scope = new String[list.size()];
    list.toArray(scope);
    scopeOf = element;
    return scope;
  }

  public String uri(String prefix)
  {
    return lookup(scope(), prefix);
  }

  /** A name in an attribute: {uri}local, or local without a prefix */
  private String name(String s) throws TransformerException
  {
    s = s.trim();
    checkName(s);
    int colon = s.indexOf(':');
    if (colon < 0)
      return s;
    String uri = uri(s.substring(0, colon));
    if (uri == null)
      throw error("unknown prefix: " + s);
    return "{" + uri + "}" + s.substring(colon + 1);
  }

  /** An attribute of the element, or null */
  private String get(String name)
  {
    return element.hasAttribute(name) ? element.getAttribute(name) : null;
  }

  private String need(String name) throws TransformerException
  {
    String s = get(name);
    if (s == null)
      throw error("attribute " + name + " is missing");
    return s;
  }

  private static String local(Node node)
  {
    return NodeSet.localName(node);
  }

  private static boolean isXsl(Node node)
  {
    return node.getNodeType() == Node.ELEMENT_NODE && XSL.equals(node.getNamespaceURI());
  }

  /** Whether a version later than 1.0 holds, whose elements may be unknown */
  private static boolean isLater(Node e)
  {
    for (; e != null && e.getNodeType() == Node.ELEMENT_NODE; e = e.getParentNode())
      {
        String v = isXsl(e) ? (local(e).equals("stylesheet") || local(e).equals("transform")
                               ? ((Element) e).getAttribute("version") : "")
          : ((Element) e).getAttributeNS(XSL, "version");
        if (v != null && v.length() > 0)
          return !v.trim().equals("1.0") && !v.trim().equals("1");
      }
    return false;
  }

  // ----- the stylesheets -----

  private Element root(Source source) throws TransformerException
  {
    Node node = source instanceof DOMSource ? ((DOMSource) source).getNode() : null;
    if (node == null)
      node = Transform.tree(source, null, null, listener);
    else if (source.getSystemId() != null)
      {
        Document d = node instanceof Document ? (Document) node : node.getOwnerDocument();
        if (d.getDocumentURI() == null)
          d.setDocumentURI(source.getSystemId());
      }
    if (node instanceof Document)
      node = ((Document) node).getDocumentElement();
    if (!(node instanceof Element))
      throw new TransformerConfigurationException("the stylesheet is empty");
    return (Element) node;
  }

  private static boolean isStylesheet(Element e)
  {
    return isXsl(e) && (local(e).equals("stylesheet") || local(e).equals("transform"));
  }

  /** Reads a stylesheet with what it imports, which has lower precedences */
  private void stylesheet(Element root) throws TransformerException, XPathExpressionException
  {
    String uri = root.getOwnerDocument().getDocumentURI();
    if (uri != null)
      {
        if (reading.contains(uri))
          throw error("the stylesheet includes itself: " + uri);
        reading.add(uri);
      }
    int lowest = precedence + 1;
    ArrayList elements = new ArrayList();
    gather(root, elements);
    precedence++;
    for (int i = 0; i < elements.size(); i++)
      {
        element = (Element) elements.get(i);
        top(lowest);
      }
    if (uri != null)
      reading.remove(uri);
  }

  /** The elements of a stylesheet and those it includes */
  private void gather(Element root, ArrayList to) throws TransformerException, XPathExpressionException
  {
    element = root;
    if (!isStylesheet(root))
      {
        if (root.getAttributeNS(XSL, "version").length() == 0)
          throw error("not a stylesheet: there is no xsl:version");
        to.add(root);	// a simplified one
        return;
      }
    if (get("version") == null)
      throw error("attribute version is missing");
    boolean first = true;
    for (Node n = root.getFirstChild(); n != null; n = n.getNextSibling())
      {
        if (n.getNodeType() != Node.ELEMENT_NODE)
          {
            if (n.getNodeType() == Node.TEXT_NODE && !isSpace(n.getNodeValue()))
              {
                element = root;
                throw error("text is not allowed here: " + n.getNodeValue().trim());
              }
            continue;
          }
        element = (Element) n;
        boolean xsl = isXsl(n), importing = xsl && local(n).equals("import");
        if (importing && !first)
          throw error("xsl:import must come first");
        if (xsl && !importing)
          first = false;
        if (importing || xsl && local(n).equals("include"))
          {
            String href = need("href"), base = root.getOwnerDocument().getDocumentURI();
            Source source = resolver == null ? null : resolver.resolve(href, base);
            if (source == null)
              source = new StreamSource(Transform.resolve(base, href));
            Element other = root(source);
            String uri = other.getOwnerDocument().getDocumentURI();
            if (importing)
              stylesheet(other);
            else
              {
                if (uri != null && reading.contains(uri))
                  throw error("the stylesheet includes itself: " + uri);
                reading.add(uri);
                gather(other, to);
                reading.remove(uri);
              }
          }
        else
          to.add(n);
      }
  }

  private static boolean isSpace(String s)
  {
    for (int i = 0; i < s.length(); i++)
      if (!Expr.isSpace(s.charAt(i)))
        return false;
    return true;
  }

  private void later(Object to)
  {
    later.add(element);
    later.add(to);
  }

  /** An element at the top of a stylesheet, in the order of precedence */
  private void top(int lowest) throws TransformerException, XPathExpressionException
  {
    Element e = element;
    if (!isXsl(e))
      {
        if (e.getAttributeNS(XSL, "version").length() > 0 && !(e.getParentNode() instanceof Element))
          {
            Template t = new Template(precedence, lowest);
            sheet.mode(null).add(new Rule(Pattern.parse("/", this)[0], t, 0.5, position++));
            later(t);
          }
        else if (e.getNamespaceURI() == null)
          throw error("not allowed here");
        return;
      }
    String s = local(e);
    if (s.equals("template"))
      {
        Template t = new Template(precedence, lowest);
        String match = get("match"), name = get("name");
        if (match == null && name == null)
          throw error("neither match nor name");
        if (name != null)
          {
            name = name(name);
            Template other = (Template) named.get(name);
            if (other != null && other.precedence == precedence)
              throw error("template " + name + " exists twice");
            named.put(name, t);
          }
        if (match != null)
          {
            Mode mode = sheet.mode(get("mode") == null ? null : name(get("mode")));
            Pattern[] p = Pattern.parse(match, this);
            String priority = get("priority");
            for (int i = 0; i < p.length; i++)
              mode.add(new Rule(p[i], t, priority == null ? p[i].priority() : Expr.toNumber(priority), position));
            position++;
          }
        later(t);
      }
    else if (s.equals("variable") || s.equals("param"))
      {
        String name = name(need("name"));
        Global g = (Global) globals.get(name);
        if (g == null)
          {
            g = new Global(name, sheet.globals++);
            globals.put(name, g);
          }
        g.element = e;
        g.parameter = s.equals("param");
      }
    else if (s.equals("attribute-set"))
      later(set(name(need("name"))));
    else if (s.equals("key"))
      later(null);
    else if (s.equals("output"))
      output();
    else if (s.equals("strip-space") || s.equals("preserve-space"))
      {
        StringTokenizer st = new StringTokenizer(need("elements"));
        while (st.hasMoreTokens())
          {
            String n = st.nextToken();
            int colon = n.indexOf(':');
            String uri = colon < 0 ? (n.equals("*") ? null : "") : uri(n.substring(0, colon));
            if (colon >= 0 && uri == null)
              throw error("unknown prefix: " + n);
            n = n.substring(colon + 1);
            sheet.space(s.equals("strip-space"), uri, n.equals("*") ? null : n, precedence);
          }
      }
    else if (s.equals("decimal-format"))
      format();
    else if (s.equals("namespace-alias"))
      {
        String from = need("stylesheet-prefix"), to = need("result-prefix");
        from = from.equals("#default") ? "" : from;
        to = to.equals("#default") ? "" : to;
        if (uri(from) == null || uri(to) == null)
          throw error("unknown prefix");
        aliases.put(uri(from), new String[] { uri(to), to });
      }
    else if (s.equals("import"))
      throw error("not allowed here");
    else if (!isLater(e))
      throw error("unknown element");
  }

  private AttributeSet set(String name)
  {
    AttributeSet a = (AttributeSet) sets.get(name);
    if (a == null)
      {
        a = new AttributeSet(name);
        sets.put(name, a);
      }
    return a;
  }

  private AttributeSet[] sets(String names) throws TransformerException
  {
    if (names == null)
      return null;
    StringTokenizer st = new StringTokenizer(names);
    AttributeSet[] a = new AttributeSet[st.countTokens()];
    for (int i = 0; i < a.length; i++)
      a[i] = set(name(st.nextToken()));
    return a.length == 0 ? null : a;
  }

  private void output() throws TransformerException
  {
    String[] names = { OutputKeys.METHOD, OutputKeys.VERSION, OutputKeys.ENCODING, OutputKeys.OMIT_XML_DECLARATION,
                       OutputKeys.STANDALONE, OutputKeys.DOCTYPE_PUBLIC, OutputKeys.DOCTYPE_SYSTEM,
                       OutputKeys.INDENT, OutputKeys.MEDIA_TYPE };
    Properties p = sheet.output;
    for (int i = 0; i < names.length; i++)
      {
        String value = get(names[i]);
        if (value == null)
          continue;
        if (names[i].equals(OutputKeys.METHOD))
          value = name(value);
        p.setProperty(names[i], value);
      }
    String elements = get(OutputKeys.CDATA_SECTION_ELEMENTS);
    if (elements == null)
      return;
    StringBuffer b = new StringBuffer(p.getProperty(OutputKeys.CDATA_SECTION_ELEMENTS, ""));
    StringTokenizer st = new StringTokenizer(elements);
    while (st.hasMoreTokens())
      {
        String n = st.nextToken();
        // Here the default namespace counts
        if (n.indexOf(':') < 0 && uri("").length() > 0)
          n = "{" + uri("") + "}" + n;
        else
          n = name(n);
        b.append(' ').append(n);
      }
    p.setProperty(OutputKeys.CDATA_SECTION_ELEMENTS, b.toString().trim());
  }

  private char character(String name, char value) throws TransformerException
  {
    String s = get(name);
    if (s == null)
      return value;
    if (s.length() != 1)
      throw error(name + " must be one character");
    return s.charAt(0);
  }

  private void format() throws TransformerException
  {
    Numbers n = new Numbers();
    n.decimal = character("decimal-separator", n.decimal);
    n.grouping = character("grouping-separator", n.grouping);
    n.minus = character("minus-sign", n.minus);
    n.percent = character("percent", n.percent);
    n.perMille = character("per-mille", n.perMille);
    n.zero = character("zero-digit", n.zero);
    n.digit = character("digit", n.digit);
    n.separator = character("pattern-separator", n.separator);
    if (get("infinity") != null)
      n.infinity = get("infinity");
    if (get("NaN") != null)
      n.nan = get("NaN");
    sheet.formats.put(get("name") == null ? "" : name(get("name")), n);
  }

  // ----- the second pass: all names are known -----

  private void bodies() throws TransformerException, XPathExpressionException
  {
    sheet.all = new Global[globals.size()];
    // Later ones with the same name have replaced those before
    for (Iterator i = globals.values().iterator(); i.hasNext(); )
      {
        Global g = (Global) i.next();
        sheet.all[g.index] = g;
        element = g.element;
        start();
        g.value = value();
        g.slots = mostSlots;
        g.element = null;
      }
    // The keys before the templates that use them
    for (int i = 0; i < later.size(); i += 2)
      if (later.get(i + 1) == null)
        {
          element = (Element) later.get(i);
          start();
          String name = name(need("name"));
          Key k = (Key) sheet.keys.get(name);
          if (k == null)
            {
              k = new Key(sheet.keys.size());
              sheet.keys.put(name, k);
            }
          k.add(Pattern.parse(need("match"), this), expr("use"));
        }
    for (int i = 0; i < later.size(); i += 2)
      {
        element = (Element) later.get(i);
        Object to = later.get(i + 1);
        start();
        if (to instanceof AttributeSet)
          {
            AttributeSet a = (AttributeSet) to;
            AttributeSet[] use = sets(get("use-attribute-sets"));
            Instr body = body(element, null);
            a.slots = Math.max(a.slots, mostSlots);
            a.add(use, body);
          }
        else if (to != null)
          {
            Template t = (Template) to;
            t.body = isXsl(element) ? body(element, null) : literal();
            t.slots = mostSlots;
            markLast(t.body);
          }
      }
    for (int i = 0; i < calls.size(); i += 2)
      {
        Instr.Call c = (Instr.Call) calls.get(i);
        element = (Element) calls.get(i + 1);
        c.template = (Template) named.get(c.name());
        if (c.template == null)
          throw error("unknown template " + c.name());
      }
    element = null;
    for (Iterator i = sets.values().iterator(); i.hasNext(); )
      {
        String s = ((AttributeSet) i.next()).check();
        if (s != null)
          throw error(s);
      }
    sheet.mode(null);
    for (Iterator i = sheet.modes.values().iterator(); i.hasNext(); )
      ((Mode) i.next()).complete();
  }

  private void start()
  {
    visible.clear();
    slots = 0;
    mostSlots = 0;
  }

  /** Finds the calls that are the last thing a template does */
  private static void markLast(Instr i)
  {
    if (i == null)
      return;
    while (i.next != null)
      i = i.next;
    if (i instanceof Instr.Call)
      ((Instr.Call) i).last = true;
    for (Instr.If f = i instanceof Instr.If ? (Instr.If) i : null; f != null; f = f.otherwise)
      markLast(f.body);
  }

  // ----- expressions -----

  public Expr variable(String uri, String local)
  {
    variableUsed = true;
    String name = uri.length() == 0 ? local : "{" + uri + "}" + local;
    for (int i = visible.size() - 2; i >= 0; i -= 2)
      if (visible.get(i).equals(name))
        return new Variable(((Integer) visible.get(i + 1)).intValue());
    Global g = (Global) globals.get(name);
    return g == null ? null : new Variable(g);
  }

  public Expr function(String uri, String local, Expr[] args) throws XPathExpressionException
  {
    Expr e = Fn.create(uri, local, args, sheet, scope(), element.getOwnerDocument());
    // It may be behind a test with function-available()
    return e == null && uri.length() > 0 ? new Unknown(uri, local) : e;
  }

  private static final class Unknown extends Expr
  {
    private final String name;

    Unknown(String uri, String local)
    {
      name = "{" + uri + "}" + local;
    }

    public Object eval(de.jamiga.xpath.Context c)
    {
      throw new de.jamiga.xpath.XPathError("unknown function " + name + "()");
    }
  }

  private Expr expr(String attribute) throws TransformerException, XPathExpressionException
  {
    return Parser.parse(need(attribute), this);
  }

  /** The value of an attribute with {expressions}, or null */
  private Avt avt(String attribute) throws TransformerException, XPathExpressionException
  {
    String s = get(attribute);
    return s == null ? null : template(s);
  }

  private Avt template(String s) throws TransformerException, XPathExpressionException
  {
    ArrayList parts = new ArrayList();
    if (s.indexOf('{') < 0 && s.indexOf('}') < 0)
      return new Avt(s.length() == 0 ? new Object[0] : new Object[] { s });
    StringBuffer b = new StringBuffer();
    int n = s.length();
    for (int i = 0; i < n; i++)
      {
        char c = s.charAt(i);
        if ((c == '{' || c == '}') && i + 1 < n && s.charAt(i + 1) == c)
          {
            b.append(c);
            i++;
          }
        else if (c == '}')
          throw error("single } in: " + s);
        else if (c == '{')
          {
            int end = i + 1;
            char quote = 0;
            while (end < n && (quote != 0 || s.charAt(end) != '}'))
              {
                char d = s.charAt(end++);
                if (quote != 0)
                  quote = d == quote ? 0 : quote;
                else if (d == '"' || d == '\'')
                  quote = d;
              }
            if (end == n)
              throw error("missing } in: " + s);
            if (b.length() > 0)
              parts.add(b.toString());
            b.setLength(0);
            parts.add(Parser.parse(s.substring(i + 1, end), this));
            i = end;
          }
        else
          b.append(c);
      }
    if (b.length() > 0)
      parts.add(b.toString());
    return new Avt(parts.toArray());
  }

  // ----- instructions -----

  /**
   * Compiles the children of an element.
   * @param skip local name of the XSLT elements to leave out, or null
   */
  private Instr body(Element parent, String skip) throws TransformerException, XPathExpressionException
  {
    Element saved = element;
    int savedVisible = visible.size(), savedSlots = slots;
    Instr first = null, last = null;
    boolean preserve = false, preserveKnown = false;
    for (Node n = parent.getFirstChild(); n != null; n = n.getNextSibling())
      {
        Instr i = null;
        int type = n.getNodeType();
        if (type == Node.TEXT_NODE || type == Node.CDATA_SECTION_NODE)
          {
            String s = n.getNodeValue();
            if (isSpace(s))
              {
                if (!preserveKnown)
                  preserve = preserves(parent);
                preserveKnown = true;
                if (!preserve)
                  continue;
              }
            i = new Instr.Text(s, false);
          }
        else if (type == Node.ELEMENT_NODE)
          {
            if (skip != null && isXsl(n) && local(n).equals(skip))
              continue;
            element = (Element) n;
            i = isXsl(n) ? instruction() : literal();
          }
        if (i == null)
          continue;
        if (last == null)
          first = i;
        else
          last.next = i;
        last = i;
        while (last.next != null)
          last = last.next;	// xsl:fallback can give several
      }
    element = saved;
    while (visible.size() > savedVisible)
      visible.remove(visible.size() - 1);
    slots = savedSlots;
    return first;
  }

  private static boolean preserves(Node e)
  {
    for (; e != null && e.getNodeType() == Node.ELEMENT_NODE; e = e.getParentNode())
      if (((Element) e).hasAttribute("xml:space"))
        return ((Element) e).getAttribute("xml:space").equals("preserve");
    return false;
  }

  /** What the element at hand has for a variable or parameter */
  private Value value() throws TransformerException, XPathExpressionException
  {
    if (get("select") != null)
      return new Value(expr("select"), null);
    return new Value(null, body(element, null));
  }

  private boolean yes(String attribute)
  {
    return "yes".equals(get(attribute));
  }

  private Instr instruction() throws TransformerException, XPathExpressionException
  {
    String s = local(element);
    try
      {
        return instruction(s);
      }
    catch (XPathExpressionException e)
      {
        // Expressions of later versions count only if they are reached
        if (!isLater(element))
          throw new TransformerConfigurationException(where(e.getMessage()), e);
        return new Instr.Fail(where(e.getMessage()));
      }
  }

  private Instr instruction(String s) throws TransformerException, XPathExpressionException
  {
    Element e = element;
    if (s.equals("value-of"))
      return new Instr.ValueOf(expr("select"), yes("disable-output-escaping"));
    if (s.equals("text"))
      {
        StringBuffer b = new StringBuffer();
        for (Node n = e.getFirstChild(); n != null; n = n.getNextSibling())
          if (n.getNodeType() == Node.TEXT_NODE || n.getNodeType() == Node.CDATA_SECTION_NODE)
            b.append(n.getNodeValue());
          else if (n.getNodeType() == Node.ELEMENT_NODE)
            throw error("elements are not allowed here");
        return b.length() == 0 ? null : new Instr.Text(b.toString(), yes("disable-output-escaping"));
      }
    if (s.equals("apply-templates"))
      return new Instr.Apply(get("select") == null ? sheet.children : expr("select"), sorts(),
                             sheet.mode(get("mode") == null ? null : name(get("mode"))), with());
    if (s.equals("call-template"))
      {
        Instr.Call c = new Instr.Call(name(need("name")), with());
        calls.add(c);
        calls.add(e);
        return c;
      }
    if (s.equals("if"))
      return new Instr.If(expr("test"), body(e, null));
    if (s.equals("choose"))
      return choose();
    if (s.equals("for-each"))
      {
        Expr select = expr("select");
        Sort[] sorts = sorts();
        return new Instr.ForEach(select, sorts, body(e, "sort"));
      }
    if (s.equals("variable") || s.equals("param"))
      {
        String name = name(need("name"));
        Value v = value();
        int slot = slots++;
        mostSlots = Math.max(mostSlots, slots);
        visible.add(name);
        visible.add(new Integer(slot));
        return new Instr.Define(s.equals("param") ? name : null, slot, v);
      }
    if (s.equals("element") || s.equals("attribute"))
      {
        Instr.Named n = new Instr.Named(s.equals("attribute"), avt2("name"), avt("namespace"), scope());
        if (s.equals("element"))
          n.sets = sets(get("use-attribute-sets"));
        n.body = body(e, null);
        return n;
      }
    if (s.equals("copy"))
      {
        Instr.Copy c = new Instr.Copy();
        c.sets = sets(get("use-attribute-sets"));
        c.body = body(e, null);
        return c;
      }
    if (s.equals("copy-of"))
      return new Instr.CopyOf(expr("select"));
    if (s.equals("comment"))
      return new Instr.Special(null, body(e, null));
    if (s.equals("processing-instruction"))
      return new Instr.Special(avt2("name"), body(e, null));
    if (s.equals("number"))
      return number();
    if (s.equals("message"))
      return new Instr.Message(body(e, null), yes("terminate"));
    if (s.equals("apply-imports"))
      return new Instr.ApplyImports();
    if (s.equals("fallback"))
      return null;
    if (s.equals("sort") || s.equals("with-param") || s.equals("when") || s.equals("otherwise"))
      throw error("not allowed here");
    if (!isLater(e))
      throw error("unknown element");
    return fallback();
  }

  private Avt avt2(String attribute) throws TransformerException, XPathExpressionException
  {
    need(attribute);
    return avt(attribute);
  }

  /** For an element that is unknown */
  private Instr fallback() throws TransformerException, XPathExpressionException
  {
    Instr first = null, last = null;
    boolean found = false;
    for (Node n = element.getFirstChild(); n != null; n = n.getNextSibling())
      {
        if (!isXsl(n) || !local(n).equals("fallback"))
          continue;
        found = true;
        Instr i = body((Element) n, null);
        if (last == null)
          first = i;
        else
          last.next = i;
        for (last = i == null ? last : i; last != null && last.next != null; )
          last = last.next;
      }
    return found ? first : new Instr.Fail(where("unknown element"));
  }

  private Instr choose() throws TransformerException, XPathExpressionException
  {
    Element e = element;
    Instr.If first = null, last = null;
    boolean end = false;
    for (Node n = e.getFirstChild(); n != null; n = n.getNextSibling())
      {
        if (n.getNodeType() != Node.ELEMENT_NODE)
          continue;
        element = (Element) n;
        boolean when = isXsl(n) && local(n).equals("when");
        if (end || !when && !(isXsl(n) && local(n).equals("otherwise")))
          throw error("not allowed here");
        Instr.If i = new Instr.If(when ? expr("test") : null, body(element, null));
        end = !when;
        if (last == null)
          first = i;
        else
          last.otherwise = i;
        last = i;
      }
    element = e;
    if (first == null)
      throw error("xsl:when is missing");
    return first;
  }

  private Sort[] sorts() throws TransformerException, XPathExpressionException
  {
    Element e = element;
    ArrayList list = new ArrayList();
    for (Node n = e.getFirstChild(); n != null; n = n.getNextSibling())
      if (isXsl(n) && local(n).equals("sort"))
        {
          element = (Element) n;
          Sort s = new Sort();
          s.select = get("select") == null ? Parser.parse("string(.)", this) : expr("select");
          s.type = avt("data-type");
          s.order = avt("order");
          s.caseOrder = avt("case-order");
          list.add(s);
        }
    element = e;
    if (list.isEmpty())
      return null;
    Sort[] sorts = new Sort[list.size()];
    list.toArray(sorts);
    return sorts;
  }

  private Instr.With with() throws TransformerException, XPathExpressionException
  {
    Element e = element;
    Instr.With list = null;
    for (Node n = e.getFirstChild(); n != null; n = n.getNextSibling())
      if (isXsl(n) && local(n).equals("with-param"))
        {
          element = (Element) n;
          Instr.With w = new Instr.With();
          w.name = name(need("name"));
          w.value = value();
          w.next = list;
          list = w;
        }
    element = e;
    return list;
  }

  private Instr number() throws TransformerException, XPathExpressionException
  {
    Instr.Number n = new Instr.Number();
    variableUsed = false;
    if (get("value") != null)
      n.value = expr("value");
    String level = get("level");
    n.level = "multiple".equals(level) ? Instr.Number.MULTIPLE
      : "any".equals(level) ? Instr.Number.ANY : Instr.Number.SINGLE;
    if (get("count") != null)
      n.count = Pattern.parse(get("count"), this);
    if (get("from") != null)
      n.from = Pattern.parse(get("from"), this);
    n.index = n.value != null || variableUsed ? -1 : sheet.numbers++;
    n.format = avt("format");
    n.separator = avt("grouping-separator");
    n.groupSize = avt("grouping-size");
    return n;
  }

  // ----- elements for the result -----

  /** Whether a list of prefixes in the element or one above has the URI */
  private boolean isListed(String attribute, String uri)
  {
    Element saved = element;
    boolean found = false;
    for (Node e = saved; !found && e != null && e.getNodeType() == Node.ELEMENT_NODE; e = e.getParentNode())
      {
        element = (Element) e;
        String s = isXsl(e) ? (isStylesheet(element) ? element.getAttribute(attribute) : "")
          : element.getAttributeNS(XSL, attribute);
        if (s == null || s.length() == 0)
          continue;
        StringTokenizer st = new StringTokenizer(s);
        while (!found && st.hasMoreTokens())
          {
            String prefix = st.nextToken();
            found = uri.equals(uri(prefix.equals("#default") ? "" : prefix));
          }
      }
    element = saved;
    return found;
  }

  private boolean isExtension(String uri)
  {
    return uri.length() > 0 && isListed("extension-element-prefixes", uri);
  }

  private Instr literal() throws TransformerException, XPathExpressionException
  {
    Element e = element;
    String uri = Out.uri(e);
    if (isExtension(uri))
      return fallback();
    Instr.Literal l = new Instr.Literal();
    l.uri = uri;
    l.name = e.getNodeName();
    String[] alias = (String[]) aliases.get(uri);
    if (alias != null)
      {
        l.uri = alias[0];
        l.name = (alias[1].length() == 0 ? "" : alias[1] + ":") + local(e);
      }
    // Directly in another one, only what is new
    Node parent = e.getParentNode();
    boolean nested = parent != null && parent.getNodeType() == Node.ELEMENT_NODE && !isXsl(parent)
      && !isExtension(Out.uri(parent));
    String[] scope = scope();
    ArrayList spaces = new ArrayList();
    for (int i = 0; i < scope.length; i += 2)
      {
        String prefix = scope[i], u = scope[i + 1];
        if (nested && !e.hasAttribute(prefix.length() == 0 ? "xmlns" : "xmlns:" + prefix))
          continue;
        if (u.length() == 0 || u.equals(XSL) || aliases.containsKey(u) || isExtension(u)
            || isListed("exclude-result-prefixes", u))
          continue;
        spaces.add(prefix);
        spaces.add(u);
      }
    l.spaces = new String[spaces.size()];
    spaces.toArray(l.spaces);
    ArrayList names = new ArrayList(), values = new ArrayList();
    NamedNodeMap map = e.getAttributes();
    for (int i = 0; i < map.getLength(); i++)
      {
        Node a = map.item(i);
        if (NodeSet.isNamespace(a))
          continue;
        String u = Out.uri(a), name = a.getNodeName();
        if (u.equals(XSL))
          {
            if (local(a).equals("use-attribute-sets"))
              l.sets = sets(a.getNodeValue());
            continue;
          }
        alias = u.length() == 0 ? null : (String[]) aliases.get(u);
        if (alias != null)
          {
            u = alias[0];
            name = (alias[1].length() == 0 ? "" : alias[1] + ":") + local(a);
          }
        names.add(u);
        names.add(name);
        try
          {
            values.add(template(a.getNodeValue()));
          }
        catch (XPathExpressionException x)
          {
            throw new TransformerConfigurationException(where(x.getMessage()), x);
          }
      }
    l.names = new String[names.size()];
    names.toArray(l.names);
    l.values = new Expr[values.size()];
    values.toArray(l.values);
    l.body = body(e, null);
    return l;
  }
}

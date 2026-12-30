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

package de.jamiga.xml;

import java.io.IOException;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.io.UnsupportedEncodingException;
import java.io.Writer;
import java.util.Properties;
import java.util.StringTokenizer;

import javax.xml.transform.OutputKeys;
import javax.xml.transform.Result;

import org.xml.sax.Attributes;
import org.xml.sax.ContentHandler;
import org.xml.sax.Locator;
import org.xml.sax.SAXException;
import org.xml.sax.ext.LexicalHandler;

/**
 * Writes SAX events as XML, HTML or plain text, with the output properties
 * of javax.xml.transform. Nothing but the names of the open elements is kept
 * in memory. Characters that the encoding does not have are written as
 * character references.
 */
public final class Serializer implements ContentHandler, LexicalHandler
{
  /** Spaces per level with INDENT; 0 by default, as in other implementations */
  static final String INDENT_AMOUNT = "{http://xml.apache.org/xslt}indent-amount";
  static final String INDENT_AMOUNT2 = "{http://xml.apache.org/xalan}indent-amount";

  private static final int XML = 0;
  private static final int HTML = 1;
  private static final int TEXT = 2;
  /** Not known before the first element: "html" makes it HTML */
  private static final int UNKNOWN = 3;

  private static final String EMPTY_HTML
    = " area base basefont br col frame hr img input isindex link meta param ";
  private static final String BLOCK_HTML
    = " html head body title meta link script style div p table tr td th thead tbody tfoot"
      + " ul ol li dl dt dd h1 h2 h3 h4 h5 h6 hr form blockquote pre center frameset frame noframes base ";
  private static final String BOOLEAN_HTML
    = " checked compact declare defer disabled ismap multiple nohref noresize noshade nowrap readonly selected ";
  /** From &amp;nbsp; (160) to &amp;yuml; (255) */
  private static final String[] ENTITIES = {
    "nbsp", "iexcl", "cent", "pound", "curren", "yen", "brvbar", "sect", "uml", "copy", "ordf", "laquo",
    "not", "shy", "reg", "macr", "deg", "plusmn", "sup2", "sup3", "acute", "micro", "para", "middot",
    "cedil", "sup1", "ordm", "raquo", "frac14", "frac12", "frac34", "iquest", "Agrave", "Aacute", "Acirc",
    "Atilde", "Auml", "Aring", "AElig", "Ccedil", "Egrave", "Eacute", "Ecirc", "Euml", "Igrave", "Iacute",
    "Icirc", "Iuml", "ETH", "Ntilde", "Ograve", "Oacute", "Ocirc", "Otilde", "Ouml", "times", "Oslash",
    "Ugrave", "Uacute", "Ucirc", "Uuml", "Yacute", "THORN", "szlig", "agrave", "aacute", "acirc", "atilde",
    "auml", "aring", "aelig", "ccedil", "egrave", "eacute", "ecirc", "euml", "igrave", "iacute", "icirc",
    "iuml", "eth", "ntilde", "ograve", "oacute", "ocirc", "otilde", "ouml", "divide", "oslash", "ugrave",
    "uacute", "ucirc", "uuml", "yacute", "thorn", "yuml"
  };

  private final Writer out;
  private final char[] buf = new char[1024];
  private int used;
  /** The highest character that is written as it is */
  private final char highest;

  private int method;
  private final String encoding;
  private final String version;
  private final String standalone;
  private final boolean declaration;
  private final boolean indent;
  private int indentAmount;
  private final String doctypePublic;
  private final String doctypeSystem;
  private final String mediaType;
  /** " name {uri}name ", or null */
  private final String cdataElements;

  private boolean doctypeDone;
  private boolean startDone;
  /** The start tag of the last element still needs its "&gt;" */
  private boolean tagOpen;
  /** The last thing written in this element was text */
  private boolean afterText;
  private boolean inCdata;
  private boolean inDtd;
  private boolean noEscape;
  /** Text of &lt;script&gt; and &lt;style&gt; is not escaped in HTML */
  private boolean rawHtml;
  /** End and beginning of a CDATA section must not make a "]]&gt;" */
  private int brackets;

  private int depth;
  private String[] names = new String[16];
  private boolean[] cdata = new boolean[16];
  /** Number of namespace declarations before each open element */
  private int[] nsBefore = new int[16];

  /** Namespaces declared so far: prefix, URI, prefix, URI ... */
  private String[] ns = new String[16];
  private int nsCount;
  /** Those before this index are written already */
  private int nsWritten;
  private int newPrefix;

  /**
   * @param out where the bytes go
   * @param properties output properties, or null
   */
  public Serializer(OutputStream out, Properties properties) throws UnsupportedEncodingException
  {
    this(null, out, properties);
  }

  /**
   * @param out where the characters go
   * @param properties output properties, or null
   */
  public Serializer(Writer out, Properties properties)
  {
    this(out, properties, encoding(properties));
  }

  private Serializer(Writer none, OutputStream out, Properties properties) throws UnsupportedEncodingException
  {
    this(writer(out, encoding(properties)), properties, encoding(properties));
  }

  private Serializer(Writer out, Properties p, String encoding)
  {
    if (p == null)
      p = new Properties();
    this.out = out;
    this.encoding = encoding;
    String m = p.getProperty(OutputKeys.METHOD);
    method = m == null ? UNKNOWN : m.equals("html") ? HTML : m.equals("text") ? TEXT : XML;
    String e = encoding.toUpperCase(java.util.Locale.ENGLISH);
    if (e.startsWith("UTF"))
      highest = '\uffff';
    else if (e.equals("ISO-8859-1") || e.equals("ISO8859_1") || e.equals("8859_1") || e.equals("LATIN1"))
      highest = '\u00ff';
    else
      highest = '\u007f';
    version = p.getProperty(OutputKeys.VERSION);
    standalone = p.getProperty(OutputKeys.STANDALONE);
    declaration = !"yes".equals(p.getProperty(OutputKeys.OMIT_XML_DECLARATION));
    String i = p.getProperty(OutputKeys.INDENT);
    indent = i == null ? method == HTML : i.equals("yes");
    String amount = p.getProperty(INDENT_AMOUNT);
    if (amount == null)
      amount = p.getProperty(INDENT_AMOUNT2);
    if (amount != null)
      try
        {
          indentAmount = Math.max(0, Integer.parseInt(amount.trim()));
        }
      catch (NumberFormatException x)
        {
        }
    doctypePublic = p.getProperty(OutputKeys.DOCTYPE_PUBLIC);
    doctypeSystem = p.getProperty(OutputKeys.DOCTYPE_SYSTEM);
    mediaType = p.getProperty(OutputKeys.MEDIA_TYPE);
    String c = p.getProperty(OutputKeys.CDATA_SECTION_ELEMENTS);
    if (c != null)
      {
        StringBuffer all = new StringBuffer(" ");
        StringTokenizer st = new StringTokenizer(c);
        while (st.hasMoreTokens())
          all.append(st.nextToken()).append(' ');
        c = all.length() > 1 ? all.toString() : null;
      }
    cdataElements = c;
  }

  private static String encoding(Properties p)
  {
    String e = p == null ? null : p.getProperty(OutputKeys.ENCODING);
    return e == null || e.length() == 0 ? "UTF-8" : e;
  }

  private static Writer writer(OutputStream out, String encoding) throws UnsupportedEncodingException
  {
    String e = encoding.toUpperCase(java.util.Locale.ENGLISH);
    if (e.startsWith("UTF-16"))
      return new Utf16Writer(out, e.endsWith("LE"), e.length() == 6);
    // All others start with ASCII, and only that is written
    return new OutputStreamWriter(out, e.equals("UTF-8") || e.equals("UTF8") ? "UTF-8" : "ISO-8859-1");
  }

  /** The class library has no UTF-16 for writers */
  private static final class Utf16Writer extends Writer
  {
    private final OutputStream out;
    private final boolean little;
    private boolean mark;

    Utf16Writer(OutputStream out, boolean little, boolean mark)
    {
      this.out = out;
      this.little = little;
      this.mark = mark;
    }

    public void write(char[] c, int off, int len) throws IOException
    {
      byte[] b = new byte[2 * len];
      int high = little ? 1 : 0;
      for (int i = 0; i < len; i++)
        {
          b[2 * i + high] = (byte) (c[off + i] >> 8);
          b[2 * i + 1 - high] = (byte) c[off + i];
        }
      if (mark)
        {
          mark = false;
          out.write(new byte[] { (byte) 0xfe, (byte) 0xff });
        }
      out.write(b);
    }

    public void flush() throws IOException
    {
      out.flush();
    }

    public void close() throws IOException
    {
      out.close();
    }
  }

  // ----- output -----

  private void flushBuffer() throws SAXException
  {
    if (used > 0)
      try
        {
          out.write(buf, 0, used);
          used = 0;
        }
      catch (IOException e)
        {
          throw new SAXException(e);
        }
  }

  private void put(char c) throws SAXException
  {
    if (used == buf.length)
      flushBuffer();
    buf[used++] = c;
  }

  private void put(String s) throws SAXException
  {
    int length = s.length();
    if (length > buf.length)
      {
        for (int i = 0; i < length; i++)
          put(s.charAt(i));
        return;
      }
    if (used + length > buf.length)
      flushBuffer();
    s.getChars(0, length, buf, used);
    used += length;
  }

  private void put(char[] c, int off, int length) throws SAXException
  {
    while (length > 0)
      {
        if (used == buf.length)
          flushBuffer();
        int n = Math.min(length, buf.length - used);
        System.arraycopy(c, off, buf, used, n);
        used += n;
        off += n;
        length -= n;
      }
  }

  private void newLine() throws SAXException
  {
    put('\n');
    for (int i = depth * indentAmount; i > 0; i--)
      put(' ');
  }

  private static boolean isSurrogate(char c)
  {
    return c >= '\ud800' && c <= '\udfff';
  }

  /** Puts the character at i as a reference; returns the index of its last half */
  private int putReference(char[] c, int i, int end) throws SAXException
  {
    int code = c[i];
    if (code >= 0xd800 && code < 0xdc00 && i + 1 < end && c[i + 1] >= '\udc00' && c[i + 1] <= '\udfff')
      code = ((code - 0xd800) << 10) + (c[++i] - 0xdc00) + 0x10000;
    put("&#");
    put(Integer.toString(code));
    put(';');
    return i;
  }

  private void putEscaped(char[] c, int off, int length, boolean attribute) throws SAXException
  {
    int end = off + length;
    int start = off;
    for (int i = off; i < end; i++)
      {
        char x = c[i];
        String s = null;
        if (x >= ' ' && x < '\u007f')
          {
            if (x == '<')
              s = attribute && method == HTML ? null : "&lt;";
            else if (x == '>')
              s = attribute && method == HTML ? null : "&gt;";
            else if (x == '&')
              // HTML 4.01 B.7.1: "&{" in attributes is a macro
              s = attribute && method == HTML && i + 1 < end && c[i + 1] == '{' ? null : "&amp;";
            else if (x == '"' && attribute)
              s = "&quot;";
            if (s == null)
              continue;
          }
        else if (method == HTML && x >= '\u00a0' && x <= '\u00ff' && (x > highest || x == '\u00a0'))
          s = "&" + ENTITIES[x - 160] + ";";
        else if (x < ' ' ? !(x == '\r' || attribute && method != HTML && (x == '\n' || x == '\t'))
                         : x <= highest && !isSurrogate(x))
          continue;
        put(c, start, i - start);
        if (s != null)
          put(s);
        else
          i = putReference(c, i, end);
        start = i + 1;
      }
    put(c, start, end - start);
  }

  private void putAttribute(String name, String value) throws SAXException
  {
    put(' ');
    put(name);
    if (method == HTML && name.equalsIgnoreCase(value) && isOneOf(BOOLEAN_HTML, name))
      return;
    put("=\"");
    char[] c = value.toCharArray();
    putEscaped(c, 0, c.length, true);
    put('"');
  }

  private static boolean isOneOf(String list, String name)
  {
    return list.indexOf(" " + name.toLowerCase(java.util.Locale.ENGLISH) + " ") >= 0;
  }

  /** The XML declaration; the method must be known */
  private void start() throws SAXException
  {
    if (startDone)
      return;
    startDone = true;
    if (method == UNKNOWN)
      method = XML;
    if (method != XML || !declaration)
      return;
    put("<?xml version=\"");
    put(version == null ? "1.0" : version);
    put("\" encoding=\"");
    put(encoding);
    put('"');
    if (standalone != null)
      {
        put(" standalone=\"");
        put(standalone);
        put('"');
      }
    put("?>");
    if (indent)
      put('\n');
  }

  private void putDoctype(String name, String publicId, String systemId) throws SAXException
  {
    if (doctypeDone)
      return;
    doctypeDone = true;
    if (doctypePublic != null)
      publicId = doctypePublic;
    if (doctypeSystem != null)
      systemId = doctypeSystem;
    // XML needs a system identifier for a public one
    if (systemId == null && (publicId == null || method != HTML))
      return;
    put("<!DOCTYPE ");
    put(name);
    if (publicId != null)
      {
        put(" PUBLIC \"");
        put(publicId);
        put('"');
      }
    else
      put(" SYSTEM");
    if (systemId != null)
      {
        char quote = systemId.indexOf('"') >= 0 ? '\'' : '"';
        put(' ');
        put(quote);
        put(systemId);
        put(quote);
      }
    put(">\n");
  }

  private void endTag() throws SAXException
  {
    if (tagOpen)
      {
        tagOpen = false;
        put('>');
      }
  }

  // ----- namespaces -----

  private String uriOf(String prefix, int from)
  {
    for (int i = nsCount - 2; i >= from; i -= 2)
      if (ns[i].equals(prefix))
        return ns[i + 1];
    return null;
  }

  private void declare(String prefix, String uri)
  {
    if (prefix.equals("xml") || prefix.equals("xmlns"))
      return;
    if (uriOf(prefix, nsWritten) != null)
      return;		// this element has it
    String old = uriOf(prefix, 0);
    if (uri.equals(old == null && prefix.length() == 0 ? "" : old))
      return;
    if (nsCount == ns.length)
      {
        String[] n = new String[2 * nsCount];
        System.arraycopy(ns, 0, n, 0, nsCount);
        ns = n;
      }
    ns[nsCount++] = prefix;
    ns[nsCount++] = uri;
  }

  private static String prefixOf(String qName)
  {
    int colon = qName.indexOf(':');
    return colon < 0 ? "" : qName.substring(0, colon);
  }

  // ----- ContentHandler -----

  public void setDocumentLocator(Locator locator)
  {
  }

  public void startDocument() throws SAXException
  {
  }

  public void endDocument() throws SAXException
  {
    if (method != TEXT)
      {
        start();
        if (indent && !afterText)
          put('\n');
      }
    flushBuffer();
    try
      {
        out.flush();
      }
    catch (IOException e)
      {
        throw new SAXException(e);
      }
  }

  public void startPrefixMapping(String prefix, String uri) throws SAXException
  {
    declare(prefix == null ? "" : prefix, uri == null ? "" : uri);
  }

  public void endPrefixMapping(String prefix) throws SAXException
  {
  }

  public void startElement(String uri, String localName, String qName, Attributes atts) throws SAXException
  {
    if (uri == null)
      uri = "";
    if (qName == null || qName.length() == 0)
      qName = localName;
    if (method == UNKNOWN)
      method = uri.length() == 0 && qName.equalsIgnoreCase("html") ? HTML : XML;
    if (depth == names.length)
      grow();
    int before = nsWritten;
    if (method != TEXT)
      {
        start();
        endTag();
        putDoctype(qName, null, null);
        if (indent && !afterText && (method == XML || isOneOf(BLOCK_HTML, qName))
            && depth > 0)
          newLine();
        put('<');
        put(qName);
        int count = atts.getLength();
        for (int i = 0; i < count; i++)
          {
            String name = atts.getQName(i);
            if (name != null && name.startsWith("xmlns"))
              {
                if (name.length() == 5)
                  declare("", atts.getValue(i));
                else if (name.charAt(5) == ':')
                  declare(name.substring(6), atts.getValue(i));
              }
          }
        // Only names of parsers and trees with namespaces have a local part
        if (localName != null && localName.length() > 0)
          {
            String prefix = prefixOf(qName);
            if (prefix.length() == 0 || uri.length() > 0)
              declare(prefix, uri);
          }
        String[] renamed = null;
        for (int i = 0; i < count; i++)
          {
            String u = atts.getURI(i);
            String name = atts.getQName(i);
            if (u == null || u.length() == 0 || u.equals("http://www.w3.org/2000/xmlns/")
                || name != null && (name.startsWith("xmlns") || name.startsWith("xml:")))
              continue;
            String prefix = name == null ? "" : prefixOf(name);
            if (prefix.length() > 0 && uriOf(prefix, 0) == null)
              declare(prefix, u);
            if (prefix.length() == 0 || !u.equals(uriOf(prefix, 0)))
              {
                // The prefix is missing or means something else
                prefix = null;
                for (int j = nsCount - 2; j >= 0 && prefix == null; j -= 2)
                  if (ns[j + 1].equals(u) && ns[j].length() > 0 && u.equals(uriOf(ns[j], 0)))
                    prefix = ns[j];
                while (prefix == null)
                  {
                    prefix = "ns" + newPrefix++;
                    if (uriOf(prefix, 0) == null)
                      declare(prefix, u);
                    else
                      prefix = null;
                  }
                if (renamed == null)
                  renamed = new String[count];
                renamed[i] = prefix + ":" + atts.getLocalName(i);
              }
          }
        for (int i = nsWritten; i < nsCount; i += 2)
          putAttribute(ns[i].length() == 0 ? "xmlns" : "xmlns:" + ns[i], ns[i + 1]);
        for (int i = 0; i < count; i++)
          {
            String name = atts.getQName(i);
            if (name == null || name.length() == 0)
              name = atts.getLocalName(i);
            if (name.startsWith("xmlns") && (name.length() == 5 || name.charAt(5) == ':'))
              continue;
            putAttribute(renamed != null && renamed[i] != null ? renamed[i] : name, atts.getValue(i));
          }
        tagOpen = true;
        if (method == HTML)
          {
            rawHtml = qName.equalsIgnoreCase("script") || qName.equalsIgnoreCase("style");
            if (qName.equalsIgnoreCase("head"))
              {
                endTag();
                if (indent)
                  put('\n');
                put("<meta http-equiv=\"Content-Type\" content=\"");
                put(mediaType == null ? "text/html" : mediaType);
                put("; charset=");
                put(encoding);
                put("\">");
              }
          }
      }
    names[depth] = qName;
    nsBefore[depth] = before;
    nsWritten = nsCount;
    cdata[depth] = cdataElements != null
      && cdataElements.indexOf(uri.length() == 0 ? " " + qName + " " : " {" + uri + "}" + localName + " ") >= 0;
    depth++;
    afterText = false;
  }

  private void grow()
  {
    int size = 2 * depth;
    String[] n = new String[size];
    System.arraycopy(names, 0, n, 0, depth);
    names = n;
    boolean[] c = new boolean[size];
    System.arraycopy(cdata, 0, c, 0, depth);
    cdata = c;
    int[] b = new int[size];
    System.arraycopy(nsBefore, 0, b, 0, depth);
    nsBefore = b;
  }

  public void endElement(String uri, String localName, String qName) throws SAXException
  {
    depth--;
    String name = names[depth];
    names[depth] = null;
    if (method != TEXT)
      {
        if (method == HTML && isOneOf(EMPTY_HTML, name))
          endTag();
        else if (tagOpen && method == XML)
          {
            tagOpen = false;
            put("/>");
          }
        else
          {
            boolean empty = tagOpen;
            endTag();
            if (indent && !afterText && !empty && (method == XML || isOneOf(BLOCK_HTML, name)))
              newLine();
            put("</");
            put(name);
            put('>');
          }
        rawHtml = false;
      }
    while (nsCount > nsWritten)
      ns[--nsCount] = null;
    // Forget what this element declared
    int first = nsBefore[depth];
    while (nsCount > first)
      ns[--nsCount] = null;
    nsWritten = first;
    afterText = false;
  }

  public void characters(char[] c, int off, int length) throws SAXException
  {
    if (length == 0)
      return;
    if (method == TEXT)
      {
        put(c, off, length);
        return;
      }
    if (depth == 0)
      {
        // Only in fragments: text outside of the document element
        if (method == UNKNOWN)
          method = XML;
        start();
      }
    endTag();
    afterText = true;
    if (noEscape || rawHtml)
      put(c, off, length);
    else if (inCdata || cdata[Math.max(0, depth - 1)] && depth > 0 && method == XML)
      {
        if (!inCdata)
          put("<![CDATA[");
        putCdata(c, off, length);
        if (!inCdata)
          put("]]>");
      }
    else
      putEscaped(c, off, length, false);
  }

  private void putCdata(char[] c, int off, int length) throws SAXException
  {
    if (!inCdata)
      brackets = 0;
    int end = off + length;
    for (int i = off; i < end; i++)
      {
        char x = c[i];
        if (x == '>' && brackets >= 2)
          put("]]><![CDATA[");
        brackets = x == ']' ? brackets + 1 : 0;
        if (x > highest || isSurrogate(x))
          {
            put("]]>");
            i = putReference(c, i, end);
            put("<![CDATA[");
          }
        else
          put(x);
      }
  }

  public void ignorableWhitespace(char[] c, int off, int length) throws SAXException
  {
    characters(c, off, length);
  }

  public void processingInstruction(String target, String data) throws SAXException
  {
    if (target.equals(Result.PI_DISABLE_OUTPUT_ESCAPING))
      {
        noEscape = true;
        return;
      }
    if (target.equals(Result.PI_ENABLE_OUTPUT_ESCAPING))
      {
        noEscape = false;
        return;
      }
    if (method == TEXT || inDtd)
      return;
    start();
    endTag();
    if (indent && !afterText && depth > 0)
      newLine();
    put("<?");
    put(target);
    if (data != null && data.length() > 0)
      {
        put(' ');
        put(data);
      }
    put(method == HTML ? ">" : "?>");
    if (depth == 0 && indent)
      put('\n');
  }

  public void skippedEntity(String name) throws SAXException
  {
    if (method == TEXT || name.startsWith("%") || name.equals("[dtd]"))
      return;
    endTag();
    put('&');
    put(name);
    put(';');
    afterText = true;
  }

  // ----- LexicalHandler -----

  public void startDTD(String name, String publicId, String systemId) throws SAXException
  {
    inDtd = true;
    if (method == UNKNOWN)
      method = name.equalsIgnoreCase("html") && publicId != null && publicId.indexOf("XHTML") < 0 ? HTML : XML;
    if (method == TEXT)
      return;
    start();
    putDoctype(name, publicId, systemId);
  }

  public void endDTD() throws SAXException
  {
    inDtd = false;
  }

  public void startEntity(String name) throws SAXException
  {
  }

  public void endEntity(String name) throws SAXException
  {
  }

  public void startCDATA() throws SAXException
  {
    if (method == XML)
      {
        endTag();
        put("<![CDATA[");
        inCdata = true;
        brackets = 0;
        afterText = true;
      }
  }

  public void endCDATA() throws SAXException
  {
    if (inCdata)
      {
        put("]]>");
        inCdata = false;
      }
  }

  public void comment(char[] c, int off, int length) throws SAXException
  {
    if (method == TEXT || inDtd)
      return;
    if (method == UNKNOWN && !startDone)
      method = XML;
    start();
    endTag();
    if (indent && !afterText && depth > 0)
      newLine();
    put("<!--");
    // No references here
    for (int i = off; i < off + length; i++)
      put(c[i] > highest || c[i] >= '\ud800' && c[i] < '\ue000' ? '?' : c[i]);
    put("-->");
    if (depth == 0 && indent)
      put('\n');
  }
}

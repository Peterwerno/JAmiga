/*
 * File:    ci/XmlTest.java
 * Project: JAmiga
 *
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
 *
 */

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.StringReader;
import java.io.StringWriter;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.parsers.SAXParserFactory;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Templates;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerException;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMResult;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;
import javax.xml.transform.stream.StreamSource;
import javax.xml.xpath.XPath;
import javax.xml.xpath.XPathConstants;
import javax.xml.xpath.XPathExpressionException;
import javax.xml.xpath.XPathFactory;

import org.w3c.dom.DOMException;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.Attributes;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;
import org.xml.sax.helpers.DefaultHandler;

/**
 * XML: SAX, DOM, writing, XPath and XSLT. The output must be the same as
 * with the JDK.
 *   java XmlTest [sax] [dom] [xpath] [xslt]
 *   java XmlTest time <file.xml>
 */
public class XmlTest {
    static final String BOOKS =
        "<?xml version='1.0' encoding='ISO-8859-1'?>\n"
        + "<!DOCTYPE lib [<!ATTLIST book id ID #IMPLIED zz CDATA 'de'><!ENTITY me 'J&#xe4;rg &amp; Co'>]>\n"
        + "<?style one two?>\n"
        + "<lib xmlns:d='urn:d' name='Main'>\n"
        + "  <!-- first -->\n"
        + "  <book id='b1' price='12.50' year='1999'><title>Zebra &lt;&me;&gt;</title><author>Kay</author><author>Ann</author></book>\n"
        + "  <book id='b2' price='7' year='1985'><title>Amiga ROM</title><author>Bob</author></book>\n"
        + "  <book id='b3' lang='en' price='30.125' year='2001'><title>alpha</title><author>Ann</author><d:note d:x='1'>Sch\u00f6n</d:note></book>\n"
        + "  <group><book id='b4' price='1200' year='1985'><title>Beta</title><author>Zoe</author></book></group>\n"
        + "  <para>Some <b>bold</b> and <![CDATA[<i>raw</i>]]> text.</para>\n"
        + "</lib>\n";

    static void line(String s) {
        System.out.println(s);
    }

    static String quote(String s) {
        if (s == null) return "null";
        StringBuffer b = new StringBuffer("\"");
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\n') b.append("\\n");
            else if (c < ' ' || c > '~') b.append("\\u").append(Integer.toHexString(c));
            else b.append(c);
        }
        return b.append('"').toString();
    }

    static byte[] bytes(String s) throws Exception {
        return s.getBytes("ISO-8859-1");
    }

    // ----- SAX -----

    static class Printer extends DefaultHandler {
        StringBuffer text = new StringBuffer();

        void flush() {
            if (text.length() > 0) line("text " + quote(text.toString()));
            text.setLength(0);
        }

        public void startDocument() {
            line("start");
        }

        public void endDocument() {
            flush();
            line("end");
        }

        public void startPrefixMapping(String prefix, String uri) {
            flush();
            line("prefix " + prefix + "=" + uri);
        }

        public void startElement(String uri, String local, String name, Attributes atts) {
            flush();
            StringBuffer b = new StringBuffer("<" + name + "> {" + uri + "}" + local);
            for (int i = 0; i < atts.getLength(); i++)
                b.append(" ").append(atts.getQName(i)).append(":").append(atts.getType(i)).append("=").append(quote(atts.getValue(i)));
            line(b.toString());
        }

        public void endElement(String uri, String local, String name) {
            flush();
            line("</" + name + ">");
        }

        public void characters(char[] c, int off, int len) {
            text.append(c, off, len);
        }

        public void processingInstruction(String target, String data) {
            flush();
            line("pi " + target + " " + quote(data));
        }

        public void fatalError(SAXParseException e) throws SAXException {
            line("fatal in line " + e.getLineNumber());
            throw e;
        }
    }

    static void sax() throws Exception {
        SAXParserFactory f = SAXParserFactory.newInstance();
        f.setNamespaceAware(true);
        f.newSAXParser().parse(new ByteArrayInputStream(bytes(BOOKS)), new Printer());
        String[] bad = { "<a>\n<b></a>", "<a", "<a>&x;</a>", "", "<a/><b/>", "<a b='1' b='2'/>", "<a>\n\n<b x=1/></a>", "<p:a/>" };
        for (int i = 0; i < bad.length; i++)
            try {
                f.newSAXParser().parse(new InputSource(new StringReader(bad[i])), new DefaultHandler());
                line(bad[i] + " accepted");
            } catch (SAXException e) {
                line("bad " + i + " refused");
            }
    }

    // ----- DOM -----

    static Document parse(String s) throws Exception {
        DocumentBuilderFactory f = DocumentBuilderFactory.newInstance();
        f.setNamespaceAware(true);
        return f.newDocumentBuilder().parse(new ByteArrayInputStream(bytes(s)));
    }

    static void show(Node n, String indent) {
        line(indent + n.getNodeType() + " " + n.getNodeName() + " " + quote(n.getNodeValue())
             + (n instanceof Element ? " atts " + n.getAttributes().getLength() : ""));
        if (n.getNodeType() != Node.DOCUMENT_TYPE_NODE)
            for (Node c = n.getFirstChild(); c != null; c = c.getNextSibling()) show(c, indent + " ");
    }

    static String write(Node n, String method, String indent, String declaration) throws Exception {
        Transformer t = TransformerFactory.newInstance().newTransformer();
        if (method != null) t.setOutputProperty(OutputKeys.METHOD, method);
        if (indent != null) t.setOutputProperty(OutputKeys.INDENT, indent);
        t.setOutputProperty(OutputKeys.OMIT_XML_DECLARATION, declaration);
        t.setOutputProperty(OutputKeys.ENCODING, "ISO-8859-1");
        ByteArrayOutputStream o = new ByteArrayOutputStream();
        t.transform(new DOMSource(n), new StreamResult(o));
        return o.toString("ISO-8859-1");
    }

    static void dom() throws Exception {
        Document d = parse(BOOKS);
        show(d, "");
        NodeList l = d.getElementsByTagName("title");
        line("titles " + l.getLength() + " " + l.item(3).getFirstChild().getNodeValue());
        line("ns " + d.getElementsByTagNameNS("urn:d", "note").getLength() + " " + d.getElementsByTagNameNS("*", "*").getLength());
        Element b = d.getElementById("b2");
        line("id " + b.getAttribute("year") + " zz " + b.getAttribute("zz") + " none " + quote(b.getAttribute("none")));
        // Changes
        Element n = d.createElement("neu");
        n.setAttribute("a", "1 < \"2\" & '3'\n");
        n.appendChild(d.createTextNode("x < y & z > \u00e4\u20ac"));
        n.appendChild(d.createComment(" c "));
        Node group = b.getParentNode();
        group.insertBefore(n, b);
        group.removeChild(b);
        n.appendChild(b.cloneNode(true));
        b.setAttribute("year", "1986");
        Node lib = d.getDocumentElement();
        while (lib.getFirstChild() != n) lib.removeChild(lib.getFirstChild());
        try {
            n.appendChild(lib);
            line("appended");
        } catch (DOMException e) {
            line("DOMException " + e.code);
        }
        try {
            d.createElement("a b");
            line("created");
        } catch (DOMException e) {
            line("DOMException " + e.code);
        }
        lib.normalize();
        line(quote(write(n, "xml", null, "yes")));
        line("titles " + l.getLength());
        // A new tree
        DocumentBuilder builder = DocumentBuilderFactory.newInstance().newDocumentBuilder();
        Document e = builder.newDocument();
        Element r = e.createElement("root");
        e.appendChild(r);
        for (int i = 0; i < 3; i++) {
            Element x = e.createElement("item");
            x.setAttribute("n", "" + i);
            if (i > 0) x.appendChild(e.createTextNode("Text " + i));
            r.appendChild(x);
        }
        r.appendChild(e.importNode(d.getElementsByTagName("group").item(0), true));
        line(write(e, null, "yes", "yes"));
        line(write(r, "text", null, "yes"));
        // Through a transformer into a tree
        DOMResult result = new DOMResult();
        TransformerFactory.newInstance().newTransformer().transform(new StreamSource(new StringReader("<a><b>1</b>2</a>")), result);
        show(result.getNode(), "");
    }

    // ----- XPath -----

    static void xpath() throws Exception {
        Document d = parse(BOOKS);
        XPath x = XPathFactory.newInstance().newXPath();
        String[] sets = {
            "//book", "/lib/book[2]/title", "//book[@year=1985]/@id", "//author[.='Ann']/..", "(//author)[last()]",
            "//book/author[1]", "//book[last()]", "//book[position() < 3][author='Bob']/title", "//title/text()",
            "//book[@id='b3']/preceding-sibling::*[1]", "//group/ancestor-or-self::*", "id('b1 b4')/title",
            "//para/node()", "//comment()", "//processing-instruction()", "//*[count(*)=3]", "//title|//author",
            "//book[not(author='Ann')]", "//*[local-name()='note']/@*", "/lib/*[self::group or self::para]", "/", "//nothing"
        };
        for (int i = 0; i < sets.length; i++) {
            NodeList l = (NodeList) x.evaluate(sets[i], d, XPathConstants.NODESET);
            StringBuffer b = new StringBuffer(sets[i] + ": " + l.getLength());
            for (int j = 0; j < l.getLength(); j++) b.append(" ").append(l.item(j).getNodeName());
            line(b.toString());
        }
        String[] values = {
            "sum(//book/@price)", "count(//book) * 2 - 1", "7 mod 3", "-7 mod 3", "1 div 3", "1 div 0", "0 div 0",
            "string(//book[2]/title)", "concat('a', 1, true())", "substring('12345', 2, 3)", "substring('12345', 1.5, 2.6)",
            "substring-before('a=b', '=')", "substring-after('a=b', '=')", "translate('bar', 'abc', 'AB')",
            "normalize-space('  a   b ')", "string-length('abc')", "contains('Amiga', 'mig')", "starts-with('Amiga', 'a')",
            "round(2.5)", "round(-2.5)", "floor(-1.5)", "ceiling(1.2)", "number('12.50')", "number('x')", "boolean('')",
            "not(//nothing)", "//book/@price > 1000", "//book/@year != 1985", "'10' = 10", "2 < 3 and 3 < 2", "name(//*[4])",
            "0.1 + 0.2", "100000 * 1000000", "string(0.00001)", "//book[@id='b3']/@year - 1"
        };
        for (int i = 0; i < values.length; i++) line(values[i] + " = " + quote(x.evaluate(values[i], d)));
        String[] bad = { "//book[", "foo(1)", "$v", "1 +", "a b", "'x", "//" };
        for (int i = 0; i < bad.length; i++)
            try {
                line(bad[i] + " = " + x.evaluate(bad[i], d));
            } catch (XPathExpressionException e) {
                line(bad[i] + " refused");
            }
    }

    // ----- XSLT -----

    static final String START = "<xsl:stylesheet version='1.0' xmlns:xsl='http://www.w3.org/1999/XSL/Transform'>";
    static final String[] SHEETS = {
        // A list, sorted, with a parameter
        "<xsl:output method='text' encoding='ISO-8859-1'/><xsl:param name='top' select=\"'?'\"/><xsl:template match='/'><xsl:value-of select='$top'/>:\n"
        + "<xsl:for-each select='//book'><xsl:sort select='@year' data-type='number'/><xsl:sort select='title' order='descending'/>"
        + "<xsl:number value='position()' format='1. '/><xsl:value-of select='title'/> (<xsl:value-of select='@year'/>)<xsl:if test='position() != last()'>, </xsl:if>"
        + "</xsl:for-each></xsl:template></xsl:stylesheet>",
        // A copy with changes
        "<xsl:output omit-xml-declaration='yes'/><xsl:strip-space elements='*'/><xsl:template match='@*|node()'><xsl:copy><xsl:apply-templates select='@*|node()'/></xsl:copy></xsl:template>"
        + "<xsl:template match='book/@price|book/@id|book/@zz'/><xsl:template match='comment()|para|processing-instruction()'/><xsl:template match='book[@year &lt; 1990]/title'><old><xsl:value-of select='.'/></old></xsl:template></xsl:stylesheet>",
        // Keys, named templates, variables, numbers
        "<xsl:output method='text'/><xsl:key name='y' match='book' use='@year'/><xsl:decimal-format name='de' decimal-separator=',' grouping-separator='.'/>"
        + "<xsl:template match='/'><xsl:for-each select=\"//book[generate-id() = generate-id(key('y', @year)[1])]\"><xsl:value-of select='@year'/>=<xsl:value-of select=\"count(key('y', @year))\"/>;</xsl:for-each>"
        + "<xsl:call-template name='fact'><xsl:with-param name='n' select='10'/></xsl:call-template>;<xsl:variable name='v'><xsl:for-each select='//author'><xsl:value-of select='.'/>|</xsl:for-each></xsl:variable>"
        + "<xsl:value-of select='string-length($v)'/>;<xsl:value-of select=\"format-number(1234567.891, '#.##0,00', 'de')\"/>;<xsl:value-of select=\"format-number(0.256, '0%')\"/>;<xsl:number value='1999' format='I'/>;<xsl:number value='28' format='a'/></xsl:template>"
        + "<xsl:template name='fact'><xsl:param name='n'/><xsl:param name='r' select='1'/><xsl:choose><xsl:when test='$n &lt; 2'><xsl:value-of select='$r'/></xsl:when><xsl:otherwise><xsl:call-template name='fact'><xsl:with-param name='n' select='$n - 1'/><xsl:with-param name='r' select='$r * $n'/></xsl:call-template></xsl:otherwise></xsl:choose></xsl:template></xsl:stylesheet>",
        // Modes, attributes, elements
        "<xsl:output omit-xml-declaration='yes'/><xsl:template match='lib'><out n='{@name}-{count(//book)}'><xsl:apply-templates select='//author' mode='a'/><xsl:element name='e{1 + 1}'><xsl:attribute name='x'>y&amp;z</xsl:attribute><xsl:comment>c</xsl:comment></xsl:element><xsl:copy-of select='//b'/></out></xsl:template>"
        + "<xsl:template match='author' mode='a'><a><xsl:number level='any'/></a></xsl:template><xsl:template match=\"author[.='Bob']\" mode='a'/></xsl:stylesheet>"
    };

    static void xslt() throws Exception {
        TransformerFactory f = TransformerFactory.newInstance();
        for (int i = 0; i < SHEETS.length; i++) {
            Templates sheet = f.newTemplates(new StreamSource(new StringReader(START + SHEETS[i])));
            for (int j = 0; j < 2; j++) {
                Transformer t = sheet.newTransformer();
                if (j == 1) t.setParameter("top", "B\u00fccher");
                StringWriter w = new StringWriter();
                t.transform(new StreamSource(new ByteArrayInputStream(bytes(BOOKS))), new StreamResult(w));
                if (i == 0 || j == 0) line(quote(w.toString()));
            }
        }
        String[] bad = { "<xsl:template match='/'><xsl:foo/></xsl:template>", "<xsl:template match='//'/>",
                         "<xsl:template match='/'><xsl:value-of select='$x'/></xsl:template>" };
        for (int i = 0; i < bad.length; i++)
            try {
                f.setErrorListener(new Quiet());
                Transformer t = f.newTransformer(new StreamSource(new StringReader(START + bad[i] + "</xsl:stylesheet>")));
                t.transform(new StreamSource(new StringReader("<a/>")), new StreamResult(new StringWriter()));
                line("bad " + i + " accepted");
            } catch (TransformerException e) {
                line("bad " + i + " refused");
            }
    }

    static class Quiet implements javax.xml.transform.ErrorListener {
        public void warning(TransformerException e) {
        }

        public void error(TransformerException e) {
        }

        public void fatalError(TransformerException e) {
        }
    }

    // ----- how long it takes -----

    static void time(String file) throws Exception {
        final int[] n = new int[2];
        long t = System.currentTimeMillis();
        javax.xml.parsers.SAXParser p = SAXParserFactory.newInstance().newSAXParser();
        long t1 = System.currentTimeMillis();
        line("parser made: " + (t1 - t) + " ms");
        p.parse(new java.io.File(file), new DefaultHandler() {
            public void startElement(String uri, String local, String name, Attributes atts) {
                n[0]++;
            }

            public void characters(char[] c, int off, int len) {
                n[1] += len;
            }
        });
        t = System.currentTimeMillis();
        line("SAX: " + n[0] + " elements, " + n[1] + " characters, " + (t - t1) + " ms");
        Document d = DocumentBuilderFactory.newInstance().newDocumentBuilder().parse(new java.io.File(file));
        t1 = System.currentTimeMillis();
        line("DOM: " + (t1 - t) + " ms");
        TransformerFactory.newInstance().newTransformer().transform(new DOMSource(d), new StreamResult(new StringWriter()));
        t = System.currentTimeMillis();
        line("written: " + (t - t1) + " ms");
        line("XPath: " + XPathFactory.newInstance().newXPath().evaluate("count(//*[@id])", d));
        t1 = System.currentTimeMillis();
        line("in " + (t1 - t) + " ms");
        xslt();
        line("XSLT: " + (System.currentTimeMillis() - t1) + " ms");
    }

    static boolean wanted(String[] args, String name) {
        for (int i = 0; i < args.length; i++) if (args[i].equals(name)) return true;
        return args.length == 0;
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 2 && args[0].equals("time")) {
            time(args[1]);
            return;
        }
        if (wanted(args, "sax")) sax();
        if (wanted(args, "dom")) dom();
        if (wanted(args, "xpath")) xpath();
        if (wanted(args, "xslt")) xslt();
        line("DONE");
    }
}

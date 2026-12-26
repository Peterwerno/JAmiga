/*
 * Umwandeln.java - turns an XML file into something else with a stylesheet
 * (XSLT), and finds things in it with XPath. It shows the packages in
 * extra.zip: javax.xml, org.w3c.dom and java.util.prefs.
 *
 * Java 1.4 source level (javax.xml.xpath came with Java 5).
 *
 *   java Umwandeln [<xml file> <stylesheet> [<output file>]]
 *   java Umwandeln suche <xml file> <XPath expression>
 *
 * Without a stylesheet it takes the files of the last call, which it keeps
 * in the preferences.
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

import java.io.File;
import java.util.prefs.Preferences;
import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerException;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.stream.StreamResult;
import javax.xml.transform.stream.StreamSource;
import javax.xml.xpath.XPath;
import javax.xml.xpath.XPathConstants;
import javax.xml.xpath.XPathFactory;
import org.w3c.dom.Document;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import org.xml.sax.SAXParseException;

public class Umwandeln {
    /** The text of the nodes that the expression finds, or its value */
    static void suche(String file, String expression) throws Exception {
        DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
        Document doc = factory.newDocumentBuilder().parse(new File(file));
        XPath xpath = XPathFactory.newInstance().newXPath();
        NodeList found;
        try {
            found = (NodeList) xpath.evaluate(expression, doc, XPathConstants.NODESET);
        } catch (javax.xml.xpath.XPathExpressionException e) {
            // A number or a text, such as count(//buch)
            System.out.println(xpath.evaluate(expression, doc));
            return;
        }
        for (int i = 0; i < found.getLength(); i++) {
            Node n = found.item(i);
            System.out.println(n.getNodeName() + ": " + xpath.evaluate("normalize-space(.)", n));
        }
        System.out.println(found.getLength() + " gefunden");
    }

    static void umwandeln(String xml, String xsl, String out) throws Exception {
        Transformer t = TransformerFactory.newInstance().newTransformer(new StreamSource(new File(xsl)));
        StreamResult result = out == null ? new StreamResult(System.out) : new StreamResult(new File(out));
        t.transform(new StreamSource(new File(xml)), result);
        System.out.flush();
        if (out != null) System.out.println(out + " geschrieben");
    }

    public static void main(String[] args) {
        try {
            if (args.length == 3 && args[0].equals("suche")) {
                suche(args[1], args[2]);
                return;
            }
            Preferences last = Preferences.userRoot().node("Umwandeln");
            if (args.length == 0 && last.get("xml", null) != null) {
                umwandeln(last.get("xml", null), last.get("xsl", null), null);
                return;
            }
            if (args.length < 2 || args.length > 3) {
                System.out.println("Aufruf: java Umwandeln <XML-Datei> <Stylesheet> [<Ausgabedatei>]");
                System.out.println("        java Umwandeln suche <XML-Datei> <XPath-Ausdruck>");
                return;
            }
            umwandeln(args[0], args[1], args.length > 2 ? args[2] : null);
            last.put("xml", new File(args[0]).getAbsolutePath());
            last.put("xsl", new File(args[1]).getAbsolutePath());
            last.flush();
        } catch (SAXParseException e) {
            System.out.println("Zeile " + e.getLineNumber() + ", Spalte " + e.getColumnNumber() + ": " + e.getMessage());
        } catch (TransformerException e) {
            System.out.println(e.getMessageAndLocation());
        } catch (Exception e) {
            System.out.println(e);
        }
    }
}

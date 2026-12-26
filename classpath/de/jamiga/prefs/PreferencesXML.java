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

package de.jamiga.prefs;

import java.io.BufferedWriter;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.io.StringReader;
import java.io.Writer;
import java.util.ArrayList;
import java.util.prefs.BackingStoreException;
import java.util.prefs.InvalidPreferencesFormatException;
import java.util.prefs.Preferences;

import javax.xml.parsers.ParserConfigurationException;
import javax.xml.parsers.SAXParserFactory;

import org.xml.sax.Attributes;
import org.xml.sax.InputSource;
import org.xml.sax.SAXException;
import org.xml.sax.SAXParseException;
import org.xml.sax.helpers.DefaultHandler;

/**
 * Preferences.exportNode(), exportSubtree() and importPreferences(). The
 * versions of GNU Classpath neither wrote nor read entities like &amp;lt;.
 */
public final class PreferencesXML extends DefaultHandler
{
  private static final String DTD = "http://java.sun.com/dtd/preferences.dtd";

  private PreferencesXML()
  {
  }

  // ----- export -----

  public static void write(Preferences node, OutputStream os, boolean subtree)
    throws IOException, BackingStoreException
  {
    node.keys();	// throws the exception for a removed node
    Writer out = new BufferedWriter(new OutputStreamWriter(os, "UTF-8"));
    out.write("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE preferences SYSTEM \"" + DTD
              + "\">\n<preferences EXTERNAL_XML_VERSION=\"1.0\">\n  <root type=\""
              + (node.isUserNode() ? "user" : "system") + "\">\n");
    ArrayList way = new ArrayList();
    for (Preferences n = node; n.parent() != null; n = n.parent())
      way.add(0, n);
    String indent = "    ";
    if (way.isEmpty())
      writeNode(node, out, subtree, indent);
    else
      out.write("    <map/>\n");
    for (int i = 0; i < way.size(); i++)
      {
        Preferences n = (Preferences) way.get(i);
        out.write(indent + "<node name=\"" + escape(n.name()) + "\">\n");
        indent += "  ";
        if (n != node)
          out.write(indent + "<map/>\n");
        else
          writeNode(n, out, subtree, indent);
      }
    for (int i = 0; i < way.size(); i++)
      {
        indent = indent.substring(2);
        out.write(indent + "</node>\n");
      }
    out.write("  </root>\n</preferences>\n");
    out.flush();
  }

  private static void writeNode(Preferences node, Writer out, boolean subtree, String indent)
    throws IOException, BackingStoreException
  {
    String[] keys = node.keys();
    if (keys.length == 0)
      out.write(indent + "<map/>\n");
    else
      {
        out.write(indent + "<map>\n");
        for (int i = 0; i < keys.length; i++)
          {
            String value = node.get(keys[i], null);
            if (value != null)
              out.write(indent + "  <entry key=\"" + escape(keys[i]) + "\" value=\"" + escape(value) + "\"/>\n");
          }
        out.write(indent + "</map>\n");
      }
    if (!subtree)
      return;
    String[] children = node.childrenNames();
    for (int i = 0; i < children.length; i++)
      {
        out.write(indent + "<node name=\"" + escape(children[i]) + "\">\n");
        writeNode(node.node(children[i]), out, true, indent + "  ");
        out.write(indent + "</node>\n");
      }
  }

  private static String escape(String s)
  {
    StringBuffer b = new StringBuffer(s.length() + 8);
    for (int i = 0; i < s.length(); i++)
      {
        char c = s.charAt(i);
        if (c == '<')
          b.append("&lt;");
        else if (c == '>')
          b.append("&gt;");
        else if (c == '&')
          b.append("&amp;");
        else if (c == '"')
          b.append("&quot;");
        else if (c < ' ')
          b.append("&#").append((int) c).append(';');
        else
          b.append(c);
      }
    return b.toString();
  }

  // ----- import -----

  private boolean seen;
  private Preferences node;

  public static void read(InputStream in) throws IOException, InvalidPreferencesFormatException
  {
    try
      {
        SAXParserFactory.newInstance().newSAXParser().parse(new InputSource(in), new PreferencesXML());
      }
    catch (SAXException e)
      {
        throw new InvalidPreferencesFormatException(e);
      }
    catch (ParserConfigurationException e)
      {
        throw new InvalidPreferencesFormatException(e);
      }
  }

  /** Nobody needs the DTD, and it is not on the disk */
  public InputSource resolveEntity(String publicId, String systemId)
  {
    return new InputSource(new StringReader(""));
  }

  public void fatalError(SAXParseException e) throws SAXException
  {
    throw e;
  }

  private static String attribute(Attributes atts, String name, String element) throws SAXException
  {
    String value = atts.getValue(name);
    if (value == null)
      throw new SAXException("<" + element + "> without " + name);
    return value;
  }

  public void startElement(String uri, String localName, String name, Attributes atts) throws SAXException
  {
    if (!seen)
      {
        if (!name.equals("preferences"))
          throw new SAXException("not a file of preferences: <" + name + ">");
        String version = atts.getValue("EXTERNAL_XML_VERSION");
        if (version != null && version.compareTo("1.0") > 0)
          throw new SAXException("version " + version + " of preferences is not known");
        seen = true;
      }
    else if (name.equals("root"))
      node = attribute(atts, "type", name).equals("user") ? Preferences.userRoot() : Preferences.systemRoot();
    else if (node != null && name.equals("node"))
      node = node.node(attribute(atts, "name", name));
    else if (node != null && name.equals("entry"))
      node.put(attribute(atts, "key", name), attribute(atts, "value", name));
    else if (!name.equals("map") || node == null)
      throw new SAXException("unexpected <" + name + ">");
  }

  public void endElement(String uri, String localName, String name)
  {
    if (name.equals("node"))
      node = node.parent();
  }
}

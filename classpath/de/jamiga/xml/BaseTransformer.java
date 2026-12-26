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

import java.util.Hashtable;
import java.util.Properties;

import javax.xml.transform.ErrorListener;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Transformer;
import javax.xml.transform.URIResolver;

/** What the transformers with and without a stylesheet have in common */
public abstract class BaseTransformer extends Transformer
{
  /** Those of the stylesheet, which the program can change */
  protected final Properties initial;
  protected Properties properties;
  protected final Hashtable parameters = new Hashtable();
  protected URIResolver resolver;
  protected ErrorListener listener;

  protected BaseTransformer(Properties initial, URIResolver resolver, ErrorListener listener)
  {
    this.initial = initial;
    properties = (Properties) initial.clone();
    this.resolver = resolver;
    this.listener = listener;
  }

  public void setParameter(String name, Object value)
  {
    parameters.put(name, value);
  }

  public Object getParameter(String name)
  {
    return parameters.get(name);
  }

  public void clearParameters()
  {
    parameters.clear();
  }

  public void setURIResolver(URIResolver resolver)
  {
    this.resolver = resolver;
  }

  public URIResolver getURIResolver()
  {
    return resolver;
  }

  public void setOutputProperties(Properties p) throws IllegalArgumentException
  {
    properties = (Properties) initial.clone();
    if (p != null)
      {
        java.util.Enumeration e = p.propertyNames();
        while (e.hasMoreElements())
          {
            String name = (String) e.nextElement();
            setOutputProperty(name, p.getProperty(name));
          }
      }
  }

  public Properties getOutputProperties()
  {
    Properties defaults = new Properties();
    String[] names = { OutputKeys.METHOD, OutputKeys.VERSION, OutputKeys.ENCODING, OutputKeys.INDENT,
                       OutputKeys.OMIT_XML_DECLARATION, OutputKeys.STANDALONE, OutputKeys.MEDIA_TYPE };
    for (int i = 0; i < names.length; i++)
      defaults.setProperty(names[i], defaultOf(names[i]));
    Properties p = new Properties(defaults);
    p.putAll(properties);
    return p;
  }

  private static String defaultOf(String name)
  {
    if (name.equals(OutputKeys.METHOD))
      return "xml";
    if (name.equals(OutputKeys.VERSION))
      return "1.0";
    if (name.equals(OutputKeys.ENCODING))
      return "UTF-8";
    if (name.equals(OutputKeys.INDENT) || name.equals(OutputKeys.OMIT_XML_DECLARATION)
        || name.equals(OutputKeys.STANDALONE))
      return "no";
    if (name.equals(OutputKeys.MEDIA_TYPE))
      return "text/xml";
    return null;
  }

  /** Throws the exception for names that are none of the standard and have no namespace */
  public static void check(String name) throws IllegalArgumentException
  {
    if (name.startsWith("{") || defaultOf(name) != null || name.equals(OutputKeys.DOCTYPE_PUBLIC)
        || name.equals(OutputKeys.DOCTYPE_SYSTEM) || name.equals(OutputKeys.CDATA_SECTION_ELEMENTS))
      return;
    throw new IllegalArgumentException("unknown output property: " + name);
  }

  public void setOutputProperty(String name, String value) throws IllegalArgumentException
  {
    check(name);
    if (value == null)
      properties.remove(name);
    else
      properties.setProperty(name, value);
  }

  public String getOutputProperty(String name) throws IllegalArgumentException
  {
    check(name);
    String value = properties.getProperty(name);
    return value != null ? value : defaultOf(name);
  }

  public void setErrorListener(ErrorListener listener) throws IllegalArgumentException
  {
    if (listener == null)
      throw new IllegalArgumentException("no ErrorListener");
    this.listener = listener;
  }

  public ErrorListener getErrorListener()
  {
    return listener;
  }
}

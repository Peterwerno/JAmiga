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

package gnu.java.beans.encoder;

import java.io.BufferedWriter;
import java.io.IOException;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.io.UnsupportedEncodingException;

/**
 * Writes the XML of java.beans.XMLEncoder. JAmiga's own: the one of GNU
 * Classpath needs javax.xml.stream, which is not in Java 1.4.
 */
public class PlainWriter implements Writer
{
  private java.io.Writer out;
  private int indent;
  /** Name of the open element, for each level; null for an empty one */
  private String[] names = new String[16];
  private int depth;
  private String single;

  public PlainWriter(OutputStream os)
  {
    try
      {
        out = new BufferedWriter(new OutputStreamWriter(os, "UTF-8"));
      }
    catch (UnsupportedEncodingException e)
      {
        throw new InternalError(e.toString());
      }
  }

  private void put(String s)
  {
    try
      {
        if (out != null)
          out.write(s);
      }
    catch (IOException e)
      {
        // XMLEncoder has no way to tell it
      }
  }

  private void putText(String s)
  {
    StringBuffer b = new StringBuffer(s.length() + 16);
    for (int i = 0; i < s.length(); i++)
      {
        char c = s.charAt(i);
        switch (c)
          {
          case '<':
            b.append("&lt;");
            break;
          case '>':
            b.append("&gt;");
            break;
          case '&':
            b.append("&amp;");
            break;
          case '"':
            b.append("&quot;");
            break;
          case '\r':
            b.append("&#13;");
            break;
          default:
            b.append(c);
          }
      }
    put(b.toString());
  }

  private void putIndent()
  {
    for (int i = 0; i < indent; i++)
      put(" ");
  }

  public void flush()
  {
    try
      {
        if (out != null)
          out.flush();
      }
    catch (IOException e)
      {
      }
  }

  public void close()
  {
    try
      {
        if (out != null)
          out.close();
      }
    catch (IOException e)
      {
      }
    out = null;
  }

  public void writePreamble()
  {
    put("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
  }

  public void writeEnd(boolean wasEmpty)
  {
    indent -= 2;
    String name = names[--depth];
    if (wasEmpty)
      return;
    putIndent();
    put("</" + name + ">\n");
  }

  public void writeEndNoChildren()
  {
    put("</" + single + ">\n");
  }

  public void write(String tagName, boolean empty)
  {
    write(tagName, null, null, null, empty);
  }

  public void write(String tagName, String value)
  {
    write(tagName, value, null, null, value == null);
  }

  public void writeNoChildren(String tagName, String value)
  {
    putIndent();
    put("<" + tagName + ">");
    putText(value);
    single = tagName;
  }

  public void write(String tagName, String attributeName, String attributeValue, boolean empty)
  {
    write(tagName, null, new String[] { attributeName }, new String[] { attributeValue }, empty);
  }

  public void write(String tagName, String[] attributeNames, String[] attributeValues, boolean empty)
  {
    write(tagName, null, attributeNames, attributeValues, empty);
  }

  public void write(String tagName, String value, String[] attributeNames, String[] attributeValues, boolean empty)
  {
    putIndent();
    put("<" + tagName);
    if (attributeNames != null)
      for (int i = 0; i < attributeNames.length; i++)
        {
          put(" " + attributeNames[i] + "=\"");
          putText(attributeValues[i]);
          put("\"");
        }
    put(empty ? "/>\n" : ">\n");
    if (depth == names.length)
      {
        String[] n = new String[2 * depth];
        System.arraycopy(names, 0, n, 0, depth);
        names = n;
      }
    names[depth++] = tagName;
    indent += 2;
    if (value != null)
      {
        putIndent();
        putText(value);
        put("\n");
      }
  }
}

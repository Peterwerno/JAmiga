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

import java.util.Properties;

import javax.xml.transform.ErrorListener;
import javax.xml.transform.Result;
import javax.xml.transform.Source;
import javax.xml.transform.TransformerException;
import javax.xml.transform.URIResolver;

/**
 * The transformer without a stylesheet, with which programs write a tree to
 * a file. The source goes straight to the result.
 */
public final class IdentityTransformer extends BaseTransformer
{
  public IdentityTransformer(URIResolver resolver, ErrorListener listener)
  {
    super(new Properties(), resolver, listener);
  }

  public void transform(Source source, Result result) throws TransformerException
  {
    Transform.Output output = new Transform.Output(result, properties);
    try
      {
        Transform.send(source, output.content, output.lexical, null, null, listener);
      }
    catch (TransformerException e)
      {
        output.abandon();
        throw e;
      }
    output.close();
  }
}

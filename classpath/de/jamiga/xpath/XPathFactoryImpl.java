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

import javax.xml.XMLConstants;
import javax.xml.xpath.XPath;
import javax.xml.xpath.XPathFactory;
import javax.xml.xpath.XPathFactoryConfigurationException;
import javax.xml.xpath.XPathFunctionResolver;
import javax.xml.xpath.XPathVariableResolver;

public final class XPathFactoryImpl extends XPathFactory
{
  private XPathVariableResolver variables;
  private XPathFunctionResolver functions;
  private boolean secure;

  public boolean isObjectModelSupported(String model)
  {
    return DEFAULT_OBJECT_MODEL_URI.equals(model);
  }

  public void setFeature(String name, boolean value) throws XPathFactoryConfigurationException
  {
    getFeature(name);
    secure = value;
  }

  public boolean getFeature(String name) throws XPathFactoryConfigurationException
  {
    if (!XMLConstants.FEATURE_SECURE_PROCESSING.equals(name))
      throw new XPathFactoryConfigurationException(name);
    return secure;
  }

  public void setXPathVariableResolver(XPathVariableResolver resolver)
  {
    variables = resolver;
  }

  public void setXPathFunctionResolver(XPathFunctionResolver resolver)
  {
    functions = resolver;
  }

  public XPath newXPath()
  {
    return new XPathImpl(variables, functions);
  }
}

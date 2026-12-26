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

import javax.xml.xpath.XPathExpressionException;

/** What an expression refers to: known when it is compiled */
public interface Names
{
  /** The URI of a prefix, or null */
  String uri(String prefix);

  /** @return null if there is none */
  Expr variable(String uri, String local) throws XPathExpressionException;

  /**
   * A function that is not one of XPath.
   * @return null if there is none
   */
  Expr function(String uri, String local, Expr[] args) throws XPathExpressionException;
}

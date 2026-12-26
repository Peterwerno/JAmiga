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

import javax.xml.transform.TransformerException;

import org.xml.sax.SAXException;

import de.jamiga.xpath.Expr;

/** What xsl:variable, xsl:param and xsl:with-param contain */
final class Value
{
  final Expr select;
  final Instr body;

  Value(Expr select, Instr body)
  {
    this.select = select;
    this.body = body;
  }

  Object get(Run r) throws TransformerException, SAXException
  {
    return select != null ? select.eval(r) : body == null ? "" : (Object) r.fragment(body);
  }
}

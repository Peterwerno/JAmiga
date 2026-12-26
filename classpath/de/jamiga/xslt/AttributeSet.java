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

/** The xsl:attribute-set elements of a name */
final class AttributeSet
{
  final String name;
  /** Each of them: the sets it uses, its instructions; the most important one last */
  private AttributeSet[][] uses = new AttributeSet[0][];
  private Instr[] bodies = new Instr[0];
  int slots;
  private boolean checking;
  private boolean defined;

  AttributeSet(String name)
  {
    this.name = name;
  }

  void add(AttributeSet[] use, Instr body)
  {
    int n = bodies.length;
    AttributeSet[][] u = new AttributeSet[n + 1][];
    Instr[] b = new Instr[n + 1];
    System.arraycopy(uses, 0, u, 0, n);
    System.arraycopy(bodies, 0, b, 0, n);
    u[n] = use;
    b[n] = body;
    uses = u;
    bodies = b;
    defined = true;
  }

  /** @return what is wrong, or null */
  String check()
  {
    if (!defined)
      return "unknown attribute set " + name;
    if (checking)
      return "attribute set " + name + " uses itself";
    checking = true;
    String s = null;
    for (int i = 0; s == null && i < uses.length; i++)
      for (int j = 0; s == null && uses[i] != null && j < uses[i].length; j++)
        s = uses[i][j].check();
    checking = false;
    return s;
  }

  static void run(AttributeSet[] sets, Run r) throws TransformerException, SAXException
  {
    Object[] variables = r.variables;
    for (int i = 0; i < sets.length; i++)
      for (int j = 0; j < sets[i].bodies.length; j++)
        {
          if (sets[i].uses[j] != null)
            run(sets[i].uses[j], r);
          r.variables = new Object[sets[i].slots];
          if (sets[i].bodies[j] != null)
            r.run(sets[i].bodies[j]);
          r.variables = variables;
        }
  }
}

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

import java.util.ArrayList;
import java.util.HashMap;
import java.util.Properties;

import javax.xml.transform.ErrorListener;
import javax.xml.transform.Templates;
import javax.xml.transform.Transformer;
import javax.xml.transform.URIResolver;

import de.jamiga.xml.Transform;
import de.jamiga.xpath.Expr;

/** A stylesheet, ready to use by several transformers at a time */
final class Compiled implements Templates, Transform.Spaces
{
  /** Name of a mode, or "", to its rules */
  final HashMap modes = new HashMap();
  final HashMap keys = new HashMap();
  /** Name to Numbers */
  final HashMap formats = new HashMap();
  final Properties output = new Properties();
  /** node(), the default of xsl:apply-templates */
  Expr children;
  /** How many global variables there are */
  int globals;
  /** All global variables: they are computed before the first template */
  Global[] all;
  /** How many xsl:number remember their last result */
  int numbers;

  private final URIResolver resolver;
  private final ErrorListener listener;

  // xsl:strip-space and xsl:preserve-space
  private final ArrayList spaces = new ArrayList();

  private static final class Space
  {
    boolean strip;
    /** null for any */
    String uri;
    String local;
    int precedence;

    int rank()
    {
      return local != null ? 2 : uri != null ? 1 : 0;
    }
  }

  Compiled(URIResolver resolver, ErrorListener listener)
  {
    this.resolver = resolver;
    this.listener = listener;
  }

  Mode mode(String name)
  {
    if (name == null)
      name = "";
    Mode m = (Mode) modes.get(name);
    if (m == null)
      {
        m = new Mode(name);
        modes.put(name, m);
      }
    return m;
  }

  void space(boolean strip, String uri, String local, int precedence)
  {
    Space s = new Space();
    s.strip = strip;
    s.uri = uri;
    s.local = local;
    s.precedence = precedence;
    spaces.add(s);
  }

  /** null if nothing is stripped */
  Transform.Spaces spaces()
  {
    for (int i = 0; i < spaces.size(); i++)
      if (((Space) spaces.get(i)).strip)
        return this;
    return null;
  }

  public boolean strip(String uri, String local)
  {
    Space best = null;
    for (int i = 0; i < spaces.size(); i++)
      {
        Space s = (Space) spaces.get(i);
        if ((s.uri == null || s.uri.equals(uri)) && (s.local == null || s.local.equals(local))
            && (best == null || s.precedence > best.precedence
                || s.precedence == best.precedence && s.rank() >= best.rank()))
          best = s;
      }
    return best != null && best.strip;
  }

  public Transformer newTransformer()
  {
    return new TransformerImpl(this, resolver, listener);
  }

  public Properties getOutputProperties()
  {
    return newTransformer().getOutputProperties();
  }
}

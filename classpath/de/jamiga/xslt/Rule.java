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

import de.jamiga.xpath.Pattern;

/** One of the patterns of a template */
final class Rule
{
  final Pattern pattern;
  final Template template;
  final double priority;
  /** Of two that are equal, the last one holds */
  final int position;

  Rule(Pattern pattern, Template template, double priority, int position)
  {
    this.pattern = pattern;
    this.template = template;
    this.priority = priority;
    this.position = position;
  }

  boolean isBefore(Rule other)
  {
    if (template.precedence != other.template.precedence)
      return template.precedence > other.template.precedence;
    if (priority != other.priority)
      return priority > other.priority;
    return position > other.position;
  }
}

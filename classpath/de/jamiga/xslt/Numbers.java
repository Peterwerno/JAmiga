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

import de.jamiga.xpath.Expr;

/** An xsl:decimal-format with format-number(), and the numbers of xsl:number */
final class Numbers
{
  char decimal = '.';
  char grouping = ',';
  char minus = '-';
  char percent = '%';
  char perMille = '\u2030';
  char zero = '0';
  char digit = '#';
  char separator = ';';
  String infinity = "Infinity";
  String nan = "NaN";

  String format(double d, String pattern)
  {
    if (Double.isNaN(d))
      return nan;
    boolean negative = d < 0 || d == 0 && 1 / d < 0;
    int cut = pattern.indexOf(separator);
    String part = cut < 0 ? pattern : pattern.substring(0, cut);
    int start = first(part), end = last(part);
    String prefix = part.substring(0, start), suffix = part.substring(end);
    String digits = part.substring(start, end);
    if (negative)
      {
        if (cut >= 0)
          {
            // Only prefix and suffix are taken of the second one
            part = pattern.substring(cut + 1);
            prefix = part.substring(0, first(part));
            suffix = part.substring(last(part));
          }
        else
          prefix = minus + prefix;
        d = -d;
      }
    if (Double.isInfinite(d))
      return prefix + infinity + suffix;
    int shift = 0;
    if (prefix.indexOf(percent) >= 0 || suffix.indexOf(percent) >= 0)
      shift = 2;
    else if (prefix.indexOf(perMille) >= 0 || suffix.indexOf(perMille) >= 0)
      shift = 3;
    int point = digits.indexOf(decimal);
    String whole = point < 0 ? digits : digits.substring(0, point);
    String fraction = point < 0 ? "" : digits.substring(point + 1);
    int least = count(whole, zero), leastFraction = count(fraction, zero);
    int mostFraction = leastFraction + count(fraction, digit);
    if (least == 0 && leastFraction == 0 && point >= 0)
      {
        // "#.##" is the same as "0.##"
        if (point > 0)
          least = 1;
        else
          leastFraction = Math.min(1, mostFraction);
      }
    int group = whole.lastIndexOf(grouping);
    group = group < 0 ? 0 : whole.length() - group - 1;
    return prefix + digits(d, shift, least, leastFraction, mostFraction, group, point == digits.length() - 1 && point >= 0)
      + suffix;
  }

  private boolean isPart(char c)
  {
    return c == zero || c == digit || c == decimal || c == grouping;
  }

  private int first(String s)
  {
    int i = 0;
    while (i < s.length() && !isPart(s.charAt(i)))
      i++;
    return i;
  }

  private int last(String s)
  {
    int i = first(s);
    while (i < s.length() && isPart(s.charAt(i)))
      i++;
    return i;
  }

  private static int count(String s, char c)
  {
    int n = 0;
    for (int i = 0; i < s.length(); i++)
      if (s.charAt(i) == c)
        n++;
    return n;
  }

  private String digits(double d, int shift, int least, int leastFraction, int mostFraction, int group, boolean point)
  {
    // All digits, and how many of them are before the point
    String s = Expr.toString(d);
    int before = s.indexOf('.');
    if (before < 0)
      before = s.length();
    else
      s = s.substring(0, before) + s.substring(before + 1);
    before += shift;
    int skip = 0;
    while (skip < s.length() && s.charAt(skip) == '0')
      skip++;
    s = s.substring(skip);
    before -= skip;
    if (s.length() == 0)
      before = 0;
    // Round to the even one if it is in the middle
    int keep = before + mostFraction;
    if (keep < 0)
      s = "";
    else if (keep < s.length())
      {
        char next = s.charAt(keep);
        boolean up = next > '5' || next == '5'
          && (keep + 1 < s.length() || keep > 0 && ((s.charAt(keep - 1) - '0') & 1) != 0);
        char[] c = s.substring(0, keep).toCharArray();
        int i = keep - 1;
        if (up)
          {
            while (i >= 0 && c[i] == '9')
              c[i--] = '0';
            if (i >= 0)
              c[i]++;
          }
        s = new String(c);
        if (up && i < 0)
          {
            s = "1" + s;
            before++;
          }
      }
    StringBuffer b = new StringBuffer();
    for (int i = Math.max(before, least); i > 0; i--)
      {
        b.append(at(s, before - i));
        if (group > 0 && i > 1 && (i - 1) % group == 0)
          b.append(grouping);
      }
    // Digits behind the point, without zeros that are not wanted
    int fractions = Math.max(leastFraction, Math.min(mostFraction, s.length() - before));
    while (fractions > leastFraction && at(s, before + fractions - 1) == zero)
      fractions--;
    if (b.length() == 0 && fractions == 0)
      b.append(zero);
    if (fractions > 0 || point)
      b.append(decimal);
    for (int i = 0; i < fractions; i++)
      b.append(at(s, before + i));
    return b.toString();
  }

  private char at(String s, int i)
  {
    return i < 0 || i >= s.length() ? zero : (char) (s.charAt(i) - '0' + zero);
  }

  // ----- xsl:number -----

  private static boolean isToken(char c)
  {
    return Character.isLetterOrDigit(c);
  }

  static String number(int[] numbers, String format, String separator, int size)
  {
    StringBuffer b = new StringBuffer();
    int n = format.length(), at = 0;
    while (at < n && !isToken(format.charAt(at)))
      at++;
    b.append(format.substring(0, at));
    // The last token and separator are used again if there are not enough
    String token = "1", between = ".";
    for (int i = 0; i < numbers.length; i++)
      {
        if (at < n)
          {
            int end = at;
            while (end < n && isToken(format.charAt(end)))
              end++;
            token = format.substring(at, end);
            at = end;
          }
        if (i > 0)
          b.append(between);
        number(numbers[i], token, separator, size, b);
        int end = at;
        while (end < n && !isToken(format.charAt(end)))
          end++;
        if (end < n)
          {
            between = format.substring(at, end);
            at = end;
          }
        else if (i < numbers.length - 1 && at < n)
          at = n;	// what is behind the last one comes at the end
      }
    int end = n;
    while (end > 0 && !isToken(format.charAt(end - 1)))
      end--;
    if (end > 0)
      b.append(format.substring(end));
    return b.toString();
  }

  private static void number(int value, String token, String separator, int size, StringBuffer to)
  {
    char c = token.charAt(token.length() - 1);
    if (token.length() == 1 && value > 0)
      {
        if (c == 'a' || c == 'A')
          {
            String s = "";
            for (int v = value; v > 0; v = (v - 1) / 26)
              s = (char) (c + (v - 1) % 26) + s;
            to.append(s);
            return;
          }
        if ((c == 'i' || c == 'I') && value < 4000)
          {
            String s = roman(value);
            to.append(c == 'i' ? s.toLowerCase(java.util.Locale.ENGLISH) : s);
            return;
          }
      }
    char zero = Character.isDigit(c) ? (char) (c - Character.digit(c, 10)) : '0';
    String s = Integer.toString(value);
    StringBuffer b = new StringBuffer(s);
    if (Character.isDigit(c))
      while (b.length() < token.length())
        b.insert(0, '0');
    if (zero != '0')
      for (int i = 0; i < b.length(); i++)
        if (b.charAt(i) != '-')
          b.setCharAt(i, (char) (b.charAt(i) - '0' + zero));
    if (size > 0 && separator.length() > 0)
      for (int i = b.length() - size; i > (value < 0 ? 1 : 0); i -= size)
        b.insert(i, separator);
    to.append(b.toString());
  }

  private static String roman(int value)
  {
    int[] values = { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1 };
    String[] signs = { "M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I" };
    StringBuffer b = new StringBuffer();
    for (int i = 0; i < values.length; i++)
      for (; value >= values[i]; value -= values[i])
        b.append(signs[i]);
    return b.toString();
  }
}

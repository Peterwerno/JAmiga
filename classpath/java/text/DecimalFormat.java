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

package java.text;

import java.io.IOException;
import java.io.ObjectInputStream;
import java.math.BigDecimal;
import java.math.BigInteger;
import java.util.Currency;

/**
 * Numbers with a pattern such as "#,##0.00". That of GNU Classpath 0.12 left
 * out the 0 of "#", took 5 for 5% where it is 500%, knew the dollar only and
 * rounded 0.5 to 1; the JDK rounds a half to the even digit.
 */
public class DecimalFormat extends NumberFormat
{
  private static final long serialVersionUID = 864413376551465018L;

  // These names are fixed by the serialization spec.
  private DecimalFormatSymbols symbols;
  private String positivePrefix = "";
  private String positiveSuffix = "";
  private String negativePrefix = "-";
  private String negativeSuffix = "";
  /** The same as in the pattern: with quotes, % and the currency sign. Null if set by the program */
  private String posPrefixPattern;
  private String posSuffixPattern;
  private String negPrefixPattern;
  private String negSuffixPattern;
  private int multiplier = 1;
  private byte groupingSize = 3;
  private boolean decimalSeparatorAlwaysShown;
  private boolean useExponentialNotation;
  private byte minExponentDigits;
  private int serialVersionOnStream = 2;

  /** The limits of Java 1.4 for a double */
  private static final int MAX_INTEGER = 309;
  private static final int MAX_FRACTION = 340;

  public DecimalFormat()
  {
    this("#,##0.###");
  }

  public DecimalFormat(String pattern)
  {
    this(pattern, new DecimalFormatSymbols());
  }

  public DecimalFormat(String pattern, DecimalFormatSymbols symbols)
  {
    this.symbols = (DecimalFormatSymbols) symbols.clone();
    apply(pattern, false);
  }

  /* ----- the pattern ----- */

  public void applyPattern(String pattern)
  {
    apply(pattern, false);
  }

  public void applyLocalizedPattern(String pattern)
  {
    apply(pattern, true);
  }

  private void apply(String pattern, boolean localized)
  {
    char zero = '0', group = ',', decimal = '.', percent = '%', perMill = '\u2030';
    char digit = '#', separator = ';', exponent = 'E', minus = '-';
    if (localized)
      {
        zero = symbols.getZeroDigit();
        group = symbols.getGroupingSeparator();
        decimal = symbols.getDecimalSeparator();
        percent = symbols.getPercent();
        perMill = symbols.getPerMill();
        digit = symbols.getDigit();
        separator = symbols.getPatternSeparator();
        exponent = symbols.getExponential();
        minus = symbols.getMinusSign();
      }
    int length = pattern.length(), index = 0;
    String[] fix = new String[4];
    int left = 0, zeros = 0, right = 0, point = -1, grouping = -1, times = 1, exponents = -1;
    for (int part = 0; part < 2 && (part == 0 || index < length); part++)
      {
        StringBuffer affix = new StringBuffer();
        boolean inNumber = false, afterNumber = false, quoted = false, end = false;
        while (index < length && ! end)
          {
            char c = pattern.charAt(index);
            if (quoted)
              {
                index++;
                if (c != '\'')
                  affix.append(c);
                else if (index < length && pattern.charAt(index) == '\'')
                  {
                    index++;
                    affix.append("''");
                  }
                else
                  {
                    quoted = false;
                    affix.append(c);
                  }
                continue;
              }
            boolean special = c == digit || c == zero || c == group || c == decimal;
            if (special && ! afterNumber)
              {
                if (! inNumber)
                  {
                    inNumber = true;
                    fix[part * 2] = affix.toString();
                    affix.setLength(0);
                  }
                // The digits of the negative pattern do not count
                if (part == 0)
                  {
                    if (c == digit)
                      {
                        if (zeros > 0)
                          right++;
                        else
                          left++;
                        if (grouping >= 0 && point < 0)
                          grouping++;
                      }
                    else if (c == zero)
                      {
                        if (right > 0)
                          throw new IllegalArgumentException("Unexpected '0' in pattern \"" + pattern + '"');
                        zeros++;
                        if (grouping >= 0 && point < 0)
                          grouping++;
                      }
                    else if (c == group)
                      grouping = 0;
                    else
                      {
                        if (point >= 0)
                          throw new IllegalArgumentException("Multiple decimal separators in pattern \"" + pattern + '"');
                        point = left + zeros + right;
                      }
                  }
                index++;
                continue;
              }
            if (inNumber && ! afterNumber)
              {
                afterNumber = true;
                if (c == exponent)
                  {
                    int first = ++index;
                    while (index < length && pattern.charAt(index) == zero)
                      index++;
                    if (index == first || left + zeros < 1)
                      throw new IllegalArgumentException("Malformed exponential pattern \"" + pattern + '"');
                    if (part == 0)
                      exponents = index - first;
                    continue;
                  }
              }
            index++;
            if (special)
              throw new IllegalArgumentException("Unquoted special character '" + c + "' in pattern \"" + pattern + '"');
            if (c == '\'')
              {
                if (index < length && pattern.charAt(index) == '\'')
                  {
                    index++;
                    affix.append("''");
                  }
                else
                  {
                    quoted = true;
                    affix.append(c);
                  }
              }
            else if (c == separator)
              {
                if (part == 1)
                  throw new IllegalArgumentException("Unquoted special character '" + c + "' in pattern \"" + pattern + '"');
                end = true;
              }
            else if (c == percent || c == perMill)
              {
                if (part == 0)
                  {
                    if (times != 1)
                      throw new IllegalArgumentException("Too many percent/per mille characters in pattern \"" + pattern + '"');
                    times = c == percent ? 100 : 1000;
                  }
                affix.append(c == percent ? '%' : '\u2030');
              }
            else if (c == minus)
              affix.append('-');
            else
              affix.append(c);
          }
        if (! inNumber)
          {
            fix[part * 2] = affix.toString();
            affix.setLength(0);
          }
        fix[part * 2 + 1] = affix.toString();
      }
    if (zeros == 0 && left > 0 && point >= 0)
      {
        // "#.##": one digit before the point
        int n = Math.max(point, 1);
        right = left - n;
        left = n - 1;
        zeros = 1;
      }
    if (point >= 0 && (point < left || point > left + zeros) || grouping == 0)
      throw new IllegalArgumentException("Malformed pattern \"" + pattern + '"');

    posPrefixPattern = fix[0];
    posSuffixPattern = fix[1];
    if (fix[2] == null || fix[2].equals(fix[0]) && fix[3].equals(fix[1]))
      {
        negPrefixPattern = '-' + fix[0];
        negSuffixPattern = fix[1];
      }
    else
      {
        negPrefixPattern = fix[2];
        negSuffixPattern = fix[3];
      }
    multiplier = times;
    useExponentialNotation = exponents >= 0;
    minExponentDigits = (byte) Math.max(exponents, 0);
    int total = left + zeros + right;
    if (total == 0 && point < 0)
      {
        // No digits: as many as there are
        setLimits(0, MAX_INTEGER, 0, MAX_FRACTION);
        groupingUsed = false;
        decimalSeparatorAlwaysShown = false;
      }
    else
      {
        int before = (point >= 0 ? point : total) - left;
        setLimits(before, useExponentialNotation ? left + before : MAX_INTEGER,
                  point >= 0 ? left + zeros - point : 0, point >= 0 ? total - point : 0);
        groupingUsed = grouping > 0;
        groupingSize = (byte) Math.max(grouping, 0);
        decimalSeparatorAlwaysShown = point == 0 || point == total;
      }
    expand();
  }

  private void setLimits(int minInteger, int maxInteger, int minFraction, int maxFraction)
  {
    minimumIntegerDigits = minInteger;
    maximumIntegerDigits = Math.max(minInteger, maxInteger);
    minimumFractionDigits = minFraction;
    maximumFractionDigits = maxFraction;
  }

  /** The texts before and after the number, with the symbols of the language */
  private void expand()
  {
    if (posPrefixPattern != null)
      positivePrefix = expand(posPrefixPattern);
    if (posSuffixPattern != null)
      positiveSuffix = expand(posSuffixPattern);
    if (negPrefixPattern != null)
      negativePrefix = expand(negPrefixPattern);
    if (negSuffixPattern != null)
      negativeSuffix = expand(negSuffixPattern);
  }

  private String expand(String affix)
  {
    int length = affix.length();
    if (length == 0)
      return "";
    StringBuffer b = new StringBuffer();
    boolean quoted = false;
    for (int i = 0; i < length; i++)
      {
        char c = affix.charAt(i);
        if (c == '\'')
          {
            if (i + 1 < length && affix.charAt(i + 1) == '\'')
              {
                b.append(c);
                i++;
              }
            else
              quoted = ! quoted;
          }
        else if (quoted)
          b.append(c);
        else if (c == '\u00a4')
          {
            if (i + 1 < length && affix.charAt(i + 1) == c)
              {
                b.append(symbols.getInternationalCurrencySymbol());
                i++;
              }
            else
              b.append(symbols.getCurrencySymbol());
          }
        else if (c == '%')
          b.append(symbols.getPercent());
        else if (c == '\u2030')
          b.append(symbols.getPerMill());
        else if (c == '-')
          b.append(symbols.getMinusSign());
        else
          b.append(c);
      }
    return b.toString();
  }

  public String toPattern()
  {
    return pattern(false);
  }

  public String toLocalizedPattern()
  {
    return pattern(true);
  }

  private String pattern(boolean localized)
  {
    char zero = localized ? symbols.getZeroDigit() : '0';
    char digit = localized ? symbols.getDigit() : '#';
    char group = localized ? symbols.getGroupingSeparator() : ',';
    StringBuffer b = new StringBuffer();
    for (int part = 0; part < 2; part++)
      {
        if (part == 1)
          {
            String minus = '-' + (posPrefixPattern != null ? posPrefixPattern : quote(positivePrefix));
            if ((negPrefixPattern != null ? negPrefixPattern : quote(negativePrefix)).equals(minus)
                && negativeSuffix.equals(positiveSuffix))
              break;
            b.append(localized ? symbols.getPatternSeparator() : ';');
          }
        appendFix(b, part == 0 ? posPrefixPattern : negPrefixPattern, part == 0 ? positivePrefix : negativePrefix, localized);
        int size = groupingUsed ? groupingSize : 0;
        int count = useExponentialNotation ? maximumIntegerDigits : Math.max(size, minimumIntegerDigits) + 1;
        for (int i = count; i > 0; i--)
          {
            if (i != count && size > 0 && i % size == 0)
              b.append(group);
            b.append(i <= minimumIntegerDigits ? zero : digit);
          }
        if (maximumFractionDigits > 0 || decimalSeparatorAlwaysShown)
          b.append(localized ? symbols.getDecimalSeparator() : '.');
        for (int i = 0; i < maximumFractionDigits; i++)
          b.append(i < minimumFractionDigits ? zero : digit);
        if (useExponentialNotation)
          {
            b.append(localized ? symbols.getExponential() : 'E');
            for (int i = 0; i < minExponentDigits; i++)
              b.append(zero);
          }
        appendFix(b, part == 0 ? posSuffixPattern : negSuffixPattern, part == 0 ? positiveSuffix : negativeSuffix, localized);
      }
    return b.toString();
  }

  /** A text of the program as part of a pattern */
  private static String quote(String text)
  {
    StringBuffer b = new StringBuffer();
    boolean special = false;
    for (int i = 0; i < text.length(); i++)
      {
        char c = text.charAt(i);
        if (c == '\'')
          b.append(c);
        else if ("0#,.%\u2030;-\u00a4".indexOf(c) >= 0)
          special = true;
        b.append(c);
      }
    return special ? "'" + b + "'" : b.toString();
  }

  private void appendFix(StringBuffer b, String pattern, String text, boolean localized)
  {
    String s = pattern != null ? pattern : quote(text);
    boolean quoted = false;
    for (int i = 0; i < s.length(); i++)
      {
        char c = s.charAt(i);
        if (c == '\'')
          quoted = ! quoted;
        else if (localized && ! quoted)
          {
            if (c == '%')
              c = symbols.getPercent();
            else if (c == '\u2030')
              c = symbols.getPerMill();
            else if (c == '-')
              c = symbols.getMinusSign();
          }
        b.append(c);
      }
  }

  /* ----- numbers to text ----- */

  /** Where the parts of the text are, for formatToCharacterIterator() */
  private static final class Parts
  {
    NumberFormat.Field[] fields = new NumberFormat.Field[16];
    int[] places = new int[32];
    int count;

    void add(NumberFormat.Field field, int from, int to)
    {
      if (from >= to)
        return;
      if (count == fields.length)
        {
          NumberFormat.Field[] f = new NumberFormat.Field[count * 2];
          System.arraycopy(fields, 0, f, 0, count);
          fields = f;
          int[] p = new int[count * 4];
          System.arraycopy(places, 0, p, 0, count * 2);
          places = p;
        }
      fields[count] = field;
      places[count * 2] = from;
      places[count++ * 2 + 1] = to;
    }
  }

  public StringBuffer format(double number, StringBuffer dest, FieldPosition pos)
  {
    format(number, dest, pos, null);
    return dest;
  }

  public StringBuffer format(long number, StringBuffer dest, FieldPosition pos)
  {
    format(number, dest, pos, null);
    return dest;
  }

  /** For NumberFormat.format(Object): all digits of a BigDecimal or BigInteger */
  StringBuffer format(BigDecimal number, StringBuffer dest, FieldPosition pos)
  {
    format(number, dest, pos, null);
    return dest;
  }

  /** For NumberFormat.format(Object, StringBuffer, FieldPosition) */
  StringBuffer formatNumber(Number number, StringBuffer dest, FieldPosition pos)
  {
    if (number instanceof BigDecimal)
      return format((BigDecimal) number, dest, pos);
    if (number instanceof BigInteger)
      return format(new BigDecimal((BigInteger) number), dest, pos);
    if (number instanceof Long || number instanceof Integer || number instanceof Short || number instanceof Byte)
      return format(number.longValue(), dest, pos);
    return format(number.doubleValue(), dest, pos);
  }

  public AttributedCharacterIterator formatToCharacterIterator(Object value)
  {
    if (value == null)
      throw new NullPointerException("null object");
    StringBuffer b = new StringBuffer();
    Parts parts = new Parts();
    if (value instanceof BigDecimal)
      format((BigDecimal) value, b, null, parts);
    else if (value instanceof BigInteger)
      format(new BigDecimal((BigInteger) value), b, null, parts);
    else if (value instanceof Double || value instanceof Float)
      format(((Number) value).doubleValue(), b, null, parts);
    else if (value instanceof Number)
      format(((Number) value).longValue(), b, null, parts);
    else
      throw new IllegalArgumentException("Cannot format given Object as a Number");
    AttributedString s = new AttributedString(b.toString());
    for (int i = 0; i < parts.count; i++)
      s.addAttribute(parts.fields[i], parts.fields[i], parts.places[i * 2], parts.places[i * 2 + 1]);
    return s.getIterator();
  }

  private void format(long number, StringBuffer dest, FieldPosition pos, Parts parts)
  {
    if (multiplier != 1)
      {
        long limit = Long.MAX_VALUE / Math.max(Math.abs((long) multiplier), 1);
        if (number > limit || number < -limit)
          {
            format(new BigDecimal(BigInteger.valueOf(number)), dest, pos, parts);
            return;
          }
        number *= multiplier;
      }
    String s = Long.toString(number);
    boolean negative = number < 0;
    if (negative)
      s = s.substring(1);
    digits(negative, s, s.length(), null, dest, pos, parts);
  }

  private void format(BigDecimal number, StringBuffer dest, FieldPosition pos, Parts parts)
  {
    if (multiplier != 1)
      number = number.multiply(BigDecimal.valueOf(multiplier));
    String s = number.unscaledValue().toString();
    boolean negative = s.charAt(0) == '-';
    if (negative)
      s = s.substring(1);
    digits(negative, s, s.length() - number.scale(), null, dest, pos, parts);
  }

  private void format(double number, StringBuffer dest, FieldPosition pos, Parts parts)
  {
    if (number != number)
      {
        int from = dest.length();
        dest.append(symbols.getNaN());
        place(pos, parts, NumberFormat.Field.INTEGER, from, dest.length());
        return;
      }
    boolean negative = (number < 0 || number == 0 && 1 / number < 0) != multiplier < 0;
    if (multiplier != 1)
      number *= multiplier;
    number = Math.abs(number);
    if (number == Double.POSITIVE_INFINITY)
      {
        fix(true, negative, dest, pos, parts);
        int from = dest.length();
        dest.append(symbols.getInfinity());
        place(pos, parts, NumberFormat.Field.INTEGER, from, dest.length());
        fix(false, negative, dest, pos, parts);
        return;
      }
    // A whole number that fits needs no search for its digits
    if (number < 1e15 && number == (long) number)
      {
        String s = Long.toString((long) number);
        digits(negative, s, s.length(), null, dest, pos, parts);
        return;
      }
    // The digits of Double.toString(): 0.00123 or 1.23E-10
    String s = Double.toString(number);
    int e = s.indexOf('E'), end = e < 0 ? s.length() : e, dot = s.indexOf('.');
    int point = dot + (e < 0 ? 0 : Integer.parseInt(s.substring(e + 1)));
    digits(negative, s.substring(0, dot).concat(s.substring(dot + 1, end)), point, new Double(number), dest, pos, parts);
  }

  /**
   * Writes a number that is 0.DIGITS times ten to the power of point. Exact is
   * the number itself if its digits are only the shortest that mean it.
   */
  private void digits(boolean negative, String digits, int point, Double exact,
                      StringBuffer dest, FieldPosition pos, Parts parts)
  {
    int first = 0, last = digits.length();
    while (first < last && digits.charAt(first) == '0')
      first++;
    point -= first;
    if (first == last)
      point = 0;
    // Round: a half to the even digit
    int keep = useExponentialNotation ? maximumIntegerDigits + maximumFractionDigits : point + maximumFractionDigits;
    if (useExponentialNotation && keep == 0)
      keep = last - first;
    if (first < last && keep < last - first)
      {
        boolean up = false;
        if (keep >= 0)
          {
            int at = first + keep;
            char c = digits.charAt(at);
            up = c > '5';
            if (c == '5')
              {
                int i = at + 1;
                while (i < last && digits.charAt(i) == '0')
                  i++;
                if (i < last)
                  up = true;
                else
                  {
                    int d = exact == null ? 0
                      : new BigDecimal(exact.doubleValue()).compareTo(new BigDecimal("0." + digits.substring(first, last)).movePointRight(point));
                    up = d > 0 || d == 0 && keep > 0 && (digits.charAt(at - 1) & 1) != 0;
                  }
              }
          }
        last = first + Math.max(keep, 0);
        if (up)
          {
            while (last > first && digits.charAt(last - 1) == '9')
              last--;
            if (last == first)
              {
                digits = "1";
                first = 0;
                last = 1;
                point++;
              }
            else
              digits = digits.substring(0, last - 1) + (char) (digits.charAt(last - 1) + 1);
          }
      }
    while (last > first && digits.charAt(last - 1) == '0')
      last--;
    if (first == last)
      point = 0;
    int count = last - first;

    fix(true, negative, dest, pos, parts);
    int shift = symbols.getZeroDigit() - '0';
    char zero = symbols.getZeroDigit();
    int from = dest.length();
    if (useExponentialNotation)
      {
        int exponent = point, minimum = minimumIntegerDigits, repeat = maximumIntegerDigits;
        if (repeat > 1 && repeat > minimumIntegerDigits)
          {
            // The exponent is a multiple, as in 12.3E6
            exponent = exponent >= 1 ? (exponent - 1) / repeat * repeat : (exponent - repeat) / repeat * repeat;
            minimum = 1;
          }
        else
          exponent -= minimumIntegerDigits > 0 || minimumFractionDigits > 0 ? minimumIntegerDigits : 1;
        int before = count == 0 ? minimum : point - exponent;
        int total = Math.max(Math.max(minimumIntegerDigits + minimumFractionDigits, before), count);
        int dot = -1;
        for (int i = 0; i < total; i++)
          {
            if (i == before)
              {
                dot = dest.length();
                dest.append(symbols.getDecimalSeparator());
              }
            dest.append(i < count ? (char) (digits.charAt(first + i) + shift) : zero);
          }
        if (decimalSeparatorAlwaysShown && total == before)
          {
            dot = dest.length();
            dest.append(symbols.getDecimalSeparator());
          }
        places(pos, parts, from, dot, dest.length());
        if (count == 0)
          exponent = 0;
        int at = dest.length();
        dest.append(symbols.getExponential());
        place(pos, parts, NumberFormat.Field.EXPONENT_SYMBOL, at, dest.length());
        if (exponent < 0)
          {
            exponent = - exponent;
            at = dest.length();
            dest.append(symbols.getMinusSign());
            place(pos, parts, NumberFormat.Field.EXPONENT_SIGN, at, dest.length());
          }
        String s = Integer.toString(exponent);
        at = dest.length();
        for (int i = s.length(); i < minExponentDigits; i++)
          dest.append(zero);
        for (int i = 0; i < s.length(); i++)
          dest.append((char) (s.charAt(i) + shift));
        place(pos, parts, NumberFormat.Field.EXPONENT, at, dest.length());
      }
    else
      {
        int n = Math.max(minimumIntegerDigits, point), next = 0;
        if (n > maximumIntegerDigits)
          {
            n = maximumIntegerDigits;
            next = Math.max(point - n, 0);
          }
        for (int i = n - 1; i >= 0; i--)
          {
            if (i < point && next < count)
              dest.append((char) (digits.charAt(first + next++) + shift));
            else
              dest.append(zero);
            if (groupingUsed && i > 0 && groupingSize != 0 && i % groupingSize == 0)
              {
                int at = dest.length();
                dest.append(symbols.getGroupingSeparator());
                place(pos, parts, NumberFormat.Field.GROUPING_SEPARATOR, at, at + 1);
              }
          }
        boolean fraction = minimumFractionDigits > 0 || next < count;
        if (! fraction && n == 0)
          dest.append(zero);
        int dot = -1;
        if (decimalSeparatorAlwaysShown || fraction)
          {
            dot = dest.length();
            dest.append(symbols.getDecimalSeparator());
          }
        for (int i = 0; i < maximumFractionDigits && (i < minimumFractionDigits || next < count); i++)
          {
            // Zeros between the point and the first digit
            if (i < - point || next >= count)
              dest.append(zero);
            else
              dest.append((char) (digits.charAt(first + next++) + shift));
          }
        places(pos, parts, from, dot, dest.length());
      }
    fix(false, negative, dest, pos, parts);
  }

  /** The digits before and after the point */
  private void places(FieldPosition pos, Parts parts, int from, int dot, int end)
  {
    place(pos, parts, NumberFormat.Field.INTEGER, from, dot < 0 ? end : dot);
    if (dot >= 0)
      {
        place(pos, parts, NumberFormat.Field.DECIMAL_SEPARATOR, dot, dot + 1);
        place(pos, parts, NumberFormat.Field.FRACTION, dot + 1, end);
      }
    else if (pos != null && pos.getFieldAttribute() == null && pos.getField() == FRACTION_FIELD)
      {
        pos.setBeginIndex(end);
        pos.setEndIndex(end);
      }
  }

  private static void place(FieldPosition pos, Parts parts, NumberFormat.Field field, int from, int to)
  {
    if (parts != null)
      parts.add(field, from, to);
    if (pos != null && (pos.getFieldAttribute() == field
                        || pos.getFieldAttribute() == null
                           && (field == NumberFormat.Field.INTEGER && pos.getField() == INTEGER_FIELD
                               || field == NumberFormat.Field.FRACTION && pos.getField() == FRACTION_FIELD))
        // The first one of several
        && pos.getEndIndex() == 0)
      {
        pos.setBeginIndex(from);
        pos.setEndIndex(to);
      }
  }

  private void fix(boolean prefix, boolean negative, StringBuffer dest, FieldPosition pos, Parts parts)
  {
    String text = prefix ? negative ? negativePrefix : positivePrefix : negative ? negativeSuffix : positiveSuffix;
    int from = dest.length();
    dest.append(text);
    if (parts == null && (pos == null || pos.getFieldAttribute() == null) || text.length() == 0)
      return;
    mark(text, symbols.getCurrencySymbol(), NumberFormat.Field.CURRENCY, from, pos, parts);
    mark(text, symbols.getInternationalCurrencySymbol(), NumberFormat.Field.CURRENCY, from, pos, parts);
    mark(text, String.valueOf(symbols.getMinusSign()), NumberFormat.Field.SIGN, from, pos, parts);
    mark(text, String.valueOf(symbols.getPercent()), NumberFormat.Field.PERCENT, from, pos, parts);
    mark(text, String.valueOf(symbols.getPerMill()), NumberFormat.Field.PERMILLE, from, pos, parts);
  }

  private static void mark(String text, String part, NumberFormat.Field field, int from, FieldPosition pos, Parts parts)
  {
    int i = part == null || part.length() == 0 ? -1 : text.indexOf(part);
    if (i >= 0)
      place(pos, parts, field, from + i, from + i + part.length());
  }

  /* ----- text to numbers ----- */

  public Number parse(String text, ParsePosition pos)
  {
    int start = pos.getIndex(), index = start, length = text.length();
    String nan = symbols.getNaN();
    if (nan != null && nan.length() > 0 && text.startsWith(nan, index))
      {
        pos.setIndex(index + nan.length());
        return new Double(Double.NaN);
      }
    boolean plus = text.startsWith(positivePrefix, index), minus = text.startsWith(negativePrefix, index);
    if (plus && minus)
      {
        if (positivePrefix.length() > negativePrefix.length())
          minus = false;
        else if (positivePrefix.length() < negativePrefix.length())
          plus = false;
      }
    if (! plus && ! minus)
      {
        pos.setErrorIndex(start);
        return null;
      }
    index += plus ? positivePrefix.length() : negativePrefix.length();

    StringBuffer digits = new StringBuffer();
    boolean infinite = false, fraction = false, any = false;
    int point = 0, exponent = 0;
    if (text.startsWith(symbols.getInfinity(), index))
      {
        infinite = true;
        index += symbols.getInfinity().length();
      }
    else
      {
        char zero = symbols.getZeroDigit(), decimal = symbols.getDecimalSeparator(), group = symbols.getGroupingSeparator();
        // A separator only counts if a digit follows
        int back = -1;
        for (; index < length; index++)
          {
            char c = text.charAt(index);
            int d = c - zero;
            if (d < 0 || d > 9)
              d = Character.digit(c, 10);
            if (d >= 0)
              {
                back = -1;
                any = true;
                if (d > 0 || digits.length() > 0)
                  {
                    digits.append((char) (d + '0'));
                    if (! fraction)
                      point++;
                  }
                else if (fraction)
                  point--;
              }
            else if (c == decimal && ! fraction && ! parseIntegerOnly)
              {
                back = -1;
                fraction = true;
              }
            else if (groupingUsed && ! fraction && c == group && any && back < 0)
              back = index;
            else if (c == symbols.getExponential() && any)
              {
                int i = index + 1, value = 0;
                boolean less = i < length && text.charAt(i) == symbols.getMinusSign();
                if (less)
                  i++;
                int from = i;
                while (i < length && (d = Character.digit(text.charAt(i), 10)) >= 0)
                  {
                    value = Math.min(value * 10 + d, 100000);
                    i++;
                  }
                if (i > from)
                  {
                    index = i;
                    exponent = less ? - value : value;
                    back = -1;
                  }
                break;
              }
            else
              break;
          }
        if (back >= 0)
          index = back;
        if (! any)
          {
            pos.setErrorIndex(start);
            return null;
          }
      }
    if (plus)
      plus = text.startsWith(positiveSuffix, index);
    if (minus)
      minus = text.startsWith(negativeSuffix, index);
    if (plus && minus)
      {
        if (positiveSuffix.length() > negativeSuffix.length())
          minus = false;
        else if (positiveSuffix.length() < negativeSuffix.length())
          plus = false;
      }
    if (plus == minus)
      {
        pos.setErrorIndex(index);
        return null;
      }
    pos.setIndex(index + (plus ? positiveSuffix.length() : negativeSuffix.length()));

    if (infinite)
      return new Double(plus == multiplier >= 0 ? Double.POSITIVE_INFINITY : Double.NEGATIVE_INFINITY);
    int count = digits.length();
    while (count > 0 && digits.charAt(count - 1) == '0')
      digits.setLength(--count);
    point += exponent;
    if (count == 0)
      return minus && ! parseIntegerOnly ? (Number) new Double(-0.0) : new Long(0);
    // A whole number of up to 19 digits
    if (point >= count && point <= 19 && multiplier != 0)
      {
        while (digits.length() < point)
          digits.append('0');
        try
          {
            long value = Long.parseLong(minus ? "-" + digits : digits.toString());
            if (value % multiplier == 0)
              return new Long(value / multiplier);
          }
        catch (NumberFormatException e)
          {
            // Too large
          }
      }
    double value = Double.parseDouble((minus ? "-0." : "0.") + digits + 'E' + point);
    if (multiplier != 1)
      value /= multiplier;
    if (value == (long) value && value != Long.MAX_VALUE && Math.abs(value) < 9e18)
      return new Long((long) value);
    return new Double(value);
  }

  /* ----- settings ----- */

  public DecimalFormatSymbols getDecimalFormatSymbols()
  {
    return (DecimalFormatSymbols) symbols.clone();
  }

  public void setDecimalFormatSymbols(DecimalFormatSymbols newSymbols)
  {
    symbols = (DecimalFormatSymbols) newSymbols.clone();
    expand();
  }

  public Currency getCurrency()
  {
    return symbols.getCurrency();
  }

  public void setCurrency(Currency currency)
  {
    if (currency != symbols.getCurrency())
      {
        symbols.setCurrency(currency);
        expand();
      }
  }

  public String getPositivePrefix()
  {
    return positivePrefix;
  }

  public void setPositivePrefix(String text)
  {
    positivePrefix = text;
    posPrefixPattern = null;
  }

  public String getPositiveSuffix()
  {
    return positiveSuffix;
  }

  public void setPositiveSuffix(String text)
  {
    positiveSuffix = text;
    posSuffixPattern = null;
  }

  public String getNegativePrefix()
  {
    return negativePrefix;
  }

  public void setNegativePrefix(String text)
  {
    negativePrefix = text;
    negPrefixPattern = null;
  }

  public String getNegativeSuffix()
  {
    return negativeSuffix;
  }

  public void setNegativeSuffix(String text)
  {
    negativeSuffix = text;
    negSuffixPattern = null;
  }

  public int getMultiplier()
  {
    return multiplier;
  }

  public void setMultiplier(int newValue)
  {
    multiplier = newValue;
  }

  public int getGroupingSize()
  {
    return groupingSize;
  }

  public void setGroupingSize(int newValue)
  {
    groupingSize = (byte) newValue;
  }

  public boolean isDecimalSeparatorAlwaysShown()
  {
    return decimalSeparatorAlwaysShown;
  }

  public void setDecimalSeparatorAlwaysShown(boolean newValue)
  {
    decimalSeparatorAlwaysShown = newValue;
  }

  public void setMaximumIntegerDigits(int newValue)
  {
    super.setMaximumIntegerDigits(Math.max(0, Math.min(newValue, MAX_INTEGER)));
  }

  public void setMinimumIntegerDigits(int newValue)
  {
    super.setMinimumIntegerDigits(Math.max(0, Math.min(newValue, MAX_INTEGER)));
  }

  public void setMaximumFractionDigits(int newValue)
  {
    super.setMaximumFractionDigits(Math.max(0, Math.min(newValue, MAX_FRACTION)));
  }

  public void setMinimumFractionDigits(int newValue)
  {
    super.setMinimumFractionDigits(Math.max(0, Math.min(newValue, MAX_FRACTION)));
  }

  /* ----- as an object ----- */

  public Object clone()
  {
    DecimalFormat c = (DecimalFormat) super.clone();
    c.symbols = (DecimalFormatSymbols) symbols.clone();
    return c;
  }

  private static boolean same(String a, String b)
  {
    return a == null ? b == null : a.equals(b);
  }

  public boolean equals(Object o)
  {
    if (! (o instanceof DecimalFormat) || ! super.equals(o))
      return false;
    DecimalFormat f = (DecimalFormat) o;
    return positivePrefix.equals(f.positivePrefix) && positiveSuffix.equals(f.positiveSuffix)
      && negativePrefix.equals(f.negativePrefix) && negativeSuffix.equals(f.negativeSuffix)
      && same(posPrefixPattern, f.posPrefixPattern) && same(posSuffixPattern, f.posSuffixPattern)
      && multiplier == f.multiplier && groupingSize == f.groupingSize
      && decimalSeparatorAlwaysShown == f.decimalSeparatorAlwaysShown
      && useExponentialNotation == f.useExponentialNotation && minExponentDigits == f.minExponentDigits
      && symbols.equals(f.symbols);
  }

  public int hashCode()
  {
    return maximumIntegerDigits * 37 + maximumFractionDigits + positivePrefix.hashCode();
  }

  private void readObject(ObjectInputStream stream) throws IOException, ClassNotFoundException
  {
    stream.defaultReadObject();
    if (serialVersionOnStream < 1)
      useExponentialNotation = false;
    serialVersionOnStream = 2;
  }
}

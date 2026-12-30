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

import gnu.java.locale.LocaleData;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.util.Calendar;
import java.util.Date;
import java.util.GregorianCalendar;
import java.util.Locale;
import java.util.TimeZone;

/**
 * Dates with a pattern such as "dd.MM.yyyy". That of GNU Classpath 0.12 took
 * the first name that fitted ("Mai" for "Mai", but also "M" for "Mars"), knew
 * no "Z" when it parsed, and used the pattern letters of the language, not
 * those of the pattern.
 */
public class SimpleDateFormat extends DateFormat
{
  private static final long serialVersionUID = 4774881970558875024L;

  // The names are fixed by the serialization spec
  private DateFormatSymbols formatData;
  /** Null as long as nobody asked for it: 80 years ago */
  private Date defaultCenturyStart;
  private String pattern;
  private int serialVersionOnStream = 1;

  /** The number format that the constructor made, only for whole numbers */
  private transient NumberFormat own;

  private static final DateFormat.Field[] FIELDS =
  {
    Field.ERA, Field.YEAR, Field.MONTH, Field.DAY_OF_MONTH, Field.HOUR_OF_DAY1,
    Field.HOUR_OF_DAY0, Field.MINUTE, Field.SECOND, Field.MILLISECOND, Field.DAY_OF_WEEK,
    Field.DAY_OF_YEAR, Field.DAY_OF_WEEK_IN_MONTH, Field.WEEK_OF_YEAR, Field.WEEK_OF_MONTH,
    Field.AM_PM, Field.HOUR1, Field.HOUR0, Field.TIME_ZONE, Field.TIME_ZONE
  };

  private static final int[] CALENDAR_FIELDS =
  {
    Calendar.ERA, Calendar.YEAR, Calendar.MONTH, Calendar.DATE, Calendar.HOUR_OF_DAY,
    Calendar.HOUR_OF_DAY, Calendar.MINUTE, Calendar.SECOND, Calendar.MILLISECOND, Calendar.DAY_OF_WEEK,
    Calendar.DAY_OF_YEAR, Calendar.DAY_OF_WEEK_IN_MONTH, Calendar.WEEK_OF_YEAR, Calendar.WEEK_OF_MONTH,
    Calendar.AM_PM, Calendar.HOUR, Calendar.HOUR, Calendar.ZONE_OFFSET, Calendar.ZONE_OFFSET
  };

  public SimpleDateFormat()
  {
    this(LocaleData.get(Locale.getDefault()).datePattern(SHORT, SHORT), Locale.getDefault());
  }

  public SimpleDateFormat(String pattern)
  {
    this(pattern, Locale.getDefault());
  }

  public SimpleDateFormat(String pattern, Locale locale)
  {
    this(pattern, new DateFormatSymbols(locale), locale);
  }

  public SimpleDateFormat(String pattern, DateFormatSymbols symbols)
  {
    this(pattern, (DateFormatSymbols) symbols.clone(), Locale.getDefault());
  }

  private SimpleDateFormat(String pattern, DateFormatSymbols symbols, Locale locale)
  {
    check(pattern);
    this.pattern = pattern;
    formatData = symbols;
    calendar = new GregorianCalendar(locale);
    numberFormat = own = NumberFormat.getIntegerInstance(locale);
    numberFormat.setGroupingUsed(false);
  }

  /* ----- the pattern ----- */

  private static boolean isLetter(char c)
  {
    return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z';
  }

  private static void check(String pattern)
  {
    boolean quoted = false;
    for (int i = 0; i < pattern.length(); i++)
      {
        char c = pattern.charAt(i);
        if (c == '\'')
          quoted = ! quoted;
        else if (! quoted && isLetter(c) && DateFormatSymbols.PATTERN_CHARS.indexOf(c) < 0)
          throw new IllegalArgumentException("Illegal pattern character '" + c + "'");
      }
    if (quoted)
      throw new IllegalArgumentException("Unterminated quote");
  }

  private static String translate(String pattern, String from, String to)
  {
    StringBuffer b = new StringBuffer(pattern.length());
    boolean quoted = false;
    for (int i = 0; i < pattern.length(); i++)
      {
        char c = pattern.charAt(i);
        if (c == '\'')
          quoted = ! quoted;
        else if (! quoted && isLetter(c))
          {
            int at = from.indexOf(c);
            if (at < 0 || at >= to.length())
              throw new IllegalArgumentException("Illegal pattern character '" + c + "'");
            c = to.charAt(at);
          }
        b.append(c);
      }
    if (quoted)
      throw new IllegalArgumentException("Unfinished quote in pattern");
    return b.toString();
  }

  public String toPattern()
  {
    return pattern;
  }

  public String toLocalizedPattern()
  {
    return translate(pattern, DateFormatSymbols.PATTERN_CHARS, formatData.getLocalPatternChars());
  }

  public void applyPattern(String pattern)
  {
    check(pattern);
    this.pattern = pattern;
  }

  public void applyLocalizedPattern(String pattern)
  {
    applyPattern(translate(pattern, formatData.getLocalPatternChars(), DateFormatSymbols.PATTERN_CHARS));
  }

  /* ----- format ----- */

  public StringBuffer format(Date date, StringBuffer buffer, FieldPosition pos)
  {
    if (pos != null)
      {
        pos.setBeginIndex(0);
        pos.setEndIndex(0);
      }
    format(date, buffer, pos, null);
    return buffer;
  }

  public AttributedCharacterIterator formatToCharacterIterator(Object date)
  {
    if (date == null)
      throw new NullPointerException("null object");
    if (date instanceof Number)
      date = new Date(((Number) date).longValue());
    else if (! (date instanceof Date))
      throw new IllegalArgumentException("Cannot format given Object as a Date");
    StringBuffer b = new StringBuffer();
    int[] places = new int[pattern.length() * 3 + 1];
    format((Date) date, b, null, places);
    AttributedString s = new AttributedString(b.toString());
    for (int i = 0; i < places[0]; i++)
      {
        DateFormat.Field field = FIELDS[places[i * 3 + 1]];
        s.addAttribute(field, field, places[i * 3 + 2], places[i * 3 + 3]);
      }
    return s.getIterator();
  }

  private void format(Date date, StringBuffer b, FieldPosition pos, int[] places)
  {
    calendar.setTime(date);
    int length = pattern.length();
    for (int i = 0; i < length; )
      {
        char c = pattern.charAt(i);
        if (c == '\'')
          {
            i++;
            if (i < length && pattern.charAt(i) == '\'')
              {
                b.append('\'');
                i++;
                continue;
              }
            for (; i < length; i++)
              {
                c = pattern.charAt(i);
                if (c == '\'')
                  {
                    if (i + 1 >= length || pattern.charAt(i + 1) != '\'')
                      break;
                    i++;
                  }
                b.append(c);
              }
            i++;
            continue;
          }
        if (! isLetter(c))
          {
            b.append(c);
            i++;
            continue;
          }
        int from = i;
        while (++i < length && pattern.charAt(i) == c)
          ;
        int field = DateFormatSymbols.PATTERN_CHARS.indexOf(c), begin = b.length();
        field(field, i - from, b);
        int end = b.length();
        if (begin == end)
          continue;
        if (places != null)
          {
            int n = places[0]++ * 3;
            places[n + 1] = field;
            places[n + 2] = begin;
            places[n + 3] = end;
          }
        // The first one of several
        if (pos != null && pos.getEndIndex() == 0
            && (pos.getFieldAttribute() == null ? pos.getField() == Math.min(field, TIMEZONE_FIELD) : pos.getFieldAttribute() == FIELDS[field]))
          {
            pos.setBeginIndex(begin);
            pos.setEndIndex(end);
          }
      }
  }

  private void field(int field, int count, StringBuffer b)
  {
    int value = field >= TIMEZONE_FIELD ? 0 : calendar.get(CALENDAR_FIELDS[field]);
    switch (field)
      {
      case ERA_FIELD:
        b.append(formatData.eras[value]);
        return;
      case YEAR_FIELD:
        if (count == 2)
          value %= 100;
        break;
      case MONTH_FIELD:
        if (count > 2)
          {
            b.append((count > 3 ? formatData.months : formatData.shortMonths)[value]);
            return;
          }
        value++;
        break;
      case HOUR_OF_DAY1_FIELD:
        if (value == 0)
          value = 24;
        break;
      case HOUR1_FIELD:
        if (value == 0)
          value = 12;
        break;
      case DAY_OF_WEEK_FIELD:
        b.append((count > 3 ? formatData.weekdays : formatData.shortWeekdays)[value]);
        return;
      case AM_PM_FIELD:
        b.append(formatData.ampms[value]);
        return;
      case TIMEZONE_FIELD:
        {
          TimeZone zone = calendar.getTimeZone();
          boolean summer = calendar.get(Calendar.DST_OFFSET) != 0;
          String name = LocaleData.zoneName(zone, summer, count > 3, formatData.zones());
          b.append(name != null ? name : zone.getDisplayName(summer, count > 3 ? TimeZone.LONG : TimeZone.SHORT, Locale.ENGLISH));
          return;
        }
      case TIMEZONE_FIELD + 1:
        {
          int minutes = (calendar.get(Calendar.ZONE_OFFSET) + calendar.get(Calendar.DST_OFFSET)) / 60000;
          b.append(minutes < 0 ? '-' : '+');
          minutes = Math.abs(minutes);
          value = minutes / 60 * 100 + minutes % 60;
          count = 4;
        }
      }
    String s = String.valueOf(value);
    for (int i = s.length(); i < count; i++)
      b.append('0');
    b.append(s);
  }

  /* ----- parse ----- */

  /** What parse() finds out besides the fields of the calendar */
  private transient boolean sawZone, twoDigits;

  /** The day of the month in the text, or -1 */
  private transient int day;

  public Date parse(String text, ParsePosition pos)
  {
    int start = pos.getIndex(), at = start, length = pattern.length(), max = text.length();
    calendar.clear();
    sawZone = twoDigits = false;
    day = -1;
    boolean quoted = false;
    for (int i = 0; i < length; )
      {
        char c = pattern.charAt(i);
        if (c == '\'')
          {
            if (i + 1 < length && pattern.charAt(i + 1) == '\'')
              i++;
            else
              {
                quoted = ! quoted;
                i++;
                continue;
              }
          }
        else if (! quoted && isLetter(c))
          {
            int from = i;
            while (++i < length && pattern.charAt(i) == c)
              ;
            while (at < max && (text.charAt(at) == ' ' || text.charAt(at) == '\t'))
              at++;
            int end = parseField(DateFormatSymbols.PATTERN_CHARS.indexOf(c), i - from,
                                 i < length && isLetter(pattern.charAt(i)), text, at);
            if (end < 0)
              return fail(pos, start, at);
            at = end;
            continue;
          }
        if (at >= max || text.charAt(at) != c)
          return fail(pos, start, at);
        at++;
        i++;
      }
    try
      {
        if (! sawZone)
          {
            // The rules of the time zone tell if it is summer time
            calendar.clear(Calendar.DST_OFFSET);
            calendar.clear(Calendar.ZONE_OFFSET);
          }
        // "8 March, Monday": the name of the day must not win
        if (day >= 0)
          calendar.set(Calendar.DATE, day);
        Date date;
        if (twoDigits)
          {
            // Not before the start of the hundred years: 80 years ago
            int year = calendar.get(Calendar.YEAR);
            Calendar copy = (Calendar) calendar.clone();
            date = copy.getTime();
            if (date.before(centuryStart()))
              {
                calendar.set(Calendar.YEAR, year + 100);
                date = calendar.getTime();
              }
            else
              calendar.setTime(date);
          }
        else
          date = calendar.getTime();
        pos.setIndex(at);
        return date;
      }
    catch (IllegalArgumentException e)
      {
        return fail(pos, start, at);
      }
  }

  private static Date fail(ParsePosition pos, int start, int at)
  {
    pos.setIndex(start);
    pos.setErrorIndex(at);
    return null;
  }

  /** @return where the next one begins, or -1 */
  private int parseField(int field, int count, boolean limited, String text, int at)
  {
    int value = -1, end;
    switch (field)
      {
      case ERA_FIELD:
        return parseName(Calendar.ERA, formatData.eras, null, 0, text, at);
      case MONTH_FIELD:
        if (count > 2)
          return parseName(Calendar.MONTH, formatData.months, formatData.shortMonths, 0, text, at);
        break;
      case DAY_OF_WEEK_FIELD:
        return parseName(Calendar.DAY_OF_WEEK, formatData.weekdays, formatData.shortWeekdays, 1, text, at);
      case AM_PM_FIELD:
        return parseName(Calendar.AM_PM, formatData.ampms, null, 0, text, at);
      case TIMEZONE_FIELD:
      case TIMEZONE_FIELD + 1:
        return parseZone(text, at);
      }
    if (limited)
      {
        // "yyyyMMdd": not more digits than letters
        if (at + count > text.length())
          return -1;
        text = text.substring(0, at + count);
      }
    if (numberFormat == own && at < text.length() && text.charAt(at) >= '0' && text.charAt(at) <= '9')
      {
        // Much faster than a DecimalFormat
        long n = 0;
        for (end = at; end < text.length() && text.charAt(end) >= '0' && text.charAt(end) <= '9'; end++)
          n = Math.min(n * 10 + text.charAt(end) - '0', Integer.MAX_VALUE);
        value = (int) n;
      }
    else
      {
        ParsePosition p = new ParsePosition(at);
        Number n = numberFormat.parse(text, p);
        if (n == null || p.getIndex() == at)
          return -1;
        value = n.intValue();
        end = p.getIndex();
      }
    switch (field)
      {
      case YEAR_FIELD:
        if (count <= 2 && end - at == 2 && Character.isDigit(text.charAt(at)) && Character.isDigit(text.charAt(at + 1)))
          {
            Calendar c = new GregorianCalendar(calendar.getTimeZone());
            c.setTime(centuryStart());
            int first = c.get(Calendar.YEAR);
            value += first - first % 100;
            if (value < first)
              value += 100;
            else if (value == first)
              twoDigits = true;
          }
        break;
      case MONTH_FIELD:
        value--;
        break;
      case HOUR_OF_DAY1_FIELD:
        if (value == 24)
          value = 0;
        break;
      case HOUR1_FIELD:
        if (value == 12)
          value = 0;
        break;
      }
    calendar.set(CALENDAR_FIELDS[field], value);
    if (CALENDAR_FIELDS[field] == Calendar.DATE)
      day = value;
    return end;
  }

  /** The longest name that fits, small and capital letters are the same */
  private static int find(String[] names, int from, String text, int at)
  {
    int best = -1, length = 0;
    for (int i = from; i < names.length; i++)
      if (names[i] != null && names[i].length() > length && text.regionMatches(true, at, names[i], 0, names[i].length()))
        {
          best = i;
          length = names[i].length();
        }
    return best;
  }

  private int parseName(int field, String[] names, String[] others, int from, String text, int at)
  {
    int i = find(names, from, text, at);
    if (i < 0 && others != null)
      i = find(names = others, from, text, at);
    if (i < 0)
      return -1;
    calendar.set(field, i);
    return at + names[i].length();
  }

  /** "GMT+01:00", "+0100" or a name */
  private int parseZone(String text, int at)
  {
    int max = text.length(), i = at;
    if (i >= max)
      return -1;
    boolean gmt = text.regionMatches(true, at, "GMT", 0, 3);
    if (gmt)
      i += 3;
    if (i < max && (text.charAt(i) == '+' || text.charAt(i) == '-'))
      {
        int from = i + 1, digits = 0, number = 0, colon = -1;
        for (i = from; i < max && digits < 4; i++)
          {
            char c = text.charAt(i);
            if (c == ':' && gmt && colon < 0 && digits > 0)
              colon = digits;
            else if (c >= '0' && c <= '9')
              {
                number = number * 10 + c - '0';
                digits++;
              }
            else
              break;
          }
        int minutes = digits > 2 ? number / 100 * 60 + number % 100 : number * 60;
        if (gmt ? digits == 0 || colon >= 0 && digits - colon != 2 : digits != 4)
          return -1;
        zone(text.charAt(from - 1) == '-' ? -minutes * 60000 : minutes * 60000, 0);
        return i;
      }
    if (gmt)
      {
        zone(0, 0);
        return i;
      }
    int end = parseZone(formatData.zones(), text, at);
    if (end < 0)
      end = parseZone(LocaleData.get(Locale.ENGLISH).getZones(), text, at);
    return end;
  }

  private int parseZone(String[][] zones, String text, int at)
  {
    TimeZone mine = calendar.getTimeZone();
    int best = -1, name = 0, length = 0;
    for (int i = 0; i < zones.length; i++)
      {
        int k = find(zones[i], 0, text, at);
        if (k >= 0 && (zones[i][k].length() > length
                       // CST in America, not the first one that has the name
                       || zones[i][k].length() == length && zones[i][0].equals(mine.getID())))
          {
            best = i;
            name = k;
            length = zones[i][k].length();
          }
      }
    if (best < 0)
      return -1;
    int offset = TimeZone.getTimeZone(zones[best][0]).getRawOffset();
    // The same name for both (GMT): no summer time
    zone(offset, name >= 3 ? 3600000 : 0);
    return at + length;
  }

  private void zone(int offset, int summer)
  {
    calendar.set(Calendar.ZONE_OFFSET, offset);
    calendar.set(Calendar.DST_OFFSET, summer);
    sawZone = true;
  }

  /* ----- the hundred years for years with two digits ----- */

  private Date centuryStart()
  {
    if (defaultCenturyStart == null)
      {
        Calendar c = new GregorianCalendar(calendar.getTimeZone());
        c.add(Calendar.YEAR, -80);
        defaultCenturyStart = c.getTime();
      }
    return defaultCenturyStart;
  }

  public Date get2DigitYearStart()
  {
    return (Date) centuryStart().clone();
  }

  public void set2DigitYearStart(Date date)
  {
    defaultCenturyStart = (Date) date.clone();
  }

  /* ----- the rest ----- */

  public DateFormatSymbols getDateFormatSymbols()
  {
    return (DateFormatSymbols) formatData.clone();
  }

  public void setDateFormatSymbols(DateFormatSymbols symbols)
  {
    formatData = (DateFormatSymbols) symbols.clone();
  }

  public Object clone()
  {
    SimpleDateFormat f = (SimpleDateFormat) super.clone();
    f.formatData = (DateFormatSymbols) formatData.clone();
    // DateFormat has copied it
    f.own = own == numberFormat ? f.numberFormat : null;
    return f;
  }

  public boolean equals(Object o)
  {
    return o instanceof SimpleDateFormat && super.equals(o)
      && pattern.equals(((SimpleDateFormat) o).pattern) && formatData.equals(((SimpleDateFormat) o).formatData);
  }

  public int hashCode()
  {
    return pattern.hashCode();
  }

  private void writeObject(ObjectOutputStream stream) throws IOException
  {
    centuryStart();
    stream.defaultWriteObject();
  }

  private void readObject(ObjectInputStream stream) throws IOException, ClassNotFoundException
  {
    stream.defaultReadObject();
    if (serialVersionOnStream < 1)
      defaultCenturyStart = null;
    serialVersionOnStream = 1;
    check(pattern);
  }
}

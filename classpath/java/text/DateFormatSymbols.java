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
import java.io.ObjectOutputStream;
import java.io.Serializable;
import java.util.Arrays;
import java.util.Locale;

/** Names of months, days and time zones, for java.text.SimpleDateFormat */
public class DateFormatSymbols implements Serializable, Cloneable
{
  private static final long serialVersionUID = -5987973545549424702L;

  /** Letters of a pattern, in the order of the fields in DateFormat */
  static final String PATTERN_CHARS = "GyMdkHmsSEDFwWahKzZ";

  // The names are fixed by the serialization spec
  String[] ampms;
  String[] eras;
  private String localPatternChars = PATTERN_CHARS;
  String[] months;
  String[] shortMonths;
  String[] shortWeekdays;
  String[] weekdays;
  /** Null as long as nobody asked for them */
  private String[][] zoneStrings;

  private transient Locale locale;

  public DateFormatSymbols()
  {
    this(Locale.getDefault());
  }

  public DateFormatSymbols(Locale locale)
  {
    this.locale = locale;
    LocaleData data = LocaleData.get(locale);
    ampms = data.getStrings("ampms");
    eras = data.getStrings("eras");
    // A thirteenth month, and no day 0
    months = data.getStrings("months", 0, 1);
    shortMonths = data.getStrings("shortMonths", 0, 1);
    weekdays = data.getStrings("weekdays", 1, 0);
    shortWeekdays = data.getStrings("shortWeekdays", 1, 0);
  }

  private static String[] copy(String[] s)
  {
    return (String[]) s.clone();
  }

  public String[] getAmPmStrings()
  {
    return copy(ampms);
  }

  public void setAmPmStrings(String[] s)
  {
    ampms = copy(s);
  }

  public String[] getEras()
  {
    return copy(eras);
  }

  public void setEras(String[] s)
  {
    eras = copy(s);
  }

  public String getLocalPatternChars()
  {
    return localPatternChars;
  }

  public void setLocalPatternChars(String s)
  {
    localPatternChars = s.toString();
  }

  public String[] getMonths()
  {
    return copy(months);
  }

  public void setMonths(String[] s)
  {
    months = copy(s);
  }

  public String[] getShortMonths()
  {
    return copy(shortMonths);
  }

  public void setShortMonths(String[] s)
  {
    shortMonths = copy(s);
  }

  public String[] getWeekdays()
  {
    return copy(weekdays);
  }

  public void setWeekdays(String[] s)
  {
    weekdays = copy(s);
  }

  public String[] getShortWeekdays()
  {
    return copy(shortWeekdays);
  }

  public void setShortWeekdays(String[] s)
  {
    shortWeekdays = copy(s);
  }

  /** Each with the ID, long and short name, long and short name of summer time */
  public String[][] getZoneStrings()
  {
    return copy(zones());
  }

  public void setZoneStrings(String[][] zones)
  {
    zoneStrings = copy(zones);
  }

  private static String[][] copy(String[][] zones)
  {
    String[][] result = new String[zones.length][];
    for (int i = 0; i < zones.length; i++)
      result[i] = copy(zones[i]);
    return result;
  }

  /** Not a copy */
  String[][] zones()
  {
    if (zoneStrings == null)
      zoneStrings = LocaleData.get(locale == null ? Locale.getDefault() : locale).getZones();
    return zoneStrings;
  }

  public Object clone()
  {
    try
      {
        return super.clone();
      }
    catch (CloneNotSupportedException e)
      {
        return null;
      }
  }

  public boolean equals(Object o)
  {
    if (this == o)
      return true;
    if (o == null || o.getClass() != getClass())
      return false;
    DateFormatSymbols s = (DateFormatSymbols) o;
    if (! Arrays.equals(ampms, s.ampms) || ! Arrays.equals(eras, s.eras)
        || ! Arrays.equals(months, s.months) || ! Arrays.equals(shortMonths, s.shortMonths)
        || ! Arrays.equals(weekdays, s.weekdays) || ! Arrays.equals(shortWeekdays, s.shortWeekdays)
        || ! localPatternChars.equals(s.localPatternChars))
      return false;
    if (zoneStrings == null && s.zoneStrings == null && locale != null && locale.equals(s.locale))
      return true;
    String[][] a = zones(), b = s.zones();
    if (a.length != b.length)
      return false;
    for (int i = 0; i < a.length; i++)
      if (! Arrays.equals(a[i], b[i]))
        return false;
    return true;
  }

  public int hashCode()
  {
    int h = localPatternChars.hashCode();
    for (int i = 0; i < months.length; i++)
      h = h * 31 + (months[i] == null ? 0 : months[i].hashCode());
    return h;
  }

  private void writeObject(ObjectOutputStream stream) throws IOException
  {
    zones();
    stream.defaultWriteObject();
  }
}

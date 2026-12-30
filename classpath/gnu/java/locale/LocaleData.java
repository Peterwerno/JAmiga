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

package gnu.java.locale;

import de.jamiga.io.Resources;
import java.util.HashMap;
import java.util.Locale;
import java.util.TimeZone;

/**
 * What depends on the language and the country: names of months, formats,
 * currencies. For each language there is one small file on the class path,
 * data/LANGUAGE (UTF-8, made by ci/locales.py from the CLDR), with a part for
 * each country that differs. What a language does not have is English, as in
 * the JDK. The ResourceBundles that GNU Classpath uses for this looked for up
 * to twelve classes and files.
 */
public final class LocaleData
{
  private static final String DATA = "gnu/java/locale/data/";
  private static final HashMap cache = new HashMap();
  private static final HashMap names = new HashMap();
  private static Locale[] available;

  /** Key and the line behind it, or its parts once they were asked for */
  private final HashMap values = new HashMap();

  private LocaleData()
  {
  }

  /** The data of a locale. Unknown languages have those of English. */
  public static LocaleData get(Locale locale)
  {
    String language = locale.getLanguage(), country = locale.getCountry();
    if (language.equals("no") && locale.getVariant().equals("NY"))
      language = "nn";
    String key = country.length() == 0 ? language : language + '_' + country;
    synchronized (cache)
      {
        LocaleData d = (LocaleData) cache.get(key);
        if (d == null)
          {
            byte[] file = language.length() == 2 ? Resources.read(DATA + language) : null;
            if (file != null)
              {
                d = new LocaleData();
                d.read(file, country);
              }
            else if (language.equals("en"))
              throw new InternalError("no locale data");
            else
              d = get(new Locale("en", ""));
            cache.put(key, d);
          }
        return d;
      }
  }

  /** Lines "key=value", then those of "[country]" */
  private void read(byte[] file, String country)
  {
    boolean mine = true;
    int length = file.length;
    for (int i = 0; i < length; )
      {
        int end = i;
        while (end < length && file[end] != '\n')
          end++;
        if (file[i] == '[')
          {
            mine = country.length() == 2 && end >= i + 4 && file[i + 1] == country.charAt(0) && file[i + 2] == country.charAt(1);
            i = end + 1;
            continue;
          }
        if (mine)
          {
            String line = utf8(file, i, end);
            int equals = line.indexOf('=');
            if (equals > 0)
              values.put(line.substring(0, equals), line.substring(equals + 1));
          }
        i = end + 1;
      }
  }

  private static String utf8(byte[] b, int from, int to)
  {
    char[] c = new char[to - from];
    int n = 0;
    while (from < to)
      {
        int x = b[from++];
        if (x < 0)
          {
            if ((x & 0xe0) == 0xc0)
              x = (x & 31) << 6 | b[from++] & 63;
            else
              {
                x = (x & 15) << 12 | (b[from] & 63) << 6 | b[from + 1] & 63;
                from += 2;
              }
          }
        c[n++] = (char) x;
      }
    return new String(c, 0, n);
  }

  /** The value of a key, the first one if there are several */
  public String getString(String key)
  {
    return parts(key)[0];
  }

  /** All values of a key, in an array of the caller's own */
  public String[] getStrings(String key)
  {
    return (String[]) parts(key).clone();
  }

  private synchronized String[] parts(String key)
  {
    Object value = values.get(key);
    if (value instanceof String[])
      return (String[]) value;
    String s = (String) value;
    if (s == null)
      s = "";
    int count = 1;
    for (int i = s.indexOf('|'); i >= 0; i = s.indexOf('|', i + 1))
      count++;
    String[] parts = new String[count];
    int from = 0;
    for (int i = 0; i < count; i++)
      {
        int to = i == count - 1 ? s.length() : s.indexOf('|', from);
        // Own characters, so that a short part does not keep the whole line
        parts[i] = new String(s.substring(from, to));
        from = to + 1;
      }
    values.put(key, parts);
    return parts;
  }

  /** The same with "" before the first or after the last one, as DateFormatSymbols has them */
  public String[] getStrings(String key, int before, int after)
  {
    String[] parts = parts(key);
    String[] result = new String[before + parts.length + after];
    System.arraycopy(parts, 0, result, before, parts.length);
    for (int i = 0; i < before; i++)
      result[i] = "";
    for (int i = 0; i < after; i++)
      result[before + parts.length + i] = "";
    return result;
  }

  /** The pattern for the styles of java.text.DateFormat, -1 for none */
  public String datePattern(int dateStyle, int timeStyle)
  {
    if (dateStyle < -1 || dateStyle > 3 || timeStyle < -1 || timeStyle > 3)
      throw new IllegalArgumentException("Illegal style " + dateStyle + ", " + timeStyle);
    return dateStyle < 0 ? parts("times")[timeStyle] : timeStyle < 0 ? parts("dates")[dateStyle]
      : parts("dates")[dateStyle] + ' ' + parts("times")[timeStyle];
  }

  /* ----- time zones ----- */

  /** As java.text.DateFormatSymbols has them */
  public String[][] getZones()
  {
    String[] parts = parts("zones");
    String[][] zones = new String[parts.length / 5][5];
    for (int i = 0; i < zones.length; i++)
      System.arraycopy(parts, i * 5, zones[i], 0, 5);
    return zones;
  }

  /** What a zone has in the tz database, and its name in the data */
  private static final String[] SAME = { "Western European Time", "WET", "Central European Time", "CET",
    "Eastern European Time", "EET", "Eastern Standard Time", "EST",
    "Central Standard Time", "CST", "Mountain Standard Time", "MST", "Pacific Standard Time", "PST" };

  /** The name of a time zone, or null. Europe/Berlin and others have that of their zone. */
  public static String zoneName(TimeZone zone, boolean summer, boolean full, String[][] zones)
  {
    String id = zone.getID();
    int k = (summer ? 3 : 1) + (full ? 0 : 1);
    for (int i = 0; i < zones.length; i++)
      if (id.equals(zones[i][0]) && zones[i].length > k)
        return zones[i][k];
    String same = null;
    String english = gnu.java.util.ZoneFiles.name(id, false, true);
    for (int i = 0; english != null && i < SAME.length; i += 2)
      if (english.equals(SAME[i]))
        same = SAME[i + 1];
    for (int i = 0; same != null && i < zones.length; i++)
      if (same.equals(zones[i][0]) && zones[i].length > k)
        return zones[i][k];
    return null;
  }

  /* ----- countries ----- */

  /** The country of a locale; if it has none, the one that has the language */
  private static String country(Locale locale)
  {
    String country = locale.getCountry();
    if (country.length() == 2)
      return country;
    String language = locale.getLanguage();
    if (language.length() != 2)
      return "";
    int i = Countries.MAIN.indexOf(language + '_');
    return i >= 0 ? Countries.MAIN.substring(i + 3, i + 5) : language.toUpperCase(Locale.ENGLISH);
  }

  private static boolean contains(String list, String country)
  {
    return country.length() == 2 && list.indexOf(country) >= 0;
  }

  /** java.util.Calendar.SUNDAY is 1 */
  public static int firstDayOfWeek(Locale locale)
  {
    String country = country(locale);
    return country.length() == 0 || contains(Countries.SUNDAY, country) ? 1
      : contains(Countries.SATURDAY, country) ? 7 : contains(Countries.FRIDAY, country) ? 6 : 2;
  }

  public static int minimalDaysInFirstWeek(Locale locale)
  {
    return contains(Countries.FOUR_DAYS, country(locale)) ? 4 : 1;
  }

  /** The code of the currency, or null if it is not known */
  public static String currency(String country)
  {
    for (int i = 0; country.length() == 2 && (i = Countries.CURRENCIES.indexOf(country, i)) >= 0; i++)
      if (i % 5 == 0)
        return Countries.CURRENCIES.substring(i + 2, i + 5);
    return null;
  }

  public static boolean isCurrency(String code)
  {
    return code.length() == 3 && code.indexOf(' ') < 0 && Countries.CODES.indexOf(code) >= 0;
  }

  /** Digits after the point, -1 for gold and others that are no money */
  public static int fractionDigits(String code)
  {
    if (code.charAt(0) == 'X' && "XAF XCD XCG XEU XOF XPF".indexOf(code) < 0)
      return -1;
    int i = Countries.DIGITS.indexOf(code);
    return i < 0 ? 2 : Countries.DIGITS.charAt(i + 3) - '0';
  }

  /** The sign of a currency, or its code if there is none in this language */
  public static String symbol(String code, Locale locale)
  {
    String[] symbols = get(locale).parts("symbols");
    for (int i = 0; i + 1 < symbols.length; i += 2)
      if (symbols[i].equals(code))
        return symbols[i + 1];
    return code;
  }

  /* ----- names ----- */

  /** The name of a language ("de") or country ("DE") in the language of a locale, or null */
  public static String name(String code, Locale locale)
  {
    String language = locale.getLanguage(), country = locale.getCountry();
    if (language.equals("pt") && country.equals("PT"))
      language = "pt_PT";
    else if (language.equals("zh") && (country.equals("TW") || country.equals("HK")))
      language = "zh_TW";
    String name = nameIn(code, language);
    return name != null || language.equals("en") ? name : nameIn(code, "en");
  }

  private static String nameIn(String code, String language)
  {
    byte[] file;
    synchronized (names)
      {
        file = (byte[]) names.get(language);
        if (file == null)
          {
            file = language.length() < 2 ? null : Resources.read(DATA + "names/" + language);
            if (file == null)
              file = new byte[0];
            // Only the last ones: these files are larger
            if (names.size() > 2)
              names.clear();
            names.put(language, file);
          }
      }
    if (code.length() != 2)
      return null;
    char a = code.charAt(0), b = code.charAt(1);
    int length = file.length;
    for (int i = 0; i + 3 < length; i++)
      {
        int end = i;
        while (end < length && file[end] != '\n')
          end++;
        if (file[i] == a && file[i + 1] == b)
          return utf8(file, i + 3, end);
        i = end;
      }
    return null;
  }

  /** All locales with data */
  public static synchronized Locale[] getAvailableLocales()
  {
    if (available == null)
      {
        String s = Countries.AVAILABLE;
        int count = 1;
        for (int i = s.indexOf(' '); i >= 0; i = s.indexOf(' ', i + 1))
          count++;
        Locale[] list = new Locale[count];
        int from = 0;
        for (int i = 0; i < count; i++)
          {
            list[i] = new Locale(s.substring(from, from + 2), s.length() > from + 4 && s.charAt(from + 2) == '_' ? s.substring(from + 3, from + 5) : "");
            from = s.indexOf(' ', from) + 1;
          }
        available = list;
      }
    return (Locale[]) available.clone();
  }
}

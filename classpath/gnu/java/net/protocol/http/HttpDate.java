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

package gnu.java.net.protocol.http;

import java.util.StringTokenizer;

/**
 * The dates of HTTP: "Sun, 06 Nov 1994 08:49:37 GMT" and the two old forms
 * "Sunday, 06-Nov-94 08:49:37 GMT" and "Sun Nov  6 08:49:37 1994". Without
 * SimpleDateFormat and Calendar, which load many classes.
 */
final class HttpDate
{
  private static final String MONTHS = "JanFebMarAprMayJunJulAugSepOctNovDec";
  private static final String DAYS = "ThuFriSatSunMonTueWed";      // 1.1.1970 was a Thursday
  private static final long DAY = 86400000L;

  private HttpDate()
  {
  }

  /** Days since 1.1.1970; month 0 to 11 */
  private static int days(int year, int month, int day)
  {
    // The year begins in March, so the leap day is the last one
    int m = (month + 10) % 12;
    int y = month < 2 ? year - 1 : year;
    return 365 * y + y / 4 - y / 100 + y / 400 + (m * 306 + 5) / 10 + day - 719469;
  }

  static long parse(String s, long otherwise)
  {
    int day = -1, month = -1, year = -1, time = -1;
    StringTokenizer t = new StringTokenizer(s, " ,-");
    try
      {
        while (t.hasMoreTokens())
          {
            String w = t.nextToken();
            if (w.indexOf(':') > 0)
              {
                StringTokenizer u = new StringTokenizer(w, ":");
                time = Integer.parseInt(u.nextToken()) * 3600 + Integer.parseInt(u.nextToken()) * 60;
                if (u.hasMoreTokens())
                  time += Integer.parseInt(u.nextToken());
              }
            else if (Character.isDigit(w.charAt(0)))
              {
                int n = Integer.parseInt(w);
                if (day < 0)
                  day = n;
                else
                  year = w.length() > 2 ? n : n < 70 ? 2000 + n : 1900 + n;
              }
            else if (month < 0 && w.length() == 3)
              {
                int i = MONTHS.indexOf(w);
                if (i >= 0 && i % 3 == 0)
                  month = i / 3;
              }
          }
      }
    catch (RuntimeException e)
      {
        return otherwise;
      }
    if (day < 1 || month < 0 || year < 0 || time < 0)
      return otherwise;
    return days(year, month, day) * DAY + time * 1000L;
  }

  private static void two(StringBuffer b, int n)
  {
    if (n < 10)
      b.append('0');
    b.append(n);
  }

  static String format(long date)
  {
    int d = (int) (date / DAY);
    int seconds = (int) (date % DAY / 1000);
    if (date % DAY < 0)
      {
        d--;
        seconds += 86400;
      }
    int year = 1970 + d / 366;
    while (days(year + 1, 0, 1) <= d)
      year++;
    while (days(year, 0, 1) > d)
      year--;
    int month = 11;
    while (days(year, month, 1) > d)
      month--;
    int week = (d % 7 + 7) % 7 * 3;
    StringBuffer b = new StringBuffer(30);
    b.append(DAYS.substring(week, week + 3)).append(", ");
    two(b, d - days(year, month, 1) + 1);
    b.append(' ').append(MONTHS.substring(3 * month, 3 * month + 3)).append(' ').append(year).append(' ');
    two(b, seconds / 3600);
    b.append(':');
    two(b, seconds / 60 % 60);
    b.append(':');
    two(b, seconds % 60);
    return b.append(" GMT").toString();
  }
}

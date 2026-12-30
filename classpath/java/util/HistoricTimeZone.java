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
package java.util;

import gnu.java.util.ZoneFiles;

/**
 * A zone of the tz database: a SimpleTimeZone for the present and the
 * future, and all the changes from 1900 on, which are only read for a date
 * that needs them. The files (gnu/java/util/zones) and their format come from
 * ci/TimeZones.java.
 */
final class HistoricTimeZone extends SimpleTimeZone
{
  // The order of their numbers in the index (ci/TimeZones.java prints it)
  private static final String[] PARTS = { "Other", "Africa", "America", "Antarctica", "Arctic", "Asia",
    "Atlantic", "Australia", "Chile", "Europe", "Indian", "Pacific", "SystemV" };
  /** 1900-01-01, where the changes begin */
  private static final long START = -2208988800L;

  /** Before this time (or the local time) the rule is not right */
  private transient long from;
  private transient int part;
  private transient int position;
  /** The changes in milliseconds, and the offsets behind and (0) before them */
  private transient long[] changes;
  private transient int[] standard;
  private transient int[] summer;

  private HistoricTimeZone(SimpleTimeZone rule)
  {
    super(rule);
  }

  /** The zone with this name, or null */
  static TimeZone find(String id)
  {
    byte[] b = ZoneFiles.index();
    int i = ZoneFiles.find(b, id);
    if (i < 0)
      return null;
    i = ZoneFiles.record(b, i);
    int raw = ZoneFiles.number(b, i) * 60000;
    int save = b[i + 2] * 60000;
    SimpleTimeZone rule = save == 0 ? new SimpleTimeZone(raw, id)
      : new SimpleTimeZone(raw, id, b[i + 3], b[i + 4], b[i + 5], ZoneFiles.number(b, i + 6) * 60000, b[i + 8],
                           b[i + 9], b[i + 10], b[i + 11], ZoneFiles.number(b, i + 12) * 60000, b[i + 14], save);
    HistoricTimeZone zone = new HistoricTimeZone(rule);
    int year = ZoneFiles.number(b, i + 15);
    if (year <= 1900)
      zone.from = Long.MIN_VALUE;
    else
      {
        // One day later, as this is also for the local time
        year--;
        zone.from = (year * 365L + year / 4 - year / 100 + year / 400 - 719162 + 1) * 86400000L;
        zone.part = b[i + 17];
        zone.position = ZoneFiles.unsigned(b, i + 18);
      }
    return zone;
  }

  // ----- the changes -----

  private synchronized void load()
  {
    if (changes != null)
      return;
    byte[] b = ZoneFiles.read(PARTS[part]);
    int i = position;
    int n = b[i++];
    int[] offsets = new int[n * 2];
    for (int k = 0; k < n; k++, i += 6)
      {
        offsets[k * 2] = (ZoneFiles.number(b, i) << 16 | ZoneFiles.unsigned(b, i + 2)) * 1000;
        offsets[k * 2 + 1] = ZoneFiles.number(b, i + 4) * 1000;
      }
    n = ZoneFiles.unsigned(b, i);
    i += 2;
    long[] times = new long[n];
    standard = new int[n + 1];
    summer = new int[n + 1];
    standard[0] = offsets[0];
    summer[0] = offsets[1];
    long time = START;
    for (int k = 0; k < n; k++)
      {
        long v = 0;
        int shift = 0;
        while (b[i] < 0)
          {
            v |= (long) (b[i++] & 127) << shift;
            shift += 7;
          }
        v |= (long) b[i++] << shift;
        time += (v & 1) != 0 ? v >> 1 : (v >> 1) * 1800;
        times[k] = time * 1000;
        standard[k + 1] = offsets[b[i] * 2];
        summer[k + 1] = offsets[b[i++] * 2 + 1];
      }
    changes = times;
  }

  /** The number of the offsets for a time, or for a local time (wall) */
  private int search(long time, boolean wall)
  {
    if (changes == null)
      load();
    int low = 0;
    int high = changes.length;
    while (low < high)
      {
        int middle = (low + high) >> 1;
        // An hour that is there twice is that of the standard time
        long t = wall ? changes[middle] + standard[middle + 1] + summer[middle + 1] : changes[middle];
        if (t <= time)
          low = middle + 1;
        else
          high = middle;
      }
    return low;
  }

  /** Must one ask the methods below for this time (or local time)? */
  boolean isHistory(long time)
  {
    return time < from;
  }

  int standardAt(long time)
  {
    int i = search(time, false);
    return standard[i];
  }

  int summerAt(long time)
  {
    int i = search(time, false);
    return summer[i];
  }

  /** The offset for a local time */
  int wallOffset(long time)
  {
    int i = search(time, true);
    return standard[i] + summer[i];
  }

  // ----- TimeZone -----

  public int getOffset(int era, int year, int month, int day, int dayOfWeek, int millis)
  {
    if (year < 2040 && from != Long.MIN_VALUE && month >= 0 && month < 12)
      {
        long time = days(era == GregorianCalendar.BC ? 1 - year : year, month, day) * 86400000L + millis;
        if (time < from)
          {
            int i = search(time - getRawOffset(), false);
            return standard[i] + summer[i];
          }
      }
    return super.getOffset(era, year, month, day, dayOfWeek, millis);
  }

  public int getOffset(long time)
  {
    if (time >= from)
      return super.getOffset(time);
    int i = search(time, false);
    return standard[i] + summer[i];
  }

  public boolean inDaylightTime(Date date)
  {
    long time = date.getTime();
    return time < from ? summerAt(time) != 0 : super.inDaylightTime(date);
  }

  public int getDSTSavings()
  {
    return useDaylightTime() ? super.getDSTSavings() : 0;
  }

  // A program makes another zone out of it: without the history

  public void setRawOffset(int offset)
  {
    from = Long.MIN_VALUE;
    super.setRawOffset(offset);
  }

  public void setStartYear(int year)
  {
    from = Long.MIN_VALUE;
    super.setStartYear(year);
  }

  /** For somebody who asks this, the history counts, too */
  public boolean hasSameRules(TimeZone other)
  {
    return super.hasSameRules(other) && (! (other instanceof HistoricTimeZone)
      || ((HistoricTimeZone) other).part == part && ((HistoricTimeZone) other).position == position);
  }

  public boolean equals(Object o)
  {
    return super.equals(o) && (! (o instanceof HistoricTimeZone) || ((HistoricTimeZone) o).from == from);
  }

  /** Other Java VMs do not know this class */
  private Object writeReplace()
  {
    return new SimpleTimeZone(this);
  }
}

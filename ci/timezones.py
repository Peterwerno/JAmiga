#!/usr/bin/env python3
"""java.util.TimeZone with the zones of the tz database for JAmiga.

GNU Classpath 0.12 has about 500 zones of 2004 in its code, with today's
rules for all time. Now they come from files (ci/TimeZones.java, classpath/
java/util/HistoricTimeZone.java), with all changes since 1900.

Usage: ci/timezones.py <classpath-0.12 source dir>
"""
import os
import re
import sys

CP = sys.argv[1]


def patch(name, reps):
    path = os.path.join(CP, name)
    with open(path, encoding='latin-1') as f:
        s = f.read()
    for old, new in reps:
        if callable(new) or hasattr(old, 'sub'):
            s, n = old.subn(lambda m: new, s)
            assert n == 1, (name, old.pattern, n)
        else:
            assert s.count(old) == 1, (name, old, s.count(old))
            s = s.replace(old, new)
    with open(path, 'w', encoding='latin-1') as f:
        f.write(s)


patch('java/util/TimeZone.java', [
    # The table
    (re.compile(r'  private static HashMap timezones0;\n.*?    return timezones0;\n  }\n', re.S), '''  /** Those that somebody asked for */
  private static final HashMap known = new HashMap();

  /** A zone of the tz database, or null. The same object again */
  private static synchronized TimeZone find(String id)
  {
    TimeZone zone = (TimeZone) known.get(id);
    if (zone == null)
      {
        zone = HistoricTimeZone.find(id);
        if (zone != null)
          known.put(id, zone);
      }
    return zone;
  }
'''),
    ('zone = (TimeZone) timezones().get("GMT");', 'zone = find("GMT");'),
    ('tz = (TimeZone) timezones().get(tzBasename);\n    if', 'tz = find(tzBasename);\n    if'),
    ('tz = (TimeZone) timezones().get(tzBasename);\n	    if', 'tz = find(tzBasename);\n	    if'),
    ('tz = (TimeZone) timezones().get(ids[i]);', 'tz = find(ids[i]);'),
    (re.compile(r'    // First check timezones hash\n.*?    // Finally, return GMT per spec\n    return getTimeZone\("GMT"\);\n', re.S),
     '''    TimeZone tz = find(ID);
    if (tz == null)
      tz = custom(ID);
    return tz != null ? tz : (TimeZone) find("GMT").clone();
  }

  /** GMT+h, GMT+hh, GMT+hmm, GMT+hhmm, GMT+h:mm, GMT+hh:mm; or null */
  private static TimeZone custom(String id)
  {
    int length = id.length();
    if (length < 5 || ! id.startsWith("GMT") || id.charAt(3) != '+' && id.charAt(3) != '-')
      return null;
    int hours = 0, minutes = 0, digits = 0, colon = -1;
    for (int i = 4; i < length; i++)
      {
        char c = id.charAt(i);
        if (c == ':' && colon < 0 && digits > 0 && digits < 3)
          {
            colon = digits;
            hours = minutes;
            minutes = 0;
          }
        else if (c >= '0' && c <= '9')
          {
            minutes = minutes * 10 + c - '0';
            digits++;
          }
        else
          return null;
      }
    if (colon < 0)
      {
        if (digits > 4)
          return null;
        hours = digits <= 2 ? minutes : minutes / 100;
        minutes = digits <= 2 ? 0 : minutes % 100;
      }
    else if (digits - colon != 2)
      return null;
    if (hours > 23 || minutes > 59)
      return null;
    int all = hours * 60 + minutes;
    return new SimpleTimeZone((id.charAt(3) == '-' ? -all : all) * 60000, id.substring(0, 4)
      + hours / 10 + hours % 10 + ':' + minutes / 10 + minutes % 10);
'''),
    (re.compile(r'    int count = 0;\n    Iterator iter = timezones\(\).*?    return ids;\n', re.S), '    return gnu.java.util.ZoneFiles.names(false, rawOffset);\n'),
    (re.compile(r'    return \(String\[\]\)\n      timezones\(\)[^;]*;\n'), '    return gnu.java.util.ZoneFiles.names(true, 0);\n'),
    # null: that of the system again
    ('    defaultZone0 = zone;\n  }', '    synchronized (TimeZone.class)\n      {\n        defaultZone0 = zone == null ? null : (TimeZone) zone.clone();\n      }\n  }'),
    # Somebody else must not change the known ones
    ('    if (tz == null)\n      tz = custom(ID);\n    return tz != null ? tz : ', '    if (tz != null)\n      return (TimeZone) tz.clone();\n    tz = custom(ID);\n    return tz != null ? tz : '),
    ('    return name != null ? name : getDefaultDisplayName(dst);\n', '    if (name == null)\n      name = gnu.java.util.ZoneFiles.name(ID, dst, style == LONG);\n    return name != null ? name : getDefaultDisplayName(dst);\n'),
])

patch('java/util/SimpleTimeZone.java', [
    ('  /**\n   * Create a <code>SimpleTimeZone</code> with the given time offset\n   * from GMT and without', '''  /** A copy, for HistoricTimeZone */
  SimpleTimeZone(SimpleTimeZone other)
  {
    setID(other.getID());
    rawOffset = other.rawOffset;
    useDaylight = other.useDaylight;
    dstSavings = other.dstSavings;
    startYear = other.startYear;
    startMode = other.startMode;
    startMonth = other.startMonth;
    startDay = other.startDay;
    startDayOfWeek = other.startDayOfWeek;
    startTime = other.startTime;
    startTimeMode = other.startTimeMode;
    endMode = other.endMode;
    endMonth = other.endMonth;
    endDay = other.endDay;
    endDayOfWeek = other.endDayOfWeek;
    endTime = other.endTime;
    endTimeMode = other.endTimeMode;
  }

  /**
   * Create a <code>SimpleTimeZone</code> with the given time offset
   * from GMT and without'''),
    # Begin and end as times, so that a rule may reach into another month or
    # day. The time is standard time, the end of the rule is not
    (re.compile(r'    // This method is called by Calendar, so we mustn\'t use that class\.\n    int daylightSavings = 0;\n.*?    return rawOffset \+ daylightSavings;\n  }\n', re.S), '''    if (era != GregorianCalendar.AD)
      return rawOffset;
    return offset(year, days(year, month, day) * 86400000L + millis);
  }

  /** The offset for a time in the standard time of the zone */
  private int offset(int year, long time)
  {
    if (! useDaylight || year < startYear || year <= 0)
      return rawOffset;
    if (year != ruleYear)
      synchronized (this)
        {
          ruleStart = day(year, startMode, startMonth, startDay, startDayOfWeek) * 86400000L + startTime;
          ruleEnd = day(year, endMode, endMonth, endDay, endDayOfWeek) * 86400000L + endTime - dstSavings;
          ruleYear = year;
        }
    long start, end;
    synchronized (this)
      {
        if (year != ruleYear)
          return offset(year, time);
        start = ruleStart;
        end = ruleEnd;
      }
    boolean summer = start < end ? time >= start && time < end : time >= start || time < end;
    return summer ? rawOffset + dstSavings : rawOffset;
  }

  private transient int ruleYear;
  private transient long ruleStart;
  private transient long ruleEnd;

  /** Days since 1970, of the Gregorian calendar */
  static long days(int year, int month, int day)
  {
    int m = month + 1;
    if (m <= 2)
      {
        year--;
        m += 12;
      }
    // (the shifts are divisions that go down, also below 0)
    int century = year >= 0 ? year / 100 : - ((99 - year) / 100);
    return 365L * year + (year >> 2) - century + (century >> 2) + (153 * (m - 3) + 2) / 5 + day - 719469;
  }

  /** The day of a rule */
  private static long day(int year, int mode, int month, int day, int dayOfWeek)
  {
    long first = days(year, month, 1);
    long last = month == 11 ? days(year + 1, 0, 1) - 1 : days(year, month + 1, 1) - 1;
    switch (mode)
      {
      case DOW_IN_MONTH_MODE:
        return day > 0 ? onOrAfter(first, dayOfWeek) + (day - 1) * 7
          : onOrAfter(last - 6, dayOfWeek) + (day + 1) * 7;
      case DOW_GE_DOM_MODE:
        return onOrAfter(first + day - 1, dayOfWeek);
      case DOW_LE_DOM_MODE:
        return onOrAfter(first + Math.abs(day) - 1 - 6, dayOfWeek);
      default:
        return first + day - 1;
      }
  }

  private static long onOrAfter(long day, int dayOfWeek)
  {
    // 1970-01-01 was a Thursday
    int have = (int) ((day + 4 + 7000000) % 7) + 1;
    return day + (dayOfWeek - have + 7) % 7;
  }

  public int getOffset(long time)
  {
    if (! useDaylight)
      return rawOffset;
    time += rawOffset;
    // The year of the Gregorian calendar
    long day = time >= 0 ? time / 86400000L : - ((86399999L - time) / 86400000L);
    int year = (int) (day * 400 / 146097) + 1970;
    while (days(year, 0, 1) > day)
      year--;
    while (days(year + 1, 0, 1) <= day)
      year++;
    return offset(year, time);
  }
'''),
    (re.compile(r'  public boolean inDaylightTime\(Date date\)\n  {\n.*?\n  }\n', re.S), '''  public boolean inDaylightTime(Date date)
  {
    return getOffset(date.getTime()) != rawOffset;
  }
'''),
    (re.compile(r'  /\*\*\n(?:   \*[^\n]*\n)*  private boolean isBefore\(.*?\n  }\n', re.S), ''),
])
# Whatever changes the rule
s = os.path.join(CP, 'java/util/SimpleTimeZone.java')
text = open(s, encoding='latin-1').read()
text, n = re.subn(r'(\n    this\.dstSavings = dstSavings;|\n    this\.rawOffset = rawOffset;|\n    useDaylight = true;)', r'\1\n    ruleYear = 0;', text)
assert n > 8, n
open(s, 'w', encoding='latin-1').write(text)

# ZONE_OFFSET was that of today, and a summer time all the rest
patch('java/util/Calendar.java', [
    ('  private boolean explicitDSTOffset = false;\n', '  private boolean explicitDSTOffset = false;\n\n  /** set(ZONE_OFFSET, ...) */\n  transient boolean explicitZoneOffset;\n'),
    ('	explicitDSTOffset = true;\n      }\n', '	explicitDSTOffset = true;\n	break;\n      case ZONE_OFFSET:\n	explicitZoneOffset = true;\n      }\n'),
    ('    int zoneOffs = zone.getRawOffset();\n    int[] tempFields = \n                       {\n                         1, 1970, JANUARY, 1, 1, 1, 1, THURSDAY, 1, AM, 0, 0, 0,\n                         0, 0, zoneOffs, 0\n                       };\n    fields = tempFields;\n',
     '    int zoneOffs = zone.getRawOffset();\n    int[] tempFields = \n                       {\n                         1, 1970, JANUARY, 1, 1, 1, 1, THURSDAY, 1, AM, 0, 0, 0,\n                         0, 0, zoneOffs, 0\n                       };\n    fields = tempFields;\n    explicitZoneOffset = false;\n'),
])
patch('java/util/GregorianCalendar.java', [
    ('    int rawOffset = isSet[ZONE_OFFSET] ? fields[ZONE_OFFSET]\n', '''    if (! explicitZoneOffset && ! isSet[DST_OFFSET] && zone instanceof HistoricTimeZone
        && ((HistoricTimeZone) zone).isHistory(time))
      {
        time -= ((HistoricTimeZone) zone).wallOffset(time);
        isTimeSet = true;
        return;
      }
    // An hour that is there twice is that of the standard time, one that is
    // not there comes after the change (as in the JDK, only for its own zones)
    if (! explicitZoneOffset && ! isSet[DST_OFFSET] && zone instanceof SimpleTimeZone)
      {
        int raw = zone.getRawOffset();
        int all = zone.getOffset(time - raw);
        if (all != raw && zone instanceof HistoricTimeZone && zone.getOffset(time - all) == raw)
          all = raw;
        time -= all;
        isTimeSet = true;
        return;
      }
    int rawOffset = isSet[ZONE_OFFSET] && (explicitZoneOffset || isSet[DST_OFFSET]) ? fields[ZONE_OFFSET]
'''),
    ('    fields[ZONE_OFFSET] = zone.getRawOffset();\n', '''    HistoricTimeZone history = null;
    if (zone instanceof HistoricTimeZone && ((HistoricTimeZone) zone).isHistory(time))
      history = (HistoricTimeZone) zone;
    fields[ZONE_OFFSET] = history != null ? history.standardAt(time) : zone.getRawOffset();
'''),
    ('    fields[DST_OFFSET] = zone.getOffset(fields[ERA], fields[YEAR],\n', '    fields[DST_OFFSET] = history != null ? history.summerAt(time) : zone.getOffset(fields[ERA], fields[YEAR],\n'),
])

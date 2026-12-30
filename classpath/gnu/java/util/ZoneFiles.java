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
package gnu.java.util;

import de.jamiga.io.Resources;
import java.lang.ref.SoftReference;
import java.util.HashMap;

/**
 * The files with the time zones (gnu/java/util/zones), whose format is in
 * ci/TimeZones.java: their names, for java.util.HistoricTimeZone and for the
 * languages.
 */
public final class ZoneFiles
{
  /** Bytes for a zone in the index */
  private static final int RECORD = 20;

  private static SoftReference index;
  /** The four English names of zones that somebody asked for */
  private static final HashMap names = new HashMap();

  private ZoneFiles()
  {
  }

  public static byte[] read(String name)
  {
    byte[] b = Resources.read("gnu/java/util/zones/" + name);
    if (b == null)
      throw new InternalError("no time zones");
    return b;
  }

  public static byte[] index()
  {
    byte[] b = index == null ? null : (byte[]) index.get();
    if (b == null)
      index = new SoftReference(b = read("index"));
    return b;
  }

  public static int number(byte[] b, int i)
  {
    return b[i] << 8 | b[i + 1] & 255;
  }

  public static int unsigned(byte[] b, int i)
  {
    return number(b, i) & 0xFFFF;
  }

  /** The position behind a name in the index, or -1 */
  public static int find(byte[] b, String id)
  {
    int n = number(b, 2);
    int length = id.length();
    for (int i = 4 + number(b, 0) * RECORD; n > 0; n--)
      {
        int count = b[i++];
        if (count == length)
          {
            int k = 0;
            while (k < count && b[i + k] == id.charAt(k))
              k++;
            if (k == count)
              return i + k;
          }
        i += count + 4;
      }
    return -1;
  }

  /** The zone for what find() gave */
  public static int record(byte[] b, int i)
  {
    return 4 + number(b, i) * RECORD;
  }

  /** All names, or those of the zones with this offset */
  public static String[] names(boolean all, int offset)
  {
    byte[] b = index();
    int n = number(b, 2);
    String[] list = new String[n];
    int count = 0;
    for (int i = 4 + number(b, 0) * RECORD; n > 0; n--)
      {
        int length = b[i++];
        if (all || number(b, record(b, i + length)) * 60000 == offset)
          list[count++] = new String(b, 0, i, length);
        i += length + 4;
      }
    if (count == list.length)
      return list;
    String[] some = new String[count];
    System.arraycopy(list, 0, some, 0, count);
    return some;
  }

  /** The name in English, or null */
  public static synchronized String name(String id, boolean dst, boolean full)
  {
    String[] four = (String[]) names.get(id);
    if (four == null)
      {
        byte[] b = index();
        int i = id == null ? -1 : find(b, id);
        four = new String[4];
        if (i >= 0)
          {
            int line = number(b, i + 2) * 4;
            b = read("names");
            for (i = 0; line > 0; i++)
              if (b[i] == '\n')
                line--;
            for (int k = 0; k < 4; k++)
              {
                int end = i;
                while (b[end] != '\n')
                  end++;
                four[k] = new String(b, 0, i, end - i);
                i = end + 1;
              }
          }
        names.put(id, four);
      }
    return four[(dst ? 2 : 0) + (full ? 0 : 1)];
  }
}

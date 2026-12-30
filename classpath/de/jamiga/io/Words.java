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

package de.jamiga.io;

import java.io.UnsupportedEncodingException;
import java.util.HashMap;
import java.util.Locale;

/**
 * The words of the library itself, such as those on the buttons of Swing's
 * dialogs, in the language of the default Locale. The files are
 * de/jamiga/io/words/&lt;language>, with lines "English=translation" in
 * UTF-8. What is not there stays English.
 */
public final class Words
{
  private static final HashMap NONE = new HashMap();

  private static String language = "en";
  private static HashMap words = NONE;

  private Words()
  {
  }

  /** The translation of an English text */
  public static synchronized String get(String english)
  {
    String now = Locale.getDefault().getLanguage();
    if (! now.equals(language))
      {
        words = read(now.equals("nb") || now.equals("nn") ? "no" : now);
        language = now;
      }
    String s = (String) words.get(english);
    return s == null ? english : s;
  }

  private static HashMap read(String name)
  {
    byte[] file = name.length() == 2 ? Resources.read("de/jamiga/io/words/" + name) : null;
    if (file == null)
      return NONE;
    HashMap map = new HashMap();
    try
      {
        for (int i = 0, end; i < file.length; i = end + 1)
          {
            int equals = i;
            while (file[equals] != '=')
              equals++;
            for (end = equals; file[end] != '\n'; end++)
              ;
            map.put(new String(file, i, equals - i, "UTF-8"),
                    new String(file, equals + 1, end - equals - 1, "UTF-8"));
          }
      }
    catch (UnsupportedEncodingException e)
      {
        throw new Error(e.toString());
      }
    return map;
  }
}
